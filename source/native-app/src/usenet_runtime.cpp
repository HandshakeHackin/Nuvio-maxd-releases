// Bounded native NNTP reader and private seekable loopback stream.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "usenet_runtime.hpp"
#include "http.h"
#include <algorithm>
#include <arpa/inet.h>
#include <array>
#include <charconv>
#include <chrono>
#include <cstring>
#include <curl/curl.h>
#include <fcntl.h>
#include <list>
#include <map>
#include <mutex>
#include <netinet/in.h>
#include <openssl/rand.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
namespace usenet {
namespace {
using Clock = std::chrono::steady_clock;
void check(const std::atomic<bool> &stopped, const std::atomic<bool> *external,
           Clock::time_point deadline) {
  if (stopped || (external && *external))
    throw Error{Code::cancelled};
  if (Clock::now() >= deadline)
    throw Error{Code::timeout};
}
bool wait_socket(int fd, bool write, int ms = 100) {
  if (fd < 0 || fd >= FD_SETSIZE)
    throw Error{Code::network};
  fd_set set;
  FD_ZERO(&set);
  FD_SET(fd, &set);
  timeval t{ms / 1000, (ms % 1000) * 1000};
  return select(fd + 1, write ? nullptr : &set, write ? &set : nullptr, nullptr,
                &t) > 0;
}
struct Nntp {
  CURL *curl = nullptr;
  curl_socket_t fd = CURL_SOCKET_BAD;
  std::string input;
  size_t input_at = 0;
  ~Nntp() {
    if (curl)
      curl_easy_cleanup(curl);
  }
  void connect(const Provider &p, const std::atomic<bool> &stop,
               const std::atomic<bool> *ext) {
    if (!valid(p))
      throw Error{Code::invalid_settings};
    curl = curl_easy_init();
    if (!curl)
      throw Error{Code::network};
    http_setup_handle(curl);
    std::string url = std::string(p.tls ? "https://" : "http://") + p.host +
                      ":" + std::to_string(p.port) + "/";
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_CONNECT_ONLY, 1L);
    curl_easy_setopt(curl, CURLOPT_PROXY, "");
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, 12000L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 15000L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
    curl_easy_setopt(curl, CURLOPT_SSLVERSION, long(CURL_SSLVERSION_TLSv1_2));
    if (!http_ca_bundle().empty())
      curl_easy_setopt(curl, CURLOPT_CAINFO, http_ca_bundle().c_str());
    struct Cancel {
      const std::atomic<bool> *a;
      const std::atomic<bool> *b;
    } cancel{&stop, ext};
    curl_easy_setopt(
        curl, CURLOPT_XFERINFOFUNCTION,
        +[](void *v, curl_off_t, curl_off_t, curl_off_t, curl_off_t) -> int {
          auto *c = static_cast<Cancel *>(v);
          return *c->a || (c->b && *c->b);
        });
    curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &cancel);
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
    const auto rc = curl_easy_perform(curl);
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 1L);
    curl_easy_setopt(curl, CURLOPT_XFERINFODATA, nullptr);
    check(stop, ext, Clock::now() + std::chrono::seconds(1));
    if (rc != CURLE_OK)
      throw Error{rc == CURLE_PEER_FAILED_VERIFICATION ||
                          rc == CURLE_SSL_CONNECT_ERROR
                      ? Code::tls
                      : Code::network};
    if (curl_easy_getinfo(curl, CURLINFO_ACTIVESOCKET, &fd) != CURLE_OK ||
        fd == CURL_SOCKET_BAD)
      throw Error{Code::network};
    auto deadline = Clock::now() + std::chrono::seconds(15);
    const int greeting = status(stop, ext, deadline);
    if (greeting != 200 && greeting != 201)
      throw Error{Code::network};
    if (!p.user.empty()) {
      send("AUTHINFO USER " + p.user + "\r\n", stop, ext, deadline);
      const int user = status(stop, ext, deadline);
      if (user == 381) {
        send("AUTHINFO PASS " + p.password + "\r\n", stop, ext, deadline);
        if (status(stop, ext, deadline) != 281)
          throw Error{Code::auth};
      } else if (user != 281)
        throw Error{Code::auth};
    }
  }
  void send(const std::string &data, const std::atomic<bool> &stop,
            const std::atomic<bool> *ext, Clock::time_point deadline) {
    size_t pos = 0;
    while (pos < data.size()) {
      check(stop, ext, deadline);
      size_t n = 0;
      auto rc = curl_easy_send(curl, data.data() + pos, data.size() - pos, &n);
      if (rc == CURLE_AGAIN) {
        wait_socket(int(fd), true);
        continue;
      }
      if (rc != CURLE_OK || !n)
        throw Error{Code::network};
      pos += n;
    }
  }
  std::string line(const std::atomic<bool> &stop, const std::atomic<bool> *ext,
                   Clock::time_point deadline) {
    for (;;) {
      check(stop, ext, deadline);
      auto at = input.find("\r\n", input_at);
      if (at != input.npos) {
        auto result = input.substr(input_at, at - input_at);
        input_at = at + 2;
        return result;
      }
      if (input.size() - input_at > 65536)
        throw Error{Code::damaged};
      std::array<char, 16384> b;
      size_t n = 0;
      auto rc = curl_easy_recv(curl, b.data(), b.size(), &n);
      if (rc == CURLE_AGAIN) {
        wait_socket(int(fd), false);
        continue;
      }
      if (rc != CURLE_OK || !n)
        throw Error{Code::network};
      if (input_at > 32768) {
        input.erase(0, input_at);
        input_at = 0;
      }
      input.append(b.data(), n);
    }
  }
  int status(const std::atomic<bool> &stop, const std::atomic<bool> *ext,
             Clock::time_point deadline) {
    auto s = line(stop, ext, deadline);
    if (s.size() < 3 || s[0] < '1' || s[0] > '5' || s[1] < '0' || s[1] > '9' ||
        s[2] < '0' || s[2] > '9')
      throw Error{Code::network};
    return (s[0] - '0') * 100 + (s[1] - '0') * 10 + s[2] - '0';
  }
  Article article(const std::string &id, const std::atomic<bool> &stop,
                  const std::atomic<bool> *ext, Clock::time_point overall) {
    const auto until =
        std::min(overall, Clock::now() + std::chrono::seconds(30));
    send("BODY <" + id + ">\r\n", stop, ext, until);
    const int code = status(stop, ext, until);
    if (code == 430 || code == 423)
      throw Error{Code::article};
    if (code == 480 || code == 481 || code == 482 || code == 502)
      throw Error{Code::auth};
    if (code != 222)
      throw Error{Code::network};
    std::string wire;
    for (;;) {
      auto s = line(stop, ext, until);
      if (s == ".")
        break;
      if (s.starts_with(".."))
        s.erase(0, 1);
      if (wire.size() + s.size() + 2 > (24u << 20))
        throw Error{Code::damaged};
      wire += s;
      wire += "\r\n";
    }
    return decode_yenc(wire);
  }
};
struct File {
  NzbFile nzb;
  std::string name;
  uint64_t size = 0, chunk = 0;
};
struct Entry {
  Article article;
  std::list<std::pair<size_t, size_t>>::iterator age;
};
} // namespace
struct Runtime::State {
  std::vector<Provider> providers;
  std::vector<std::unique_ptr<Nntp>> channels;
  std::vector<File> files;
  std::atomic<bool> stopped{false};
  std::mutex read_mutex;
  std::map<std::pair<size_t, size_t>, Entry> cache;
  std::list<std::pair<size_t, size_t>> lru;
  size_t cached = 0;
  Media media;
  std::string token;
  int listener = -1;
  std::thread server;
  State(std::vector<Provider> p) : providers(std::move(p)) {
    std::stable_sort(
        providers.begin(), providers.end(),
        [](const auto &a, const auto &b) { return a.priority < b.priority; });
    channels.resize(providers.size());
  }
  ~State() {
    stop();
    if (server.joinable())
      server.join();
    if (listener >= 0)
      close(listener);
  }
  void stop() { stopped = true; }
  Article fetch(size_t file, size_t part, const std::atomic<bool> *ext,
                Clock::time_point deadline) {
    if (file >= files.size() || part >= files[file].nzb.segments.size())
      throw Error{Code::range};
    check(stopped, ext, deadline);
    const auto key = std::make_pair(file, part);
    auto existing = cache.find(key);
    if (existing != cache.end()) {
      lru.splice(lru.begin(), lru, existing->second.age);
      return existing->second.article;
    }
    Error last{Code::article};
    bool attempted = false;
    for (size_t i = 0; i < providers.size(); ++i) {
      const auto &p = providers[i];
      if (!p.enabled || !valid(p))
        continue;
      for (int retry = 0; retry < 2; ++retry) {
        check(stopped, ext, deadline);
        attempted = true;
        try {
          if (!channels[i]) {
            auto c = std::make_unique<Nntp>();
            c->connect(p, stopped, ext);
            channels[i] = std::move(c);
          }
          auto a = channels[i]->article(files[file].nzb.segments[part].id,
                                        stopped, ext, deadline);
          auto &f = files[file];
          if (a.part && a.part != f.nzb.segments[part].number)
            throw Error{Code::damaged};
          if (f.size && (f.size != a.size || f.name != a.name))
            throw Error{Code::damaged};
          if (!f.size) {
            if (a.begin != 0)
              throw Error{Code::article};
            f.size = a.size;
            f.name = a.name;
            f.chunk = a.end;
          }
          // A fetched part must not overlap a cached neighbour.
          for (const auto &entry : cache)
            if (entry.first.first == file && entry.first.second != part) {
              const auto &b = entry.second.article;
              if (!(a.end <= b.begin || b.end <= a.begin))
                throw Error{Code::damaged};
              if (entry.first.second + 1 == part && b.end != a.begin)
                throw Error{Code::damaged};
              if (part + 1 == entry.first.second && a.end != b.begin)
                throw Error{Code::damaged};
            }
          while (cached + a.bytes.size() > (32u << 20) && !lru.empty()) {
            auto old = lru.back();
            cached -= cache.at(old).article.bytes.size();
            cache.erase(old);
            lru.pop_back();
          }
          lru.push_front(key);
          cached += a.bytes.size();
          cache.emplace(key, Entry{a, lru.begin()});
          return a;
        } catch (const Error &e) {
          last = e;
          channels[i].reset();
          if (e.code == Code::cancelled || e.code == Code::timeout)
            throw;
          if (e.code != Code::network)
            break;
        }
      }
    }
    if (!attempted)
      throw Error{Code::invalid_settings};
    throw last;
  }
  Bytes read(size_t file, uint64_t pos, size_t count,
             const std::atomic<bool> *ext, Clock::time_point deadline) {
    std::lock_guard<std::mutex> lock(read_mutex);
    if (file >= files.size() || count > (1u << 20))
      throw Error{Code::range};
    if (!files[file].size)
      fetch(file, 0, ext, deadline);
    auto &f = files[file];
    if (pos > f.size || count > f.size - pos)
      throw Error{Code::range};
    Bytes result;
    result.reserve(count);
    while (result.size() < count) {
      check(stopped, ext, deadline);
      const auto at = pos + result.size();
      const auto total = f.nzb.segments.size();
      size_t part = std::min<size_t>(at / std::max<uint64_t>(1, f.chunk),
                                     total - 1),
             lo = 0, hi = total;
      Article a;
      for (unsigned attempts = 0;; ++attempts) {
        if (attempts > 24 || lo >= hi)
          throw Error{Code::article};
        a = fetch(file, part, ext, deadline);
        if (at >= a.begin && at < a.end)
          break;
        if (at < a.begin)
          hi = part;
        else
          lo = part + 1;
        if (lo >= hi)
          throw Error{Code::article};
        part = lo + (hi - lo) / 2;
      }
      const size_t n =
          size_t(std::min<uint64_t>(count - result.size(), a.end - at));
      if (!n)
        throw Error{Code::damaged};
      result.insert(result.end(), a.bytes.begin() + size_t(at - a.begin),
                    a.bytes.begin() + size_t(at - a.begin) + n);
    }
    return result;
  }
  Bytes media_read(uint64_t pos, size_t count) {
    if (pos > media.size || count > media.size - pos)
      throw Error{Code::range};
    Bytes out;
    out.reserve(count);
    uint64_t base = 0;
    const auto until = Clock::now() + std::chrono::seconds(45);
    for (const auto &p : media.parts) {
      if (pos < base + p.length && out.size() < count) {
        const auto offset = pos > base ? pos - base : 0;
        const size_t n =
            size_t(std::min<uint64_t>(count - out.size(), p.length - offset));
        auto b = read(p.file, p.offset + offset, n, nullptr, until);
        out.insert(out.end(), b.begin(), b.end());
        pos += n;
      }
      base += p.length;
    }
    if (out.size() != count)
      throw Error{Code::archive};
    return out;
  }
  static bool decimal(const std::string &s, uint64_t &n) {
    if (s.empty())
      return false;
    auto r = std::from_chars(s.data(), s.data() + s.size(), n);
    return r.ec == std::errc{} && r.ptr == s.data() + s.size();
  }
  bool send_socket(int fd, const void *p, size_t n) {
    auto until = Clock::now() + std::chrono::seconds(15);
    size_t done = 0;
    while (done < n && !stopped && Clock::now() < until) {
      if (!wait_socket(fd, true))
        continue;
#ifdef MSG_NOSIGNAL
      auto k = ::send(fd, static_cast<const char *>(p) + done, n - done,
                      MSG_NOSIGNAL);
#else
      auto k = ::send(fd, static_cast<const char *>(p) + done, n - done, 0);
#endif
      if (k > 0)
        done += size_t(k);
      else if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
        return false;
    }
    return done == n;
  }
  bool send_text(int fd, const std::string &s) {
    return send_socket(fd, s.data(), s.size());
  }
  void serve(int fd) {
    struct Close {
      int fd;
      ~Close() { close(fd); }
    } closefd{fd};
    std::string request;
    auto until = Clock::now() + std::chrono::seconds(10);
    while (request.find("\r\n\r\n") == request.npos && request.size() < 16384 &&
           !stopped && Clock::now() < until) {
      if (!wait_socket(fd, false))
        continue;
      char b[2048];
      auto n = recv(fd, b, sizeof(b), 0);
      if (n <= 0)
        return;
      request.append(b, size_t(n));
    }
    const auto end = request.find("\r\n\r\n");
    if (end == request.npos)
      return;
    auto line = request.substr(0, request.find("\r\n"));
    const auto a = line.find(' '),
               b = line.find(' ', a == line.npos ? 0 : a + 1);
    if (a == line.npos || b == line.npos)
      return;
    const auto method = line.substr(0, a), path = line.substr(a + 1, b - a - 1);
    if ((method != "GET" && method != "HEAD") || path != "/" + token) {
      send_text(fd, "HTTP/1.1 404 Not Found\r\nContent-Length: "
                    "0\r\nConnection: close\r\n\r\n");
      return;
    }
    uint64_t first = 0, last = media.size - 1;
    bool partial = false, bad = false, seen = false;
    size_t p = request.find("\r\n") + 2;
    while (p < end) {
      auto z = request.find("\r\n", p);
      if (z == request.npos)
        break;
      auto s = request.substr(p, z - p);
      p = z + 2;
      auto colon = s.find(':');
      if (colon == s.npos) {
        bad = true;
        break;
      }
      if (lower(s.substr(0, colon)) != "range")
        continue;
      if (seen) {
        bad = true;
        break;
      }
      seen = true;
      auto value = trim(s.substr(colon + 1));
      if (!value.starts_with("bytes=") || value.find(',') != value.npos) {
        bad = true;
        break;
      }
      value.erase(0, 6);
      auto dash = value.find('-');
      uint64_t x = 0, y = 0;
      if (dash == value.npos) {
        bad = true;
        break;
      }
      auto left = value.substr(0, dash), right = value.substr(dash + 1);
      if (left.empty()) {
        if (!decimal(right, y) || !y) {
          bad = true;
          break;
        }
        first = y >= media.size ? 0 : media.size - y;
      } else {
        if (!decimal(left, x) || x >= media.size) {
          bad = true;
          break;
        }
        first = x;
        if (!right.empty()) {
          if (!decimal(right, y) || y < x) {
            bad = true;
            break;
          }
          last = std::min(y, media.size - 1);
        }
      }
      partial = true;
    }
    if (bad) {
      send_text(
          fd, "HTTP/1.1 416 Range Not Satisfiable\r\nContent-Range: bytes */" +
                  std::to_string(media.size) +
                  "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
      return;
    }
    const uint64_t length = last - first + 1;
    std::string header =
        std::string(partial ? "HTTP/1.1 206 Partial Content\r\n"
                            : "HTTP/1.1 200 OK\r\n") +
        "Content-Type: application/octet-stream\r\nAccept-Ranges: "
        "bytes\r\nCache-Control: no-store\r\nConnection: "
        "close\r\nContent-Length: " +
        std::to_string(length) + "\r\n";
    if (partial)
      header += "Content-Range: bytes " + std::to_string(first) + "-" +
                std::to_string(last) + "/" + std::to_string(media.size) +
                "\r\n";
    if (!send_text(fd, header + "\r\n") || method == "HEAD")
      return;
    try {
      for (uint64_t at = first; at <= last && !stopped;) {
        const auto n = size_t(std::min<uint64_t>(65536, last - at + 1));
        auto bytes = media_read(at, n);
        if (!send_socket(fd, bytes.data(), bytes.size()))
          break;
        at += n;
      }
    } catch (...) { /* close the incomplete body; never send corrupt padding or
                       private errors */
    }
  }
  std::string start() {
    unsigned char bytes[32];
    if (RAND_bytes(bytes, sizeof(bytes)) != 1)
      throw Error{Code::network};
    static const char hex[] = "0123456789abcdef";
    for (auto c : bytes) {
      token += hex[c >> 4];
      token += hex[c & 15];
    }
    listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0)
      throw Error{Code::network};
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(listener, reinterpret_cast<sockaddr *>(&address),
             sizeof(address)) ||
        listen(listener, 3))
      throw Error{Code::network};
    socklen_t size = sizeof(address);
    if (getsockname(listener, reinterpret_cast<sockaddr *>(&address), &size))
      throw Error{Code::network};
    fcntl(listener, F_SETFL, fcntl(listener, F_GETFL, 0) | O_NONBLOCK);
    server = std::thread([this] {
      struct Worker {
        std::thread thread;
        std::shared_ptr<std::atomic<bool>> done;
      };
      std::list<Worker> workers;
      while (!stopped) {
        for (auto i = workers.begin(); i != workers.end();)
          if (*i->done) {
            i->thread.join();
            i = workers.erase(i);
          } else
            ++i;
        if (!wait_socket(listener, false))
          continue;
        int fd = accept(listener, nullptr, nullptr);
        if (fd < 0)
          continue;
        if (workers.size() >= 3) {
          close(fd);
          continue;
        }
        fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
        auto done = std::make_shared<std::atomic<bool>>(false);
        try {
          workers.push_back({std::thread([this, fd, done] {
                               try {
                                 serve(fd);
                               } catch (...) {
                               }
                               *done = true;
                             }),
                             done});
        } catch (...) {
          close(fd);
        }
      }
      for (auto &worker : workers)
        if (worker.thread.joinable())
          worker.thread.join();
    });
    return "http://127.0.0.1:" + std::to_string(ntohs(address.sin_port)) + "/" +
           token;
  }
};
Runtime::Runtime(std::vector<Provider> p)
    : state_(std::make_unique<State>(std::move(p))) {}
