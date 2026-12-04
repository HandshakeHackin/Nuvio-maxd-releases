// SPDX-License-Identifier: GPL-3.0-or-later
#include "movie_picker.hpp"
#include <cassert>
#include <iostream>
#include <map>
using namespace sx::movie_picker;
struct Api {
  int calls = 0;
  std::vector<std::string> paths;
  json rows = json::array({{{"id", 1},
                            {"title", "One"},
                            {"release_date", "2020-01-01"},
                            {"genre_ids", json::array({878})}}});
  std::map<int, json> details;
  Api() {
    for (int id = 1; id < 5; ++id) {
      auto d = json::parse(
          R"({"title":"Movie","release_date":"2020-01-01","genres":[{"id":878,"name":"Science Fiction"}],"release_dates":{"results":[{"iso_3166_1":"US","release_dates":[{"type":3,"certification":"PG-13"}]}]}})");
      d["id"] = id;
      d["title"] = "Movie " + std::to_string(id);
      d["external_ids"] = {{"imdb_id", "tt" + std::to_string(id)}};
      details[id] = d;
    }
  }
  json get(const std::string &path, const std::atomic<bool> *cancel,
           long timeout) {
    assert(timeout >= 1000 && timeout <= 7000);
    assert(!cancel || !cancel->load());
    ++calls;
    paths.push_back(path);
    if (path.starts_with("discover/"))
      return {{"results", rows}, {"total_pages", 1}};
    if (path.starts_with("find/tt")) {
      auto start = std::string("find/tt").size();
      int id = std::stoi(path.substr(start));
      return {{"movie_results", json::array({{{"id", id}}})}};
    }
    if (path.starts_with("movie/")) {
      int id = std::stoi(path.substr(6));
      return details.count(id) ? details[id] : json();
    }
    return {};
  }
  Metadata callback() {
    return [this](auto &path, auto cancel, long timeout) {
      return get(path, cancel, timeout);
    };
  }
};
Request base() {
  Request r;
  r.today = "2026-12-03";
  r.seed = 44;
  return r;
}
sx::Item movie(const std::string &id = "tt1") {
  sx::Item i;
  i.id = id;
  i.type = "movie";
  i.name = "Known title";
  i.release_info = "2020";
  return i;
}
int main() {
  int tests = 0;
  {
    Api api;
    auto r = base();
    auto x = choose(r, api.callback(), nullptr);
    assert(x.selected && x.item.id == "tt1" && x.aliases.count("tmdb:1") &&
           x.rating == "PG-13");
    assert(api.calls <= 12);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    r.watched.insert("tt1");
    auto x = choose(r, api.callback(), nullptr);
    assert(!x.selected);
    r.filters.unwatched = false;
    assert(choose(r, api.callback(), nullptr).selected);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    r.recent.insert("tmdb:1");
    assert(!choose(r, api.callback(), nullptr).selected);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    r.filters.rating = 2;
    assert(!choose(r, api.callback(), nullptr).selected);
    r.filters.rating = 3;
    assert(choose(r, api.callback(), nullptr).selected);
    ++tests;
  }
  {
    Api api;
    api.details[1].erase("release_dates");
    auto r = base();
    r.filters.rating = 5;
    assert(!choose(r, api.callback(), nullptr).selected);
    ++tests;
  }
  {
    Api api;
    api.details[1]["release_dates"]["results"][0]["iso_3166_1"] = "GB";
    auto r = base();
    r.filters.rating = 5;
    assert(!choose(r, api.callback(), nullptr).selected);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    r.language = "ja";
    r.filters.genre = 15;
    api.details[1]["genres"][0]["name"] = "サイエンスフィクション";
    auto x = choose(r, api.callback(), nullptr);
    assert(x.selected);
    r.filters.genre = 7;
    assert(!choose(r, api.callback(), nullptr).selected);
    ++tests;
  }
  {
    Api api;
    api.details[1]["release_date"] = "2027-01-01";
    auto r = base();
    assert(!choose(r, api.callback(), nullptr).selected);
    api.details[1]["release_date"] = "2026-12-30";
    assert(!choose(r, api.callback(), nullptr).selected);
    ++tests;
  }
  {
    auto r = base();
    auto m = movie();
    r.filters.era = 1;
    assert(matches(m, r.filters, r.today));
    r.filters.era = 2;
    assert(!matches(m, r.filters, r.today));
    m.release_info = "2019";
    assert(matches(m, r.filters, r.today));
    m.release_info = "";
    assert(!matches(m, r.filters, r.today));
    ++tests;
  }
  {
    Api api;
    auto r = base();
    r.today = "2026-02-31&foo=bar";
    assert(!choose(r, api.callback(), nullptr).selected && api.calls == 0);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    r.discover = false;
    r.library = {movie()};
    auto x = choose(r, api.callback(), nullptr);
    assert(x.selected && x.item.id == "tt1");
    ++tests;
  }
  {
    auto r = base();
    r.discover = false;
    r.library = {movie("custom:1")};
    assert(choose(r, {}, nullptr).selected);
    r.filters.rating = 2;
    assert(!choose(r, {}, nullptr).selected);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    r.discover = false;
    auto m = movie();
    m.type = "series";
    r.library = {m};
    assert(!choose(r, api.callback(), nullptr).selected);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    r.discover = false;
    r.catalog_urls = {"https://catalog.invalid/private/token"};
    int calls = 0;
    feature_http::Request request = [&](const auto &q, const auto *) {
      ++calls;
      assert(q.limit == 1u << 20 && q.timeout_ms <= 7000 && !q.https_only);
      feature_http::Response out;
      out.status = 200;
      out.body =
          R"({"metas":[{"id":"tt1","type":"movie","name":"Film","releaseInfo":"2020"},{"id":"tt2","type":"series","name":"Show"}]})";
      return out;
    };
    assert(choose(r, api.callback(), nullptr, request).selected && calls == 1);
    ++tests;
  }
  {
    auto r = base();
    r.discover = false;
    r.catalog_urls = {"https://catalog.invalid/secret-token"};
    auto request = [](const auto &, const auto *) {
      feature_http::Response out;
      out.status = 200;
      out.body = std::string((1u << 20) + 1, 'x');
      return out;
    };
    auto x = choose(r, {}, nullptr, request);
    assert(!x.selected && x.error.find("secret") == std::string::npos);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    std::atomic<bool> cancel{true};
    assert(!choose(r, api.callback(), &cancel).selected && api.calls == 0);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    std::atomic<bool> cancel{false};
    auto callback = [&](auto &path, auto c, long t) {
      auto result = api.get(path, c, t);
      cancel = true;
      return result;
    };
    assert(!choose(r, callback, &cancel).selected);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    api.rows.push_back(
        {{"id", 2}, {"title", "Two"}, {"release_date", "2020-01-01"}});
    auto first = choose(r, api.callback(), nullptr);
    auto same = choose(r, api.callback(), nullptr);
    assert(first.item.id == same.item.id);
    r.recent = first.aliases;
    auto next = choose(r, api.callback(), nullptr);
    assert(next.selected && next.item.id != first.item.id);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    r.language = "en&api_key=leak";
    assert(choose(r, api.callback(), nullptr).selected);
    for (const auto &p : api.paths)
      assert(p.find("leak") == std::string::npos);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    api.details[1]["title"] =
        "映画映画映画映画映画映画映画映画映画映画映画映画映画映画映画映画映画映"
        "画映画映画映画映画映画映画映画映画映画映画映画映画映画映画映画映画映画"
        "映画映画映画映画映画映画映画映画映画映画映画映画映画映画映画映画映画映"
        "画映画映画映画映画映画映画映画映画映画映画映画映画映画映画映画映画映画"
        "映画映画映画映画映画映画映画映画映画映画映画映画";
    auto x = choose(r, api.callback(), nullptr);
    assert(x.selected && x.item.name.size() <= 240 &&
           json::parse(json(x.item.name).dump()).is_string());
    ++tests;
  }
  {
    auto f = load(
        {{"genre", 99999}, {"era", -1}, {"rating", "R"}, {"unwatched", false}});
    assert(f.genre == 0 && f.era == 0 && f.rating == 0 && !f.unwatched);
    assert(save(load(save(f))) == save(f));
    ++tests;
  }
  {
    Api api;
    auto r = base();
    api.rows[0]["adult"] = true;
    assert(!choose(r, api.callback(), nullptr).selected);
    assert(api.calls <= 12);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    api.details[1]["id"] = 99;
    assert(!choose(r, api.callback(), nullptr).selected && api.calls <= 12);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    api.rows = json::array();
    auto callback = [&](auto &p, auto c, long t) {
      auto j = api.get(p, c, t);
      if (p.starts_with("discover/") &&
          p.find("vote_count.gte=100") != std::string::npos)
        j["results"] = json::array(
            {{{"id", 1}, {"title", "One"}, {"release_date", "2020-01-01"}}});
      return j;
    };
    auto x = choose(r, callback, nullptr);
    assert(x.selected && x.broadened && api.calls <= 12);
    ++tests;
  }
  {
    Api api;
    auto r = base();
    r.discover = false;
    r.library = {movie()};
    api.details[1]["external_ids"]["imdb_id"] = "tt2";
    assert(!choose(r, api.callback(), nullptr).selected);
    ++tests;
  }
  {
    auto a = sample_indices(1000, 42), b = sample_indices(1000, 42);
    assert(a == b && a.size() == 200);
    std::set<size_t> seen(a.begin(), a.end());
    assert(seen.size() == 200 && *seen.rbegin() < 1000 &&
           *seen.rbegin() >= 400);
    assert(sample_indices(0, 42).empty());
    auto cap = sample_indices(100000000, 42);
    assert(cap.size() == 200 &&
           *std::max_element(cap.begin(), cap.end()) < 10000);
    ++tests;
  }
  std::cout << "Movie picker: " << tests
            << " cases passed (aliases/history, strict US ratings, localized "
               "genres, eras/future dates, rerolls, lists, private errors, "
               "UTF-8, cancellation, quality fallback and request limits)\n";
}
