// Real download-session methods with account/UI edges held at this boundary.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../gl/model.hpp"
#include "../gl/sports_hub.hpp"
#include "../gl/stream_json.hpp"
#include "../gl/video_downloads.hpp"
#include "../src/connected_services.h"
#include "../src/iptv_library.h"
#include "../src/trailers.h"
#include "../gl/watched_history.hpp"
#include "../ui/content.hpp"
#include "../ui/overlays.hpp"
#include "../src/subtitles.h"
#include <deque>
#include <functional>
#include <optional>
namespace sx {
struct Session {
  bool profile_ready_ = true, watching = false, resuming_ = false,
       d_meta_loaded_ = false;
  unsigned profile_generation_ = 1;
  int services_generation_ = 0, d_gen_ = 1;
  std::string profile_dir_, d_video_id_;
  Item d_item_;
  Meta d_meta_;
  DetailContent detail;
  std::vector<::Stream> d_streams_;
  Prefs prefs_;
  std::map<std::string, Progress> progress_;
  std::set<std::string> watched_;
  std::string progress_file_ = "progress.json", w_video_id_;
  Item w_item_;
  int w_season_ = -1, w_episode_number_ = -1;
  bool w_trailer_ = false, library_loaded_ = false, library_loading_ = false;
  double library_refresh_at_ = 0;
  int login_gen_ = 0, library_generation_ = 0;
  void load_library();
  void load_watched() {}
  void tracking_refresh() {}
  void refresh_board() {}
  void refresh_library() {}
  double w_last_saved_pos_ = -1;
  json tracking_status_;
  std::map<std::string,json> library_;
#include "download_watchsub_fields.hpp"
  std::vector<WatchSub> w_subs_;
  ::Stream w_stream_;
  bool w_menu_dirty_=false;
  int w_gen_=0;
  int auto_subtitle_calls=0;
  void watch_auto_subtitles(){++auto_subtitle_calls;}
  std::vector<std::shared_ptr<::Addon>> addons_;
  void open_title(const Title &,const std::string &) { ++source_pages; }
  int source_pages=0;
  struct LocalRenderer {std::string text;bool external(int,const std::string &s,const std::string &){text=s;return true;}};
  struct LocalPlayer { LocalRenderer renderer;double position() const { return 123; } double duration() const { return 600; } LocalRenderer &subtitle_renderer(){return renderer;} } player_;
  struct Episode { bool record_completion(double,double,bool force) { return force; } } w_episode_;
  void save_progress();
  void watch_save_progress(bool,bool);
  void torrent_progress(bool) {}
  void iptv_progress(bool) {}
  std::string next_episode_id() const { return {}; }
  void sync_watched_mark(const std::string&,const std::string&,bool,const std::string&,int,int) {}
  json active_profile_, profiles_;
  bool profiles_loading_ = false;
  void profiles_menu(bool);
  void profile_choose(int, bool) {}
  void ask_text(std::function<void(const std::string&)>) {}
  bool signed_in() const { return true; }
  int progress_loads = 0;
  void load_progress() { ++progress_loads; }
  void clear_profile_views() { downloads_reset(); progress_.clear(); ++profile_generation_; }
  bool saved_stream(const std::string &, const std::string &, ::Stream *) const;
  void close_detail() { ++d_gen_; }
  Page page_ = Page::board;
  std::optional<Page> goto_;
  unsigned changed_ = 0;
  enum { kDownloads = 524288 };
  bool downloads_visible = false;
  AddonsContent downloads_content;
  void downloads_toggle();
  void downloads_limit();
  void downloads_activate(int);
  void detail_download(int);
  void detail_stream_actions(int);
#include "download_session_fields.hpp"
  struct Services {
    bool can_resolve(const ::Stream &s) const {
      return s.client_resolve.is_object();
    }
  } services_;
  struct Prepared {
    std::string url;
    int last_season = -1, last_episode = -1;
    uint64_t epoch() const { return 1; }
    debrid::Result resolve(const ::Stream &s, int season, int episode, uint64_t,
                           const std::shared_ptr<std::atomic<bool>> &c) {
      debrid::Result r;
      last_season = season;
      last_episode = episode;
      r.ok = !c->load();
      r.stream = s;
      r.stream.url = url;
      return r;
    }
  };
  std::shared_ptr<Prepared> prepared_ = std::make_shared<Prepared>();
  bool dropdown_open = false;
  DropdownState dropdown;
  std::vector<std::string> choices;
  std::function<void(int)> choice;
  std::string notice;
  ::Stream played;
  int plays = 0, saves = 0;
  void say(const std::string &text, double, bool = false) { notice = text; }
  void save_profile_settings() { ++saves; }
  void refresh_settings() {}
  Title make_title(const Item &i, bool) const {
    Title t;
    t.id = i.id;
    t.type = i.type;
    t.name = i.name;
    return t;
  }
  void detail_play(int, bool) {}
  int title_actions = 0;
  void detail_actions() { ++title_actions; }
  void play_stream(const ::Stream &stream, bool) {
    played = stream;
    ++plays;
    watching = true;
  }
  void open_dropdown(const std::string &title,
                     const std::vector<std::string> &rows, int selected,
                     std::function<void(int)> cb) {
    dropdown = {};
    dropdown.title = title;
    dropdown.selected = selected;
    choices = rows;
    choice = std::move(cb);
    dropdown_open = true;
  }
  void dropdown_cancel() {
    if (dropdown.purpose == DropdownState::Purpose::download_probe)
      downloads_cancel_probe();
    dropdown_open = false;
    choice = nullptr;
  }
  void pick(int n) {
    dropdown_open = false;
    auto cb = std::move(choice);
    if (cb)
      cb(n);
  }
  std::deque<std::function<void()>> jobs;
  template <class T>
  void bg(std::function<T()> work, std::function<void(T &)> done,
          bool = false) {
    const auto profile = profile_generation_;
    jobs.push_back([this, profile, work, done] {
      auto value = work();
      if (profile == profile_generation_)
        done(value);
    });
  }
  void finish() {
    while (!jobs.empty()) {
      auto job = std::move(jobs.front());
      jobs.pop_front();
      job();
    }
  }
};
json download_session_regressions(const json &);
} // namespace sx
