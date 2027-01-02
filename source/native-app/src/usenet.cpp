// User-configured Newznab search and native Usenet session ownership.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "usenet.h"
#include "../gl/download_files.hpp"
#include "usenet_data.hpp"
#include "usenet_runtime.hpp"
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <curl/curl.h>
#include <fcntl.h>
#include <mutex>
#include <set>
#include <sys/stat.h>
#include <unistd.h>
namespace usenet {
const char *message(Code c) {
  switch (c) {
  case Code::cancelled:
    return "Usenet request cancelled.";
  case Code::invalid_settings:
    return "Configure an enabled Usenet provider and indexer first.";
  case Code::tls:
    return "Usenet TLS verification failed. Check the server name and "
           "certificate.";
  case Code::auth:
    return "Usenet provider rejected the account credentials.";
  case Code::indexer:
    return "Indexer request failed. Check its URL, API path and key.";
  case Code::nzb:
    return "The indexer returned an invalid or oversized NZB.";
  case Code::article:
    return "Required Usenet articles are missing. Try another release or "
           "provider.";
  case Code::damaged:
    return "Usenet article validation failed. Try another release.";
  case Code::archive:
    return "This archive is incomplete or unsupported.";
  case Code::compressed:
    return "Compressed RAR is not supported in this test. Choose a stored RAR "
           "or direct video release.";
  case Code::encrypted:
    return "Password-protected archives are not supported in this test.";
  case Code::selection:
    return "No unambiguous video for this title or episode was found. Try "
           "another release.";
  case Code::timeout:
    return "Usenet preparation timed out. Try another release or check the "
           "connection.";
  case Code::range:
    return "Invalid Usenet media range.";
  default:
    return "Usenet connection failed. Check the provider and network.";
  }
}
namespace {
bool text(const std::string &s, size_t max = 1024) {
  return s.size() <= max &&
         std::none_of(s.begin(), s.end(),
                      [](unsigned char c) { return c < 32 || c == 127; });
}
int setting_number(const json &row, const char *key, int fallback,
                   int maximum) {
  const double n = jnum(row, key, fallback);
  return std::isfinite(n) && n >= 1 && n <= maximum && n == std::trunc(n)
             ? int(n)
             : -1;
}
std::string endpoint(const Indexer &i) {
  auto base = i.url;
  while (base.ends_with('/'))
    base.pop_back();
  return base + i.path;
}
std::string absolute(const std::string &base, const std::string &target) {
  CURLU *u = curl_url();
  char *p = nullptr;
  std::string out;
  if (u && curl_url_set(u, CURLUPART_URL, base.c_str(), 0) == CURLUE_OK &&
      curl_url_set(u, CURLUPART_URL, target.c_str(), 0) == CURLUE_OK &&
      curl_url_get(u, CURLUPART_URL, &p, 0) == CURLUE_OK)
    out = p;
  if (p)
    curl_free(p);
  if (u)
    curl_url_cleanup(u);
  return out;
}
feature_http::Response get_nzb(const feature_http::Request &request,
                               std::string url,
                               const std::atomic<bool> *cancel) {
  bool secure = url.starts_with("https://");
  for (unsigned n = 0; n < 5; ++n) {
    if (!feature_http::safe_url(url, secure))
      throw Error{Code::nzb};
    feature_http::Query q;
    q.url = url;
    q.https_only = secure;
    q.limit = max_nzb;
    q.timeout_ms = 30000;
    const auto r = request(q, cancel);
    if (cancel && *cancel)
      throw Error{Code::cancelled};
    if (r.status >= 300 && r.status < 400 && !r.location.empty()) {
      url = absolute(url, r.location);
      continue;
    }
    if (!r.ok())
      throw Error{Code::indexer};
    return r;
  }
  throw Error{Code::indexer};
}
} // namespace
bool valid(const Provider &p, bool complete) {
  if (p.host.empty() || p.host.size() > 253 || p.port < 1 || p.port > 65535 ||
      p.priority < 1 || p.priority > 100 || !text(p.user, 512) ||
      !text(p.password, 1024))
    return false;
  for (unsigned char c : p.host)
    if (!std::isalnum(c) && c != '.' && c != '-' && c != ':' && c != '[' &&
        c != ']')
      return false;
  if (!feature_http::safe_url(std::string(p.tls ? "https://" : "http://") +
                                  p.host + ":" + std::to_string(p.port) + "/",
                              false))
    return false;
  return !complete || p.user.empty() || !p.password.empty();
}
bool valid(const Indexer &i, bool complete) {
  if (!feature_http::safe_url(i.url, false) || i.url.find('?') != i.url.npos ||
      i.priority < 1 || i.priority > 100 || !text(i.key) || i.path.empty() ||
      i.path.front() != '/' || i.path.size() > 1024 ||
      i.path.find_first_of("?#\r\n") != i.path.npos ||
      !feature_http::safe_url(endpoint(i), false))
    return false;
  return !complete || !i.key.empty();
}
bool configured(const Settings &s) {
  return s.enabled && s.accepted &&
         std::any_of(s.providers.begin(), s.providers.end(),
                     [](const auto &p) { return p.enabled && valid(p); }) &&
         std::any_of(s.indexers.begin(), s.indexers.end(),
                     [](const auto &i) { return i.enabled && valid(i); });
}
Settings from_json(const json &j) {
  Settings s;
  if (!j.is_object())
    return s;
  s.accepted = jbool(j, "accepted");
  s.enabled = s.accepted && jbool(j, "enabled");
  if (jobj(j, "providers").is_array())
    for (const auto &row : j["providers"]) {
      if (s.providers.size() >= 8)
        break;
      Provider p;
      p.host = jstr(row, "host");
      p.user = jstr(row, "user");
      p.password = jstr(row, "password");
      p.port = setting_number(row, "port", 563, 65535);
      p.priority = setting_number(row, "priority", 1, 100);
      p.tls = jbool(row, "tls", true);
      p.enabled = jbool(row, "enabled", true);
      if (valid(p, false))
        s.providers.push_back(p);
    }
  if (jobj(j, "indexers").is_array())
    for (const auto &row : j["indexers"]) {
      if (s.indexers.size() >= 8)
        break;
      Indexer i;
      i.url = jstr(row, "url");
      i.path = jstr(row, "path", "/api");
      i.key = jstr(row, "key");
      i.priority = setting_number(row, "priority", 1, 100);
      i.enabled = jbool(row, "enabled", true);
      if (valid(i, false))
        s.indexers.push_back(i);
    }
  return s;
}
json to_json(const Settings &s) {
  json j{{"schema", 1},
         {"enabled", s.enabled},
         {"accepted", s.accepted},
         {"providers", json::array()},
         {"indexers", json::array()}};
  for (const auto &p : s.providers)
    j["providers"].push_back({{"host", p.host},
                              {"port", p.port},
                              {"tls", p.tls},
                              {"user", p.user},
                              {"password", p.password},
                              {"priority", p.priority},
                              {"enabled", p.enabled}});
  for (const auto &i : s.indexers)
    j["indexers"].push_back({{"url", i.url},
                             {"path", i.path},
                             {"key", i.key},
                             {"priority", i.priority},
                             {"enabled", i.enabled}});
  return j;
}
Settings load(const std::string &path) {
  // Reuse the verified descriptor ABI: pathname lstat and SDK stat-layout
  // assumptions caused the console compatibility failures in #37.
  namespace files = sx::downloads::files;
  const int fd = files::open_readonly(path);
  if (fd < 0)
    return {};
  const auto info = files::descriptor(fd);
  if (info.kind != files::Kind::regular || info.bytes > 65536) {
    close(fd);
    return {};
  }
  std::string data(size_t(info.bytes), '\0');
  size_t at = 0;
  while (at < data.size()) {
    const auto n = read(fd, data.data() + at, data.size() - at);
    if (n < 0 && errno == EINTR)
      continue;
    if (n <= 0) {
      close(fd);
      return {};
    }
    at += size_t(n);
  }
  close(fd);
  const auto j = json::parse(data, nullptr, false);
  try {
    return from_json(j);
  } catch (...) {
    return {};
  }
}
bool save(const std::string &path, const Settings &s) {
  if (s.providers.size() > 8 || s.indexers.size() > 8)
    return false;
  for (const auto &p : s.providers)
    if (!valid(p, false))
      return false;
  for (const auto &i : s.indexers)
    if (!valid(i, false))
      return false;
  auto body = to_json(s).dump();
  if (body.size() > 65536)
    return false;
  std::string name = path + ".tmp.XXXXXX";
  std::vector<char> temp(name.begin(), name.end());
  temp.push_back(0);
  int fd = mkstemp(temp.data());
  if (fd < 0)
    return false;
  bool ok = fchmod(fd, 0600) == 0;
  size_t at = 0;
  while (ok && at < body.size()) {
    auto n = write(fd, body.data() + at, body.size() - at);
    if (n <= 0)
      ok = false;
    else
      at += size_t(n);
  }
  ok = fsync(fd) == 0 && ok;
  ok = close(fd) == 0 && ok;
  if (!ok || rename(temp.data(), path.c_str())) {
    unlink(temp.data());
    return false;
  }
  return true;
}
struct Service::Impl {
  feature_http::Request request;
  mutable std::mutex mutex;
  Settings settings;
  uint64_t generation = 0;
  std::shared_ptr<Runtime> active;
  explicit Impl(feature_http::Request r) : request(std::move(r)) {}
};
Service::Service(feature_http::Request r)
    : impl_(std::make_shared<Impl>(std::move(r))) {}
Service::~Service() { stop(); }
void Service::configure(const Settings &s) {
  std::shared_ptr<Runtime> old;
  {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    old = std::move(impl_->active);
    impl_->settings = s;
    ++impl_->generation;
  }
  if (old)
    old->cancel();
}
bool Service::ready() const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  return configured(impl_->settings);
}
void Service::stop() {
  std::shared_ptr<Runtime> old;
  {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    old = std::move(impl_->active);
    ++impl_->generation;
  }
  if (old)
    old->cancel();
}
Search Service::search(const Meta &meta, const std::string &video_id,
                       const std::atomic<bool> *cancel) const {
  Settings settings;
  uint64_t generation;
  {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    settings = impl_->settings;
    generation = impl_->generation;
  }
  Search result;
  if (!configured(settings))
    return result;
  auto indexers = settings.indexers;
  std::stable_sort(
      indexers.begin(), indexers.end(),
      [](const auto &a, const auto &b) { return a.priority < b.priority; });
  const bool series = meta.type == "series";
  int season = -1, episode = -1;
  for (const auto &v : meta.videos)
    if (v.id == video_id) {
      season = v.imdb_episode > 0 ? v.imdb_season : v.season;
      episode = v.imdb_episode > 0 ? v.imdb_episode : v.episode;
      break;
    }
  if (series && episode < 0) {
    auto parts = split(video_id, ':');
    if (parts.size() >= 3)
      try {
        season = std::stoi(parts[parts.size() - 2]);
        episode = std::stoi(parts.back());
      } catch (...) {
      }
  }
  std::string imdb = meta.imdb_id;
  if (imdb.empty() && meta.id.starts_with("tt"))
    imdb = meta.id;
  if (imdb.starts_with("tt"))
    imdb.erase(0, 2);
  if (imdb.empty() ||
      !std::all_of(imdb.begin(), imdb.end(),
                   [](unsigned char c) { return std::isdigit(c); }))
    imdb.clear();
  std::set<std::string> seen;
  size_t success = 0;
  for (const auto &indexer : indexers) {
    if (cancel && *cancel) {
      result.error = message(Code::cancelled);
      return result;
    }
    if (!indexer.enabled || !valid(indexer))
      continue;
    try {
      std::string query =
          endpoint(indexer) + "?t=" + (series ? "tvsearch" : "movie") +
          "&o=xml&limit=25&apikey=" + feature_http::encode(indexer.key);
      if (!imdb.empty())
        query += "&imdbid=" + imdb;
      else
        query += "&q=" + feature_http::encode(meta.name);
      if (series && season >= 0 && episode > 0)
        query += "&season=" + std::to_string(season) +
                 "&ep=" + std::to_string(episode);
      feature_http::Query q;
      q.url = query;
      q.https_only = indexer.url.starts_with("https://");
      q.limit = max_nzb;
      q.timeout_ms = 20000;
      auto response = impl_->request(q, cancel);
      if (cancel && *cancel)
        throw Error{Code::cancelled};
      if (!response.ok())
        throw Error{Code::indexer};
      auto rows = parse_newznab(response.body, indexer.url, 25);
      ++success;
      for (const auto &row : rows)
        if (seen.insert(row.url).second && result.streams.size() < 100) {
          ::Stream stream;
          stream.name = "Usenet";
          stream.addon = "Usenet";
          stream.description = row.title;
          stream.filename = row.title;
          stream.nzb_url = row.url;
          stream.usenet_source = true;
          stream.video_size = double(row.bytes);
          result.streams.push_back(std::move(stream));
        }
    } catch (const Error &e) {
      if (e.code == Code::cancelled) {
        result.error = message(e.code);
        return result;
      }
    } catch (...) {
    }
  }
  {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (generation != impl_->generation) {
      result.streams.clear();
      result.error = message(Code::cancelled);
      return result;
    }
  }
  if (!success)
    result.error = message(Code::indexer);
  return result;
}
Playback Service::open(const ::Stream &stream, int season, int episode,
                       const std::atomic<bool> *cancel) {
  if (cancel && *cancel)
    return {{}, message(Code::cancelled), 0};
  Settings settings;
  std::shared_ptr<Runtime> runtime, old;
  {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (cancel && *cancel)
      return {{}, message(Code::cancelled), 0};
    if (!configured(impl_->settings))
      return {{}, message(Code::invalid_settings), 0};
    settings = impl_->settings;
    runtime = std::make_shared<Runtime>(settings.providers);
    old = std::move(impl_->active);
    impl_->active = runtime;
  }
  if (old)
    old->cancel();
  try {
    auto response = get_nzb(impl_->request, stream.nzb_url, cancel);
    return runtime->prepare(response.body, stream.file_idx, season, episode,
                            cancel);
  } catch (const Error &e) {
    runtime->cancel();
    return {{}, message(e.code), 0};
  } catch (...) {
    runtime->cancel();
    return {{}, message(Code::network), 0};
  }
}
std::string Service::test(const Provider &p,
                          const std::atomic<bool> *cancel) const {
  try {
    Runtime::check_provider(p, cancel);
    return {};
  } catch (const Error &e) {
    return message(e.code);
  } catch (...) {
    return message(Code::network);
  }
}
std::string Service::test(const Indexer &i,
                          const std::atomic<bool> *cancel) const {
  if (!valid(i))
    return message(Code::invalid_settings);
  feature_http::Query q;
  q.url = endpoint(i) + "?t=caps&o=xml&apikey=" + feature_http::encode(i.key);
  q.https_only = i.url.starts_with("https://");
  q.limit = 1u << 20;
  q.timeout_ms = 20000;
  try {
    const auto r = impl_->request(q, cancel);
    if (cancel && *cancel)
      return message(Code::cancelled);
    if (!r.ok() || r.body.find("<caps") == r.body.npos ||
        r.body.find("<error") != r.body.npos)
      return message(Code::indexer);
    return {};
  } catch (...) {
    return message(Code::indexer);
  }
}
} // namespace usenet
