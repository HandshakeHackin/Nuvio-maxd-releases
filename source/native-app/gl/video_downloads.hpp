// Complete direct video files, saved privately per profile. No source URLs or
// request headers are persisted. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "util.h"
#include <atomic>
#include <memory>
namespace sx::downloads {
inline constexpr const char *scheme = "maxd-download://";
constexpr uint64_t gib = uint64_t(1) << 30, max_file_bytes = 100 * gib;
struct Request {
  std::string url;
  std::vector<std::string> headers;
};
struct Probe {
  uint64_t bytes = 0;
  std::string error;
  bool ok() const { return bytes > 0 && error.empty(); }
};
struct Entry {
  std::string id, content_id, type, title, video_id, episode, status, error;
  uint64_t bytes = 0;
  int64_t added = 0;
  int season = -1, number = -1;
  int display_season = -1, display_number = -1;
};
struct Job {
  std::atomic<bool> cancel{false}, done{false};
  std::atomic<uint64_t> bytes{0};
  std::string id;
  std::string error; // Read only after the job completes.
};
Probe probe(const Request &, const std::atomic<bool> *cancel = nullptr);
bool video_header(const std::string &);
std::string size_label(uint64_t);
class Store {
public:
  explicit Store(std::string profile)
      : dir_(std::move(profile) + "/video-downloads") {}
  std::vector<Entry> entries() const;
  bool download(const Request &, Entry, const Probe &, uint64_t quota,
                const std::shared_ptr<Job> &);
  bool erase(const std::string &id);
  std::string playback_path(const std::string &id) const;
  static bool busy();

private:
  std::string dir_;
};
} // namespace sx::downloads
