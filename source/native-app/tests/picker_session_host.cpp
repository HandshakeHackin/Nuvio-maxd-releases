// SPDX-License-Identifier: GPL-3.0-or-later
#include "picker_session_boundary.hpp"
#include "providers.h"
#include <filesystem>
#include <iostream>
namespace providers {
int requests = 0;
bool second = false, fail = false;
json movie_metadata(const std::string &path, const std::atomic<bool> *cancel,
                    long timeout) {
  assert(timeout >= 1000 && timeout <= 7000);
  assert(!cancel || !cancel->load());
  ++requests;
  if (fail)
    return {};
  if (path.starts_with("discover/")) {
    auto rows = json::array(
        {{{"id", 1}, {"title", "First"}, {"release_date", "2020-01-01"}}});
    if (second)
      rows.push_back(
          {{"id", 2}, {"title", "Second"}, {"release_date", "2020-01-01"}});
    return {{"total_pages", 1}, {"results", rows}};
  }
  if (path.starts_with("find/tt"))
    return {
        {"movie_results", json::array({{{"id", std::stoi(path.substr(7))}}})}};
  const int id = std::stoi(path.substr(6));
  auto j = json::parse(
      R"({"title":"Fixture movie","release_date":"2020-01-01","genres":[{"id":878,"name":"Science Fiction"}],"release_dates":{"results":[{"iso_3166_1":"US","release_dates":[{"type":3,"certification":"PG-13"}]}]}})");
  j["id"] = id;
  j["external_ids"] = {{"imdb_id", "tt" + std::to_string(id)}};
  return j;
}
} // namespace providers
using sx::Session;
int main(int argc, char **argv) {
  assert(argc == 2);
  std::filesystem::create_directories(argv[1]);
  int count = 0;
  auto make = [&] {
    Session s;
    s.profile_dir_ = argv[1];
    s.save_profile_settings();
    s.picker_enter();
    providers::requests = 0;
    providers::second = providers::fail = false;
    return s;
  };
  {
    auto s = make();
    assert(s.picker_content.filters.size() == 5 &&
           s.picker_sources_.size() == 2);
    s.picker_activate(5);
    assert(s.picker_content.busy && s.jobs.size() == 1);
    s.finish();
    assert(s.picker_content.has_pick && !s.picker_content.busy &&
           s.picker_content.movie.id == "tt1");
    assert(s.picker_prepare() && s.detail_seed_->id == "tt1");
    ++count;
  }
  {
    auto s = make();
    s.picker_activate(5);
    s.picker_activate(5);
    assert(!s.picker_content.busy);
    s.picker_activate(5);
    s.finish();
    assert(s.picker_content.busy && !s.picker_content.has_pick);
    s.finish();
    assert(s.picker_content.has_pick);
    ++count;
  }
  {
    auto s = make();
    s.picker_activate(5);
    s.before_complete = [&] {
      ++s.profile_generation_;
      s.picker_clear();
    };
    s.finish();
    assert(!s.picker_content.has_pick && !s.picker_content.busy &&
           s.picker_recent_.empty());
    ++count;
  }
  {
    auto s = make();
    s.picker_activate(5);
    s.page_ = sx::Page::board;
    s.picker_cancel();
    s.finish();
    assert(!s.picker_content.has_pick && !s.picker_content.busy &&
           providers::requests == 0);
    ++count;
  }
  {
    auto s = make();
    s.picker_activate(5);
    s.before_complete = [&] { s.watched_.insert("tt1"); };
    s.finish();
    assert(!s.picker_content.has_pick && !s.picker_content.busy &&
           s.picker_content.status.find("History changed") !=
               std::string::npos);
    ++count;
  }
  {
    auto s = make();
    s.picker_activate(5);
    s.finish();
    providers::second = true;
    s.picker_activate(5);
    s.finish();
    assert(s.picker_content.movie.id == "tt2" &&
           s.picker_recent_.count("tt1") && s.picker_recent_.count("tmdb:2"));
    ++count;
  }
  {
    auto s = make();
    s.picker_activate(5);
    s.finish();
    s.watched_.insert("tt1");
    assert(!s.picker_prepare() && !s.picker_content.has_pick &&
           !s.detail_seed_);
    ++count;
  }
  {
    auto s = make();
    s.picker_activate(5);
    s.picker_activate(1);
    assert(s.choices.size() == std::size(sx::movie_picker::genres));
    s.chosen(15);
    assert(s.picker_filters_.genre == 15 && !s.picker_content.busy);
    s.finish();
    assert(!s.picker_content.has_pick);
    json j;
    assert(load_json(s.profile_dir_ + "/profile-settings.json", j));
    assert(j["movie_picker"]["genre"] == 15);
    ++count;
  }
  {
    auto s = make();
    s.picker_activate(1);
    auto choose = s.chosen;
    ++s.profile_generation_;
    s.picker_clear();
    choose(15);
    assert(s.picker_filters_.genre == 0);
    ++count;
  }
  {
    auto s = make();
    s.fail_save = true;
    s.picker_activate(4);
    assert(s.picker_filters_.unwatched && !s.errors.empty());
    ++count;
  }
  {
    auto s = make();
    s.picker_activate(1);
    s.chosen(15);
    s.picker_source_ = 1;
    s.picker_recent_.insert("tt1");
    s.fail_save = true;
    s.picker_activate(7);
    assert(s.picker_filters_.genre == 15 && s.picker_source_ == 1 &&
           s.picker_recent_.count("tt1"));
    ++count;
  }
  {
    auto s = make();
    auto a = std::make_shared<Addon>();
    a->name = "A";
    a->transport_url = "https://a.invalid/token";
    a->base = a->transport_url;
    Catalog c;
    c.id = "top";
    c.name = "Top";
    c.type = "movie";
    a->catalogs = {c};
    auto b = std::make_shared<Addon>(*a);
    b->name = "B";
    b->transport_url = "https://b.invalid/token";
    b->base = b->transport_url;
    s.addons_ = {a, b};
    s.picker_enter();
    s.picker_source_ = 3;
    auto old = s.picker_sources_[3].urls.back();
    std::swap(s.addons_[0], s.addons_[1]);
    s.picker_enter();
    assert(s.picker_sources_[size_t(s.picker_source_)].urls.back() == old);
    s.addons_ = {a};
    s.picker_enter();
    assert(s.picker_source_ == 0);
    ++count;
  }
  {
    auto s = make();
    s.profile_ready_ = false;
    s.picker_activate(5);
    assert(s.jobs.empty());
    s.picker_enter();
    assert(s.picker_content.filters.size() == 5 &&
           !s.picker_content.status.empty());
    ++count;
  }
  {
    auto s = make();
    s.picker_source_ = 1;
    s.library_["tt1"] = {{"type", "movie"}, {"name", "One"}};
    s.library_["tt2"] = {{"type", "series"}, {"name", "Series"}};
    s.library_["tt3"] = {
        {"type", "movie"}, {"name", "Removed"}, {"removed", true}};
    s.library_["tt4"] = {
        {"type", "movie"}, {"name", "Temporary"}, {"temp", true}};
    s.picker_activate(5);
    s.finish();
    assert(s.picker_content.has_pick && s.picker_content.movie.id == "tt1");
    ++count;
  }
  {
    auto s = make();
    s.picker_source_ = 1;
    s.library_loaded_ = false;
    s.picker_activate(5);
    assert(s.jobs.empty() && s.library_loading_ &&
           s.picker_content.status.find("loading") != std::string::npos);
    ++count;
  }
  {
    auto s = make();
    s.picker_activate(5);
    s.picker_clear();
    s.finish();
    assert(s.picker_sources_.empty() && !s.picker_content.has_pick &&
           s.picker_recent_.empty());
    ++count;
  }
  {
    auto s = make();
    providers::fail = true;
    s.picker_activate(5);
    s.finish();
    assert(!s.picker_content.has_pick && !s.picker_content.busy &&
           !s.picker_content.status.empty());
    ++count;
  }
  {
    auto s = make();
    s.picker_activate(1);
    s.chosen(15);
    s.picker_recent_.insert("tt1");
    s.picker_activate(7);
    assert(s.picker_filters_.genre == 0 && s.picker_recent_.empty() &&
           s.picker_source_ == 0);
    json j;
    assert(load_json(s.profile_dir_ + "/profile-settings.json", j));
    assert(j["movie_picker"]["genre"] == 0);
    ++count;
  }
  {
    auto s = make();
    s.picker_activate(5);
    s.finish();
    s.watched_.insert("tt1");
    s.picker_enter();
    assert(!s.picker_content.has_pick);
    ++count;
  }
  std::cout
      << "Pick for Me production Session: " << count
      << " flows passed (cancel/restart races, profile/page guards, current "
         "history, rerolls, normal detail seed, filter persistence/rollback, "
         "reset, source changes and library readiness)\n";
}
