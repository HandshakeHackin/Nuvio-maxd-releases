// Standalone bounded NNTP/Newznab streaming. Credentials remain in the profile.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "feature_http.h"
#include "stremio.h"
#include <memory>
namespace usenet {
enum class Code {
  cancelled,
  invalid_settings,
  network,
  tls,
  auth,
  indexer,
  nzb,
  article,
  damaged,
  archive,
  compressed,
  encrypted,
  selection,
  timeout,
  range
};
const char *message(Code);
struct Error {
  Code code;
};
struct Provider {
  std::string host, user, password;
  int port = 563, priority = 1;
  bool tls = true, enabled = true;
};
struct Indexer {
  std::string url, path = "/api", key;
  int priority = 1;
  bool enabled = true;
};
struct Settings {
  bool enabled = false, accepted = false;
  std::vector<Provider> providers;
  std::vector<Indexer> indexers;
};
bool valid(const Provider &, bool complete = true);
bool valid(const Indexer &, bool complete = true);
bool configured(const Settings &);
Settings from_json(const json &);
json to_json(const Settings &);
Settings load(const std::string &);
bool save(const std::string &, const Settings &);
struct Search {
  std::vector<::Stream> streams;
  std::string error;
};
struct Playback {
  std::string url, error;
  uint64_t bytes = 0;
};
class Service {
public:
  explicit Service(feature_http::Request request = feature_http::perform);
  ~Service();
  void configure(const Settings &);
  bool ready() const;
  Search search(const Meta &, const std::string &video_id,
                const std::atomic<bool> *cancel = nullptr) const;
  Playback open(const ::Stream &, int season, int episode,
                const std::atomic<bool> *cancel = nullptr);
  void stop();
  std::string test(const Provider &,
                   const std::atomic<bool> *cancel = nullptr) const;
  std::string test(const Indexer &,
                   const std::atomic<bool> *cancel = nullptr) const;

private:
  struct Impl;
  std::shared_ptr<Impl> impl_;
};
} // namespace usenet
