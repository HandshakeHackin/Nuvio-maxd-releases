// Native implementation informed by NuvioPlusIPTV's complete-file download
// flow. SPDX-License-Identifier: GPL-3.0-or-later
#include "video_downloads.hpp"
#include "download_storage.hpp"
#include "feature_http.h"
#include "http.h"
#include "http_credentials.hpp"
#include <algorithm>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <curl/curl.h>
#include <fcntl.h>
#include <mutex>
#include <set>
#include <sys/stat.h>
#include <unistd.h>
namespace sx::downloads {
namespace {
std::mutex disk;
std::atomic<bool> active{false};
constexpr uint64_t reserve = 256u << 20;
bool id_ok(const std::string &id) {
  return id.size() == 32 && std::all_of(id.begin(), id.end(), [](char c) {
           return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
         });
}
std::string path(const std::string &dir, const std::string &id,
                 bool part = false) {
  return id_ok(id) ? dir + "/" + id + (part ? ".part" : ".video") : "";
}
bool regular(const std::string &p, uint64_t bytes = 0) {
  struct stat s{};
  return lstat(p.c_str(), &s) == 0 && S_ISREG(s.st_mode) &&
         (!bytes || uint64_t(s.st_size) == bytes);
}
bool directory(const std::string &p) {
  struct stat s{};
  if (lstat(p.c_str(), &s) != 0) {
    if (errno != ENOENT || mkdir(p.c_str(), 0700) != 0)
      return false;
    return chmod(p.c_str(), 0700) == 0;
  }
  return S_ISDIR(s.st_mode) && chmod(p.c_str(), 0700) == 0;
}
FILE *exclusive(const std::string &p) {
  int fd = open(p.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
  if (fd < 0)
    return nullptr;
  FILE *f = fdopen(fd, "wb");
  if (!f) {
    close(fd);
    unlink(p.c_str());
  }
  return f;
}
bool persist(const std::string &dir, const std::vector<Entry> &list) {
  if (!directory(dir))
    return false;
  const auto target = dir + "/library.json", tmp = dir + "/library.new";
  struct stat s{};
  if (lstat(target.c_str(), &s) == 0 && !S_ISREG(s.st_mode))
    return false;
  if (lstat(tmp.c_str(), &s) == 0) {
    if (!S_ISREG(s.st_mode) || unlink(tmp.c_str()) != 0)
      return false;
  } else if (errno != ENOENT)
    return false;
  FILE *f = exclusive(tmp);
  if (!f)
    return false;
  json items = json::array();
  for (const auto &e : list)
    items.push_back({{"id", e.id},
                     {"content_id", e.content_id},
                     {"type", e.type},
                     {"title", e.title},
                     {"video_id", e.video_id},
                     {"episode", e.episode},
                     {"status", e.status},
                     {"error", e.error},
                     {"bytes", e.bytes},
                     {"added", e.added},
                     {"season", e.season},
                     {"number", e.number},
                     {"display_season", e.display_season},
                     {"display_number", e.display_number}});
  const auto raw = json{{"schema", 1}, {"items", items}}.dump();
  bool ok = fwrite(raw.data(), 1, raw.size(), f) == raw.size();
  ok = fflush(f) == 0 && ok;
  ok = fsync(fileno(f)) == 0 && ok;
  ok = fclose(f) == 0 && ok;
  if (ok)
    ok = rename(tmp.c_str(), target.c_str()) == 0;
  if (!ok)
    unlink(tmp.c_str());
  return ok;
}
std::vector<Entry> read(const std::string &dir, bool *valid = nullptr) {
  if (valid)
    *valid = false;
  std::vector<Entry> out;
  const auto p = dir + "/library.json";
  struct stat s{};
  if (lstat(dir.c_str(), &s) != 0) {
    if (valid && errno == ENOENT)
      *valid = true;
    return out;
  }
  if (!S_ISDIR(s.st_mode))
    return out;
  if (lstat(p.c_str(), &s) != 0) {
    if (valid && errno == ENOENT)
      *valid = true;
    return out;
  }
  if (!S_ISREG(s.st_mode) || s.st_size < 0 || s.st_size > 1024 * 1024)
    return out;
  FILE *f = fopen(p.c_str(), "rb");
  if (!f)
    return out;
  std::string raw(1024 * 1024 + 1, '\0');
  const auto n = fread(raw.data(), 1, raw.size(), f);
  const bool ok = !ferror(f);
  fclose(f);
  if (!ok || n > 1024 * 1024)
    return out;
  raw.resize(n);
  const auto root = json::parse(raw, nullptr, false);
  if (jnum(root, "schema") != 1 || !jobj(root, "items").is_array())
    return out;
  if (valid)
    *valid = root["items"].size() <= 128;
  std::set<std::string> seen;
  for (const auto &j : root["items"]) {
    if (out.size() >= 128)
      break;
    Entry e;
    e.id = jstr(j, "id");
    if (!id_ok(e.id) || !seen.insert(e.id).second) {
      if (valid)
        *valid = false;
      continue;
    }
    e.content_id = jstr(j, "content_id").substr(0, 2048);
    e.type = jstr(j, "type").substr(0, 40);
    e.title = jstr(j, "title").substr(0, 240);
    e.video_id = jstr(j, "video_id").substr(0, 2048);
    e.episode = jstr(j, "episode").substr(0, 160);
    e.status = jstr(j, "status");
    e.error = jstr(j, "error").substr(0, 240);
    const auto season = jnum(j, "season", -1), number = jnum(j, "number", -1),
               added = jnum(j, "added");
    const auto shown_season = jnum(j, "display_season", -1),
               shown_number = jnum(j, "display_number", -1);
    if (!std::isfinite(season) || !std::isfinite(number) ||
        !std::isfinite(shown_season) || !std::isfinite(shown_number) ||
        !std::isfinite(added) || added < 0 || added > 1e15) {
      if (valid)
        *valid = false;
      continue;
    }
    e.season = int(std::clamp(season, -1.0, 10000.0));
    e.number = int(std::clamp(number, -1.0, 100000.0));
    e.display_season = int(std::clamp(shown_season, -1.0, 10000.0));
    e.display_number = int(std::clamp(shown_number, -1.0, 100000.0));
    const double bytes = jnum(j, "bytes");
    if (bytes < 1 || bytes > double(max_file_bytes) || !std::isfinite(bytes)) {
      if (valid)
        *valid = false;
      continue;
    }
    e.bytes = uint64_t(bytes);
    e.added = int64_t(added);
    out.push_back(std::move(e));
  }
  return out;
}
bool space(const std::string &p, uint64_t needed) {
  const auto free = storage_free_bytes(p);
  return free && needed <= UINT64_MAX - reserve && *free >= needed + reserve;
}
uint64_t decimal(const std::string &s) {
  uint64_t n = 0;
  auto v = trim(s);
  auto r = std::from_chars(v.data(), v.data() + v.size(), n);
  return r.ec == std::errc() && r.ptr == v.data() + v.size() ? n : 0;
}
bool manifest(const std::string &url, const std::string &mime) {
  auto p = lower(url.substr(0, url.find_first_of("?#")));
  auto m = lower(mime);
  return ends_with(p, ".m3u8") || ends_with(p, ".m3u") ||
         ends_with(p, ".mpd") || m.find("mpegurl") != std::string::npos ||
         m.find("dash+xml") != std::string::npos || starts_with(m, "text/") ||
         m.find("json") != std::string::npos ||
         m.find("xml") != std::string::npos;
}
struct Transfer {
  long status = 0;
  uint64_t length = 0, range = 0, count = 0, expected = 0;
  std::string location, mime, encoding, head, error, dir;
  FILE *file = nullptr;
  bool probing = false;
  const std::atomic<bool> *cancel = nullptr;
  std::shared_ptr<Job> job;
};
size_t headers(char *p, size_t a, size_t b, void *opaque) {
  auto &t = *static_cast<Transfer *>(opaque);
  const size_t n = a * b;
  if (n > 16384)
    return 0;
  std::string s(p, n);
  if (starts_with(s, "HTTP/")) {
    t.length = t.range = 0;
    t.location.clear();
    t.mime.clear();
    t.encoding.clear();
    auto pos = s.find(' ');
    t.status = pos == std::string::npos
                   ? 0
                   : std::strtol(s.c_str() + pos + 1, nullptr, 10);
    return n;
  }
  const auto colon = s.find(':');
  if (colon == std::string::npos)
    return n;
  const auto k = lower(trim(s.substr(0, colon))), v = trim(s.substr(colon + 1));
  if (k == "content-length")
    t.length = decimal(v);
  else if (k == "location")
    t.location = v;
  else if (k == "content-type")
    t.mime = v;
  else if (k == "content-encoding")
    t.encoding = lower(v);
  else if (k == "content-range") {
    const auto slash = v.find('/');
    if (slash != std::string::npos)
      t.range = decimal(v.substr(slash + 1));
  }
  return n;
}
size_t body(char *p, size_t a, size_t b, void *opaque) {
  auto &t = *static_cast<Transfer *>(opaque);
  const size_t n = a * b;
  if (t.status < 200 || t.status >= 300)
    return 0;
  if (t.cancel && t.cancel->load())
    return 0;
  if (t.probing) {
    const auto take = std::min(n, size_t(512) - t.head.size());
    t.head.append(p, take);
    return t.head.size() >= 512 ? 0 : n;
  }
  if (t.status != 200 || manifest("", t.mime) ||
      (!t.encoding.empty() && t.encoding != "identity")) {
    t.error = "This source is not a complete direct video file.";
    return 0;
  }
  if (!t.expected || n > t.expected - t.count ||
      (t.length && t.length != t.expected)) {
    t.error = "The source file size changed. Choose the source again.";
    return 0;
  }
  if (t.count == 0 || t.count / (16u << 20) != (t.count + n) / (16u << 20))
    if (!space(t.dir, n)) {
      t.error = "Not enough free storage for this download.";
      return 0;
    }
  if (t.head.size() < 512) {
    const auto take = std::min(n, size_t(512) - t.head.size());
    t.head.append(p, take);
    if (t.head.size() == 512 && !video_header(t.head)) {
      t.error = "The source did not return a supported video file.";
      return 0;
    }
  }
  if (!t.file || fwrite(p, 1, n, t.file) != n) {
    t.error = "Could not write the download. Check free storage.";
    return 0;
  }
  t.count += n;
  if (t.job)
    t.job->bytes = t.count;
  return n;
}
int progress(void *p, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
  const auto *t = static_cast<Transfer *>(p);
  return t->cancel && t->cancel->load() ? 1 : 0;
}
std::string redirect(const std::string &from, const std::string &to) {
  CURLU *u = curl_url();
  if (!u)
    return {};
  std::string out;
  char *p = nullptr;
  if (curl_url_set(u, CURLUPART_URL, from.c_str(), 0) == CURLUE_OK &&
      curl_url_set(u, CURLUPART_URL, to.c_str(), 0) == CURLUE_OK &&
      curl_url_get(u, CURLUPART_URL, &p, 0) == CURLUE_OK) {
    out = p;
    curl_free(p);
  }
  curl_url_cleanup(u);
  return out;
}
bool request(const Request &request, bool head, Transfer &t) {
  const auto origin = http_credentials::origin(request.url);
  if (origin.empty() || !feature_http::safe_url(request.url, false)) {
    t.error = "Choose an HTTP or HTTPS direct video source.";
    return false;
  }
  auto target = request.url;
  const bool secure = starts_with(origin, "https:");
  const auto deadline = std::chrono::steady_clock::now() +
                        std::chrono::seconds(t.probing ? 15 : 10800);
  for (int hop = 0; hop < 9; ++hop) {
    if (!feature_http::safe_url(target, secure)) {
      t.error = "Download redirect used an unsupported or insecure address.";
      return false;
    }
    if (manifest(target, "")) {
      t.error = "Live streams and HLS/DASH playlists cannot be downloaded.";
      return false;
    }
    if (t.cancel && t.cancel->load()) {
      t.error = "Download cancelled.";
      return false;
    }
    const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
                          deadline - std::chrono::steady_clock::now())
                          .count();
    if (left <= 0) {
      t.error = "Download timed out.";
      return false;
    }
    CURL *c = curl_easy_init();
    if (!c) {
      t.error = "Could not start the download connection.";
      return false;
    }
    http_setup_handle(c);
    curl_easy_setopt(c, CURLOPT_URL, target.c_str());
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, 10000L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, long(left));
    curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 1024L);
    curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 30L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, kUserAgent);
    if (!http_ca_bundle().empty())
      curl_easy_setopt(c, CURLOPT_CAINFO, http_ca_bundle().c_str());
    curl_easy_setopt(c, CURLOPT_HEADERFUNCTION, headers);
    curl_easy_setopt(c, CURLOPT_HEADERDATA, &t);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, body);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &t);
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, progress);
    curl_easy_setopt(c, CURLOPT_XFERINFODATA, &t);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(c, CURLOPT_NOBODY, head ? 1L : 0L);
    if (t.probing && !head)
      curl_easy_setopt(c, CURLOPT_RANGE, "0-511");
    curl_slist *list = nullptr;
    list = curl_slist_append(list, "Accept-Encoding: identity");
    if (http_credentials::origin(target) == origin)
      for (const auto &h : http_credentials::filter(request.headers, target)) {
        const auto colon = h.find(':');
        if (colon == std::string::npos ||
            h.find_first_of("\r\n") != std::string::npos)
          continue;
        const auto key = lower(trim(h.substr(0, colon)));
        if (key == "host" || key == "range" || key == "content-length" ||
            key == "accept-encoding" || key == "connection")
          continue;
        list = curl_slist_append(list, h.c_str());
      }
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, list);
    const auto rc = curl_easy_perform(c);
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &t.status);
    curl_slist_free_all(list);
    curl_easy_cleanup(c);
    if (t.status >= 300 && t.status < 400 && !t.location.empty()) {
      target = redirect(target, t.location);
      if (target.empty()) {
        t.error = "Invalid download redirect.";
        return false;
      }
      continue;
    }
    if (t.cancel && t.cancel->load()) {
      t.error = "Download cancelled.";
      return false;
    }
    if (manifest(target, t.mime)) {
      t.error = "Live streams and HLS/DASH playlists cannot be downloaded.";
      return false;
    }
    if (t.probing &&
        (rc == CURLE_OK || (rc == CURLE_WRITE_ERROR && t.head.size() == 512)) &&
        (t.status == 200 || t.status == 206))
      return true;
    if (rc != CURLE_OK || t.status != 200) {
      if (t.error.empty())
        t.error = t.status >= 400
                      ? "Download source returned HTTP " +
                            std::to_string(t.status) + "."
                      : "Download connection failed. Choose the source again.";
      return false;
    }
    return true;
  }
  t.error = "Too many download redirects.";
  return false;
}
} // namespace
bool video_header(const std::string &s) {
  const auto mark = [&](size_t p, const char *x) {
    return s.size() >= p + std::strlen(x) &&
           s.compare(p, std::strlen(x), x) == 0;
  };
  const auto b = [&](size_t n) {
    return n < s.size() ? static_cast<unsigned char>(s[n]) : 0;
  };
  return (s.size() >= 16 && mark(4, "ftyp")) ||
         (b(0) == 0x1a && b(1) == 0x45 && b(2) == 0xdf && b(3) == 0xa3) ||
         (mark(0, "RIFF") && mark(8, "AVI ")) ||
         (b(0) == 0x47 && b(188) == 0x47 && b(376) == 0x47) ||
         (b(4) == 0x47 && b(196) == 0x47 && b(388) == 0x47) ||
         (s.size() > 4 && b(0) == 0 && b(1) == 0 && b(2) == 1 && b(3) == 0xba);
}
std::string size_label(uint64_t bytes) {
  char b[40];
  std::snprintf(b, sizeof(b), bytes >= gib ? "%.2f GB" : "%.1f MB",
                bytes >= gib ? double(bytes) / gib
                             : double(bytes) / (1u << 20));
  return b;
}
Probe probe(const Request &r, const std::atomic<bool> *cancel) {
  Transfer t;
  t.probing = true;
  t.cancel = cancel;
  bool ok = request(r, true, t);
  uint64_t bytes = t.length;
  if (!ok || !bytes) {
    t = {};
    t.probing = true;
    t.cancel = cancel;
    ok = request(r, false, t);
    bytes = t.status == 206 ? t.range : t.length;
  }
  Probe p;
  if (!ok)
    p.error =
        t.error.empty() ? "Could not check the source file size." : t.error;
  else if (!bytes || bytes > max_file_bytes)
    p.error =
        "The source must report a complete video file no larger than 100 GB.";
  else if (!t.head.empty() && !video_header(t.head))
    p.error = "The source did not return a supported video file.";
  else
    p.bytes = bytes;
  return p;
}
bool Store::busy() { return active.load(); }
std::vector<Entry> Store::entries() const {
  std::lock_guard<std::mutex> lock(disk);
  bool valid = false;
  auto list = read(dir_, &valid);
  bool changed = false;
  if (valid && !active)
    for (auto &e : list)
      if (e.status == "downloading") {
        e.status = regular(path(dir_, e.id), e.bytes) ? "ready" : "interrupted";
        e.error = e.status == "ready"
                      ? ""
                      : "Download interrupted. Choose the source again.";
        unlink(path(dir_, e.id, true).c_str());
        changed = true;
      }
  if (changed)
    persist(dir_, list);
  return list;
}
bool Store::download(const Request &r, Entry e, const Probe &p, uint64_t quota,
                     const std::shared_ptr<Job> &job) {
  if (!job)
    return false;
  if (job->cancel || !id_ok(e.id) || !p.ok() || p.bytes > max_file_bytes ||
      active.exchange(true)) {
    job->done = true;
    return false;
  }
  struct Release {
    std::shared_ptr<Job> job;
    ~Release() {
      active = false;
      job->done = true;
    }
  } release{job};
  const auto finish = [&](const std::string &status, const std::string &error) {
    std::lock_guard<std::mutex> lock(disk);
    bool valid = false;
    auto list = read(dir_, &valid);
    if (!valid) {
      job->error =
          "The download library could not be read. Keep your saved files.";
      return false;
    }
    bool found = false;
    for (auto &row : list)
      if (row.id == e.id) {
        found = true;
        row.status = status;
        row.error = error;
      }
    return found && persist(dir_, list);
  };
  {
    std::lock_guard<std::mutex> lock(disk);
    bool valid = false;
    auto list = read(dir_, &valid);
    if (!valid) {
      job->error =
          "The download library could not be read. Keep your saved files.";
      return false;
    }
    uint64_t used = 0;
    for (const auto &x : list)
      if (x.status == "ready")
        used += x.bytes;
    if (list.size() >= 128 || quota > max_file_bytes || used > quota ||
        p.bytes > quota - used) {
      job->error =
          "Download limit reached. Delete videos or raise the storage limit.";
      job->done = true;
      return false;
    }
    if (!directory(dir_)) {
      job->error = "Could not create the profile's download folder.";
      return false;
    }
    const auto free = storage_free_bytes(dir_);
    if (!free) {
      job->error = "Free storage could not be checked on this PS5.";
      return false;
    }
    if (*free < p.bytes + reserve) {
      job->error = "Not enough free storage for this download.";
      return false;
    }
    if (std::any_of(list.begin(), list.end(),
                    [&](const auto &x) { return x.id == e.id; })) {
      job->done = true;
      return false;
    }
    e.bytes = p.bytes;
    e.status = "downloading";
    e.error.clear();
    e.added = now_epoch_ms();
    list.push_back(e);
    if (!persist(dir_, list)) {
      job->done = true;
      return false;
    }
  }
  Transfer t;
  t.expected = p.bytes;
  t.cancel = &job->cancel;
  t.job = job;
  t.dir = dir_;
  t.file = exclusive(path(dir_, e.id, true));
  const bool owns_partial = t.file != nullptr;
  bool ok = t.file && request(r, false, t);
  if (ok && (t.count != p.bytes || !video_header(t.head))) {
    t.error = "The video download was incomplete.";
    ok = false;
  }
  if (t.file) {
    ok = fflush(t.file) == 0 && ok;
    ok = fsync(fileno(t.file)) == 0 && ok;
    ok = fclose(t.file) == 0 && ok;
    t.file = nullptr;
  }
  if (job->cancel)
    ok = false;
  if (ok) {
    struct stat s{};
    if (lstat(path(dir_, e.id).c_str(), &s) == 0 ||
        rename(path(dir_, e.id, true).c_str(), path(dir_, e.id).c_str()) != 0)
      ok = false;
  }
  if (ok && !finish("ready", "")) {
    unlink(path(dir_, e.id).c_str());
    ok = false;
  }
  if (!ok) {
    if (owns_partial)
      unlink(path(dir_, e.id, true).c_str());
    job->error = t.error.empty() ? "Could not finish the download. Check "
                                   "storage and choose the source again."
                                 : t.error;
    finish(job->cancel ? "cancelled" : "failed", job->error);
  }
  job->done = true;
  return ok;
}
bool Store::erase(const std::string &id) {
  if (!id_ok(id) || active)
    return false;
  std::lock_guard<std::mutex> lock(disk);
  bool valid = false;
  auto list = read(dir_, &valid);
  if (!valid)
    return false;
  auto it = std::find_if(list.begin(), list.end(),
                         [&](const auto &e) { return e.id == id; });
  if (it == list.end())
    return false;
  for (bool part : {false, true}) {
    auto p = path(dir_, id, part);
    struct stat s{};
    if (lstat(p.c_str(), &s) == 0) {
      if (!S_ISREG(s.st_mode) || unlink(p.c_str()) != 0)
        return false;
    } else if (errno != ENOENT)
      return false;
  }
  list.erase(it);
  return persist(dir_, list);
}
std::string Store::playback_path(const std::string &id) const {
  if (!id_ok(id))
    return {};
  std::lock_guard<std::mutex> lock(disk);
  for (const auto &e : read(dir_))
    if (e.id == id && e.status == "ready") {
      auto p = path(dir_, id);
      if (!regular(p, e.bytes))
        return {};
      FILE *f = fopen(p.c_str(), "rb");
      if (!f)
        return {};
      char h[512];
      const auto n = fread(h, 1, sizeof(h), f);
      fclose(f);
      return video_header(std::string(h, n)) ? p : "";
    }
  return {};
}
} // namespace sx::downloads
