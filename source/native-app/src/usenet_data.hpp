// Bounded metadata and byte mappings; archive names never become disk paths.
#pragma once
#include "usenet.h"
#include <cstdint>
#include <functional>
namespace usenet {
using Bytes = std::vector<uint8_t>;
inline constexpr uint64_t max_file = uint64_t(128) << 30;
inline constexpr size_t max_nzb = 8u << 20, max_article = 8u << 20,
                        max_files = 512, max_segments = 100000;
struct Segment {
  unsigned number = 0;
  std::string id;
};
struct NzbFile {
  std::string name;
  std::vector<Segment> segments;
};
std::vector<NzbFile> parse_nzb(const std::string &);
struct Release {
  std::string title, url;
  uint64_t bytes = 0;
};
std::vector<Release> parse_newznab(const std::string &, const std::string &base,
                                   size_t limit = 25);
struct Article {
  std::string name;
  uint64_t size = 0, begin = 0, end = 0;
  unsigned part = 0;
  Bytes bytes;
};
Article decode_yenc(const std::string &);
bool video_name(const std::string &);
bool natural_less(const std::string &, const std::string &);
struct Volume {
  size_t file = 0;
  std::string name;
  uint64_t size = 0;
};
struct Extent {
  size_t file = 0;
  uint64_t offset = 0, length = 0;
};
struct Media {
  std::string name;
  uint64_t size = 0;
  std::vector<Extent> parts;
};
using Read = std::function<Bytes(size_t, uint64_t, size_t)>;
std::vector<Media> stored_rar(std::vector<Volume>, const Read &);
int select_media(const std::vector<Media> &, int requested, int season,
                 int episode);
} // namespace usenet