Runtime::~Runtime() = default;
void Runtime::cancel() { state_->stop(); }
void Runtime::check_provider(const Provider &p,
                             const std::atomic<bool> *cancel) {
  std::atomic<bool> stop{false};
  Nntp c;
  c.connect(p, stop, cancel);
}
Playback Runtime::prepare(const std::string &nzb, int requested, int season,
                          int episode, const std::atomic<bool> *external) {
  auto &s = *state_;
  auto until = Clock::now() + std::chrono::seconds(90);
  auto nzbfiles = parse_nzb(nzb);
  for (auto &f : nzbfiles)
    s.files.push_back({std::move(f), {}, 0, 0});
  std::vector<Media> media;
  std::vector<Volume> rar;
  // Subject names are only hints: confirm media/volume names with checked yEnc.
  size_t probed = 0;
  for (size_t i = 0; i < s.files.size(); ++i) {
    auto name = lower(s.files[i].nzb.name);
    bool candidate = video_name(name) || name.ends_with(".rar");
    if (!candidate) {
      auto dot = name.find_last_of('.');
      auto ext = dot == name.npos ? "" : name.substr(dot + 1);
      candidate = (ext.size() == 3 &&
                   ((ext[0] == 'r' && std::isdigit(uint8_t(ext[1])) &&
                     std::isdigit(uint8_t(ext[2]))) ||
                    std::all_of(ext.begin(), ext.end(), [](unsigned char c) {
                      return std::isdigit(c);
                    })));
    }
    // Obfuscated NZBs need probing, but never an unbounded article walk.
    if (!candidate && probed >= 32)
      continue;
    if (!candidate && (name.ends_with(".par2") || name.ends_with(".nfo") ||
                       name.ends_with(".sfv")))
      continue;
    check(s.stopped, external, until);
    Article first;
    try {
      std::lock_guard<std::mutex> lock(s.read_mutex);
      first = s.fetch(i, 0, external, until);
      ++probed;
    } catch (const Error &e) {
      if (candidate)
        throw;
      continue;
    }
    if (video_name(first.name))
      media.push_back({first.name, first.size, {{i, 0, first.size}}});
    if (first.bytes.size() >= 7 &&
        !std::memcmp(first.bytes.data(), "Rar!\x1a\x07", 6))
      rar.push_back({i, first.name, first.size});
    else {
      auto n = lower(first.name);
      auto dot = n.find_last_of('.');
      auto ext = dot == n.npos ? "" : n.substr(dot + 1);
      if (n.ends_with(".rar") ||
          (ext.size() == 3 && ext[0] == 'r' && std::isdigit(uint8_t(ext[1])) &&
           std::isdigit(uint8_t(ext[2]))))
        rar.push_back({i, first.name, first.size});
    }
  }
  if (!rar.empty()) {
    auto mapped = stored_rar(rar, [&](size_t file, uint64_t pos, size_t n) {
      check(s.stopped, external, until);
      return s.read(file, pos, n, external, until);
    });
    media.insert(media.end(), mapped.begin(), mapped.end());
  }
  auto choice = select_media(media, requested, season, episode);
  s.media = media[size_t(choice)];
  if (!s.media.size)
    throw Error{Code::selection};
  check(s.stopped, external, until);
  return {s.start(), {}, s.media.size};
}
} // namespace usenet
