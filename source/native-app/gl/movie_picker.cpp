// SPDX-License-Identifier: GPL-3.0-or-later
#include "movie_picker.hpp"
#include "age_ratings.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <numeric>
#include <random>
namespace sx::movie_picker {
namespace {
constexpr size_t body_limit = 1u << 20, pool_limit = 200;
bool digits(const std::string &s) {
  return !s.empty() && s.size() <= 12 &&
         s.find_first_not_of("0123456789") == std::string::npos;
}
bool imdb(const std::string &s) {
  return s.starts_with("tt") && digits(s.substr(2));
}
bool identity(const std::string &s) {
  return !s.empty() && s.size() <= 128 &&
         s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVW"
                             "XYZ0123456789:_-") == std::string::npos;
}
std::string text(const json &j, const char *key, size_t cap = 240) {
  auto s = jstr(j, key);
  if (s.size() > cap) {
    auto n = cap;
    while (n && (static_cast<unsigned char>(s[n]) & 0xc0) == 0x80)
      --n;
    s.resize(n);
  }
  return s;
}
bool date(const std::string &s) {
  if (s.size() != 10 || s[4] != '-' || s[7] != '-' || !digits(s.substr(0, 4)) ||
      !digits(s.substr(5, 2)) || !digits(s.substr(8, 2)))
    return false;
  const int y = std::stoi(s.substr(0, 4)), m = std::stoi(s.substr(5, 2)),
            d = std::stoi(s.substr(8, 2));
  const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return y >= 1870 && m >= 1 && m <= 12 && d >= 1 &&
         d <= days[m - 1] +
                  (m == 2 && y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
}
int year(const std::string &s) {
  if (s.size() < 4 ||
      s.substr(0, 4).find_first_not_of("0123456789") != std::string::npos)
    return 0;
  return std::stoi(s.substr(0, 4));
}
std::pair<int, int> years(const Filters &f) {
  return f.era == 7  ? std::pair{1870, 1969}
         : f.era > 0 ? std::pair{2030 - 10 * f.era, 2039 - 10 * f.era}
                     : std::pair{1870, 9999};
}
std::string lang(const std::string &s) {
  for (auto a : {"en", "de", "es", "fr", "ar", "zh-CN", "ja", "ko"})
    if (s == a)
      return s;
  return "en";
}
Item item(const json &j, bool tmdb) {
  Item i;
  i.type = "movie";
  i.id = tmdb ? "tmdb:" + jstr(j, "id") : text(j, "id", 128);
  i.name = text(j, tmdb ? "title" : "name");
  i.description = text(j, tmdb ? "overview" : "description", 4000);
  i.release_info = text(j, tmdb ? "release_date" : "releaseInfo", 24);
  i.poster = text(j, "poster", 1024);
  i.background = text(j, "background", 1024);
  if (tmdb) {
    auto path = text(j, "poster_path", 256);
    if (path.starts_with("/") && path.find("..") == std::string::npos &&
        path.find_first_of("?#\\") == std::string::npos)
      i.poster = "https://image.tmdb.org/t/p/w342" + path;
  }
  const auto &gs = jobj(j, "genres");
  if (gs.is_array())
    for (size_t n = 0; n < std::min<size_t>(gs.size(), 30); ++n) {
      auto name =
          gs[n].is_string() ? gs[n].get<std::string>() : jstr(gs[n], "name");
      if (!name.empty() && name.size() < 80)
        i.genres.push_back(name);
    }
  const auto score = tmdb ? 0.0 : jnum(j, "imdbRating");
  if (score > 0 && score <= 10)
    i.imdb_rating = std::to_string(score).substr(0, 3);
  return i;
}
struct Fetch {
  const Metadata &metadata;
  const std::atomic<bool> *cancel;
  const feature_http::Request &request;
  std::chrono::steady_clock::time_point end =
      std::chrono::steady_clock::now() + std::chrono::seconds(25);
  unsigned calls = 0;
  bool failed = false;
  bool stopped() const {
    return (cancel && cancel->load()) ||
           std::chrono::steady_clock::now() >= end || calls >= 12;
  }
  long timeout() const {
    return std::max(
        0L, std::min(7000L,
                     long(std::chrono::duration_cast<std::chrono::milliseconds>(
                              end - std::chrono::steady_clock::now())
                              .count())));
  }
  json get(const std::string &path) {
    if (stopped() || timeout() < 1000)
      return {};
    ++calls;
    auto j = metadata ? metadata(path, cancel, timeout()) : json();
    if (!j.is_object())
      failed = true;
    return j;
  }
  json catalog(const std::string &url) {
    if (stopped() || timeout() < 1000 || !feature_http::safe_url(url, false))
      return {};
    ++calls;
    feature_http::Query q;
    q.url = url;
    q.limit = body_limit;
    q.https_only = false;
    q.timeout_ms = timeout();
    const auto r =
        request ? request(q, cancel) : feature_http::perform(q, cancel);
    if (!r.ok() || r.body.size() > body_limit) {
      failed = true;
      return {};
    }
    auto j = json::parse(r.body, nullptr, false);
    if (!j.is_object())
      failed = true;
    return j;
  }
};
bool seen(const std::set<std::string> &aliases,
          const std::set<std::string> &values) {
  return std::any_of(aliases.begin(), aliases.end(),
                     [&](const auto &a) { return values.count(a); });
}
bool certify(const json &j, int maximum, std::string &published) {
  for (const auto &r : age_ratings::parse(j, true))
    if (r.country == "US")
      published = r.label;
  if (!maximum)
    return true;
  for (int n = 1; n < 6; ++n)
    if (published == ratings[n])
      return n <= maximum;
  return false;
}
} // namespace
Filters load(const json &j) {
  Filters f;
  const auto bounded = [&](const char *k, int cap) {
    const auto &v = jobj(j, k);
    return v.is_number_integer() && v.get<double>() >= 0 &&
                   v.get<double>() < cap
               ? v.get<int>()
               : 0;
  };
  f.genre = bounded("genre", int(std::size(genres)));
  f.era = bounded("era", int(std::size(eras)));
  f.rating = bounded("rating", int(std::size(ratings)));
  f.unwatched = jbool(j, "unwatched", true);
  return f;
}
json save(const Filters &f) {
  return {{"genre", f.genre},
          {"era", f.era},
          {"rating", f.rating},
          {"unwatched", f.unwatched}};
}
std::vector<size_t> sample_indices(size_t count, uint64_t seed) {
  std::vector<size_t> indices(std::min<size_t>(count, 10000));
  std::iota(indices.begin(), indices.end(), 0);
  std::mt19937_64 random(seed);
  std::shuffle(indices.begin(), indices.end(), random);
  indices.resize(std::min(indices.size(), pool_limit));
  return indices;
}
bool matches(const Item &i, const Filters &filters, const std::string &today) {
  auto f = load(save(filters));
  if (i.type != "movie" || !identity(i.id) || i.name.empty() ||
      i.name.size() > 240)
    return false;
  const auto y = year(i.release_info), current = year(today);
  if (y && current && y > current)
    return false;
  if (i.release_info.size() == 10 && !date(i.release_info))
    return false;
  if (i.release_info.size() == 10 && i.release_info[4] == '-' &&
      i.release_info[7] == '-' && i.release_info > today)
    return false;
  if (f.era) {
    auto [lo, hi] = years(f);
    if (!y || y < lo || y > hi)
      return false;
  }
  if (f.genre) {
    const auto name = lower(genres[f.genre].name);
    if (std::none_of(i.genres.begin(), i.genres.end(),
                     [&](const auto &g) { return lower(g) == name; }))
      return false;
  }
  return true;
}
Result choose(const Request &r, const Metadata &metadata,
              const std::atomic<bool> *cancel,
              const feature_http::Request &request) {
  Result out;
  if (!date(r.today)) {
    out.error =
        "Could not determine today. Check the console clock and try again.";
    return out;
  }
  const auto f = load(save(r.filters));
  Fetch fetch{metadata, cancel, request};
  std::mt19937_64 random(r.seed);
  unsigned detail_checks = 0;
  std::set<std::string> visited;
  const auto select = [&](std::vector<Item> pool, bool discover,
                          bool broadened) -> bool {
    std::shuffle(pool.begin(), pool.end(), random);
    for (auto i : pool) {
      if (fetch.stopped() || detail_checks >= 6)
        return false;
      if (!identity(i.id) || i.type != "movie" || i.name.empty() ||
          !visited.insert(i.id).second)
        continue;
      auto precheck = f;
      precheck.genre = 0;
      precheck.rating = 0;
      if (!i.release_info.empty() && !matches(i, precheck, r.today))
        continue;
      std::set<std::string> aliases{i.id};
      if (seen(aliases, r.recent) || (f.unwatched && seen(aliases, r.watched)))
        continue;
      ++detail_checks;
      std::string tmdb;
      if (i.id.starts_with("tmdb:") && digits(i.id.substr(5)))
        tmdb = i.id.substr(5);
      else if (imdb(i.id)) {
        auto found = fetch.get("find/" + i.id + "?external_source=imdb_id");
        const auto &rows = jobj(found, "movie_results");
        if (rows.is_array() && rows.size() == 1 && digits(jstr(rows[0], "id")))
          tmdb = jstr(rows[0], "id");
      }
      json detail;
      if (!tmdb.empty())
        detail = fetch.get(
            "movie/" + tmdb +
            "?append_to_response=release_dates,external_ids&language=" +
            lang(r.language));
      const bool verified = !tmdb.empty() && jstr(detail, "id") == tmdb;
      if (discover && !verified)
        continue;
      if (verified) {
        if (jbool(detail, "adult"))
          continue;
        auto enriched = item(detail, true);
        const auto original = i.id;
        if (!enriched.name.empty()) {
          i = enriched;
          i.id = original;
        }
        aliases.insert("tmdb:" + tmdb);
        const auto external = jstr(jobj(detail, "external_ids"), "imdb_id",
                                   jstr(detail, "imdb_id"));
        if (!discover && imdb(original) && imdb(external) &&
            external != original)
          continue;
        if (imdb(external)) {
          aliases.insert(external);
          if (discover)
            i.id = external;
        }
      }
      auto checked = f;
      if (f.genre && verified) {
        const auto &gs = jobj(detail, "genres");
        bool match = false;
        if (gs.is_array())
          for (size_t n = 0; n < std::min<size_t>(gs.size(), 30); ++n)
            match |= jnum(gs[n], "id") == genres[f.genre].id;
        if (!match)
          continue;
        checked.genre = 0;
      }
      if ((f.rating && !verified) || !certify(detail, f.rating, out.rating) ||
          !matches(i, checked, r.today) || seen(aliases, r.recent) ||
          (f.unwatched && seen(aliases, r.watched)))
        continue;
      if ((fetch.cancel && fetch.cancel->load()) ||
          std::chrono::steady_clock::now() >= fetch.end)
        return false;
      out.item = std::move(i);
      out.aliases = std::move(aliases);
      out.selected = true;
      out.broadened = broadened;
      return true;
    }
    return false;
  };
  if (r.discover) {
    const auto [lo, hi] = years(f);
    for (int tier = 0; tier < 3 && !fetch.stopped() && detail_checks < 6;
         ++tier) {
      const auto upper =
          f.era ? std::min(r.today, std::to_string(hi) + "-12-31") : r.today;
      auto path = "discover/"
                  "movie?include_adult=false&include_video=false&sort_by="
                  "popularity.desc&language=" +
                  lang(r.language) + "&primary_release_date.lte=" + upper;
      if (f.genre)
        path += "&with_genres=" + std::to_string(genres[f.genre].id);
      if (f.era)
        path += "&primary_release_date.gte=" + std::to_string(lo) + "-01-01";
      if (f.rating)
        path += "&certification_country=US&certification.lte=" +
                std::string(ratings[f.rating]);
      path += "&vote_average.gte=" +
              std::to_string(tier == 0   ? 6
                             : tier == 1 ? 5
                                         : 0) +
              "&vote_count.gte=" +
              std::to_string(tier == 0   ? 500
                             : tier == 1 ? 100
                                         : 20);
      auto page = fetch.get(path + "&page=1");
      const auto total = jnum(page, "total_pages", 1);
      const int pages =
          std::isfinite(total) ? int(std::clamp(total, 1., 100.)) : 1;
      if (pages > 1 && !fetch.stopped()) {
        const int p = std::uniform_int_distribution<int>(1, pages)(random);
        if (p != 1) {
          auto other = fetch.get(path + "&page=" + std::to_string(p));
          if (jobj(other, "results").is_array())
            page = std::move(other);
        }
      }
      std::vector<Item> pool;
      const auto &rows = jobj(page, "results");
      if (rows.is_array())
        for (size_t n = 0; n < std::min<size_t>(rows.size(), 60); ++n) {
          if (jbool(rows[n], "adult"))
            continue;
          auto i = item(rows[n], true);
          const auto &gs = jobj(rows[n], "genre_ids");
          if (gs.is_array())
            for (const auto &g : genres)
              if (std::find(gs.begin(), gs.end(), g.id) != gs.end())
                i.genres.push_back(g.name);
          pool.push_back(std::move(i));
        }
      if (select(std::move(pool), true, tier > 0))
        return out;
    }
  } else {
    std::vector<Item> pool;
    for (auto n : sample_indices(r.library.size(), r.seed))
      if (r.library[n].type == "movie")
        pool.push_back(r.library[n]);
    for (size_t u = 0; u < std::min<size_t>(r.catalog_urls.size(), 3) &&
                       !fetch.stopped() && pool.size() < pool_limit;
         ++u) {
      auto j = fetch.catalog(r.catalog_urls[u]);
      const auto &rows = jobj(j, "metas");
      if (rows.is_array())
        for (auto n :
             sample_indices(std::min<size_t>(rows.size(), 500), random()))
          if (pool.size() < pool_limit)
            if (jstr(rows[n], "type", "movie") == "movie" &&
                !jbool(rows[n], "adult"))
              pool.push_back(item(rows[n], false));
    }
    if (select(std::move(pool), false, false))
      return out;
  }
  out.rating.clear();
  out.error =
      cancel && cancel->load() ? "Movie pick cancelled."
      : fetch.failed
          ? "Could not load movie choices. Try again or choose another source."
          : "No matching movie found in this search. Try again, reset filters "
            "or choose another list.";
  return out;
}
} // namespace sx::movie_picker
