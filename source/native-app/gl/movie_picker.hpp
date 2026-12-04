// Native random movie discovery. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "feature_http.h"
#include "model.hpp"
#include <functional>
#include <set>
namespace sx::movie_picker {
struct Genre {
  int id;
  const char *name;
};
inline constexpr Genre genres[] = {
    {0, "Any genre"},         {28, "Action"},    {12, "Adventure"},
    {16, "Animation"},        {35, "Comedy"},    {80, "Crime"},
    {99, "Documentary"},      {18, "Drama"},     {10751, "Family"},
    {14, "Fantasy"},          {36, "History"},   {27, "Horror"},
    {10402, "Music"},         {9648, "Mystery"}, {10749, "Romance"},
    {878, "Science Fiction"}, {53, "Thriller"},  {10752, "War"},
    {37, "Western"}};
inline constexpr const char *eras[] = {"All time", "2020s",      "2010s",
                                       "2000s",    "1990s",      "1980s",
                                       "1970s",    "Before 1970"};
inline constexpr const char *ratings[] = {"Any rating", "G", "PG",
                                          "PG-13",      "R", "NC-17"};
struct Filters {
  int genre = 0, era = 0, rating = 0;
  bool unwatched = true;
};
Filters load(const json &);
json save(const Filters &);
// Sample loaded lists across their bounded prefix, rather than always taking
// the first 200 titles. Returned indices are unique and deterministic by seed.
std::vector<size_t> sample_indices(size_t, uint64_t);
struct Request {
  Filters filters;
  bool discover = true;
  std::vector<std::string> catalog_urls;
  std::vector<Item> library;
  std::set<std::string> watched, recent;
  std::string language = "en", today;
  uint64_t seed = 0;
};
struct Result {
  Item item;
  std::set<std::string> aliases;
  std::string rating, error;
  bool selected = false, broadened = false;
};
// Paths contain validated IDs/filters only. The provider owns its TMDB key.
using Metadata =
    std::function<json(const std::string &, const std::atomic<bool> *, long)>;
Result choose(const Request &, const Metadata &, const std::atomic<bool> *,
              const feature_http::Request & = {});
bool matches(const Item &, const Filters &, const std::string &today);
} // namespace sx::movie_picker
