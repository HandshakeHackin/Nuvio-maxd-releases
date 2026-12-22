// Platform, UI and network boundaries only; picker methods are production code.
#pragma once
#include "content.hpp"
#include "movie_picker.hpp"
#include "stremio.h"
#include <cassert>
#include <functional>
#include <memory>
#include <optional>
namespace sx {
class Session {
public:
  static constexpr unsigned kPicker = 1048576;
  PickContent picker_content;
  bool profile_ready_ = true, watching = false, resuming_ = false,
       art_dirty_ = false, account = true, fail_save = false;
  bool library_loaded_ = true, library_loading_ = false;
  unsigned profile_generation_ = 1, changed_ = 0;
  Page page_ = Page::pick_for_me;
  std::string profile_dir_;
  std::set<std::string> watched_;
  std::map<std::string, json> library_;
  std::map<std::string, Progress> progress_;
  std::vector<std::shared_ptr<::Addon>> addons_;
  std::optional<Item> detail_seed_;
#include "picker_fields.hpp"
  std::vector<std::function<void()>> jobs;
  std::function<void()> before_complete;
  std::function<void(int)> chosen;
  std::vector<std::string> choices, errors;
  template <class T, class Work, class Done>
  void bg(Work work, Done done, bool) {
    jobs.push_back([this, work, done] {
      auto result = work();
      if (before_complete) {
        auto hook = std::move(before_complete);
        before_complete = {};
        hook();
      }
      done(result);
    });
  }
  void finish() {
    assert(!jobs.empty());
    auto run = std::move(jobs.front());
    jobs.erase(jobs.begin());
    run();
  }
  void open_dropdown(const std::string &,
                     const std::vector<std::string> &values, int,
                     std::function<void(int)> fn) {
    choices = values;
    chosen = std::move(fn);
  }
  bool signed_in() const { return account; }
  void apply_meta(Item &) const {}
  void load_library() { library_loading_ = true; }
  void say(const std::string &message, float, bool) {
    errors.push_back(message);
  }
  void save_profile_settings() {
    if (fail_save)
      return;
    json j;
    load_json(profile_dir_ + "/profile-settings.json", j);
    j["movie_picker"] = movie_picker::save(picker_filters_);
    assert(save_json(profile_dir_ + "/profile-settings.json", j));
  }
  Title make_title(const Item &i, bool) const {
    Title t;
    t.id = i.id;
    t.type = i.type;
    t.name = i.name;
    t.poster = 0;
    t.year = i.release_info;
    t.synopsis = i.description;
    return t;
  }
  void picker_enter();
  void picker_activate(int);
  void picker_clear();
  void picker_cancel();
  bool picker_prepare();
};
} // namespace sx
