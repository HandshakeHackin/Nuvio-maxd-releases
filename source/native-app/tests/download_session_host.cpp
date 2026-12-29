// SPDX-License-Identifier: GPL-3.0-or-later
#include "download_session_boundary.hpp"
#include <cassert>
namespace {
std::string cached_download_owner = "download-owner", cached_download_path;
json cached_download_context;
int account_library_writes = 0;
json remote_download_library = json::array();
}
namespace iptv { bool library_type(const std::string& type) { return type == "iptv-movie" || type == "iptv-series"; } }
std::string nuvio_account_user_id() { return cached_download_owner; }
std::string nuvio_profile_path() { return cached_download_path; }
ApiResult api_profiles_get(const std::string&) { ApiResult r; r.error = "Profiles offline"; return r; }
ApiResult api_offline_download_profile(const std::string&) {
  ApiResult r; r.ok = true; r.result = cached_download_context; return r;
}
ApiResult api_profile_create(const std::string&, const std::string&) { return {}; }
ApiResult api_library_get(const std::string&) { ApiResult r; r.ok=true; r.result=remote_download_library; return r; }
ApiResult api_library_put(const std::string&, const json&) { ++account_library_writes; ApiResult r; r.ok=true; return r; }
namespace sx {
json download_session_regressions(const json &args) {
  Session s;
  s.profile_dir_ = jstr(args, "profile");
  s.downloads_load(
      {{"video_downloads", {{"enabled", true}, {"quota_gb", 20}}}});
  assert(s.downloads_visible && s.downloads_store_);
  s.download_diagnostic_.step=downloads::Step::app_query;
  s.download_diagnostic_.result=int32_t(0x80d90004u);
  s.downloads_activate(0);s.pick(2);
  assert(s.dropdown.title=="Diagnostic summary" && s.dropdown.message.find("DLS1/app-query/80D90004")!=s.dropdown.message.npos);
  assert(s.dropdown.message.find(s.profile_dir_)==s.dropdown.message.npos);
  s.dropdown_cancel();
  s.downloads_reset();assert(s.download_diagnostic_.step==downloads::Step::none);
  s.downloads_load({{"video_downloads",{{"enabled",true}}}});
  s.d_item_.id = "tt-series";
  s.d_item_.name = "Offline series";
  s.d_item_.type = "series";
  s.d_video_id_ = "tt-series:2:3";
  ::Video v;
  v.id = s.d_video_id_;
  v.season = 2;
  v.episode = 3;
  v.order_season = 5;
  v.order_episode = 6;
  v.title = "Episode Three";
  s.d_meta_.videos.push_back(v);
  ::Stream stream;
  stream.url = jstr(args, "url");
  s.d_streams_.push_back(stream);
  s.detail_stream_actions(0);
  s.pick(3);
  assert(s.title_actions == 1 && s.jobs.empty());
  s.detail_download(0);
  assert(s.download_checking_ && s.jobs.size() == 1);
  s.dropdown_cancel();
  s.finish();
  assert(!s.dropdown_open && !s.download_job_ &&
         s.downloads_store_->entries().empty());
  s.detail_download(0);
  s.dropdown_cancel();
  s.detail_download(0);
  s.finish();
  assert(s.dropdown_open && s.dropdown.title == "Save video offline");
  s.pick(1);
  assert(!s.download_job_);
  s.detail_download(0);
  s.finish();
  assert(s.dropdown_open && s.dropdown.title == "Save video offline");
  assert(s.dropdown.message.find("Offline series") != std::string::npos &&
         s.dropdown.message.find(stream.url) == std::string::npos);
  s.pick(1);
  assert(!s.download_job_ && s.downloads_store_->entries().empty());
  s.detail_download(0);
  s.finish();
  s.pick(0);
  assert(s.download_job_ && s.goto_ == Page::downloads);
  s.finish();
  assert(!s.download_job_ && s.download_rows_.size() == 1 &&
         s.download_rows_[0].status == "ready");
  const auto id = s.download_rows_[0].id;
  s.downloads_activate(1);s.pick(3);
  assert(s.dropdown.title=="Diagnostic summary" && s.dropdown.message.find("DLS1/none/")!=s.dropdown.message.npos);
  s.dropdown_cancel();
  s.downloads_activate(1);
  s.pick(0);
  assert(s.watching && s.plays == 1 &&
         s.played.url == std::string(downloads::scheme) + id);
  assert(s.d_item_.id == "tt-series" && s.d_video_id_ == "tt-series:2:3" &&
         s.d_meta_.videos[0].season == 2 && s.d_meta_.videos[0].episode == 3 &&
         s.d_meta_.videos[0].order_season == 5 &&
         s.d_meta_.videos[0].order_episode == 6 &&
         s.d_meta_.videos[0].title == "Episode Three");
  s.watching = false;
  Progress progress;
  progress.type = "series";
  progress.video_id = "tt-series:2:3";
  progress.stream_video_id = progress.video_id;
  progress.stream_json = stream_to_json(s.played).dump();
  s.progress_["tt-series"] = progress;
  Item resume = s.d_item_;
  resume.video_id = "tt-series:2:3";
  assert(s.downloads_resume(resume) && s.watching && s.jobs.empty());
  s.watching = false;
  s.downloads_activate(1);
  s.pick(1);
  s.pick(1);
  assert(s.downloads_store_->entries().size() == 1);
  s.downloads_activate(1);
  s.pick(1);
  s.pick(0);
  assert(s.downloads_store_->entries().empty());
  s.d_streams_[0].url.clear();
  s.d_streams_[0].client_resolve = json::object();
  s.prepared_->url = stream.url;
  s.detail_download(0);
  s.finish();
  s.pick(0);
  s.finish();
  assert(s.download_rows_.size() == 1 && s.download_rows_[0].status == "ready");
  s.downloads_activate(1);
  s.pick(1);
  s.pick(0);
  assert(s.prepared_->last_season == 5 && s.prepared_->last_episode == 6);
  s.d_streams_[0] = stream;
  s.detail_download(0);
  s.downloads_reset();
  ++s.profile_generation_;
  s.profile_dir_ += "/another-profile";
  assert(make_dirs(s.profile_dir_));
  s.downloads_load({{"video_downloads", {{"enabled", true}}}});
  s.finish();
  assert(s.download_rows_.empty() && !s.download_job_ &&
         s.downloads_content.items.size() == 1);
  assert(!s.downloads_resume(resume));
  Session offline;
  offline.profile_dir_ = jstr(args, "profile");
  offline.downloads_load({{"video_downloads", {{"enabled", true}}}});
  offline.d_item_ = { };
  offline.d_item_.id = "offline-movie";
  offline.d_item_.name = "Saved movie";
  offline.d_item_.type = "movie";
  offline.d_streams_.push_back(stream);
  offline.detail_download(0); offline.finish(); offline.pick(0); offline.finish();
  assert(offline.download_rows_.size() == 1 && offline.download_rows_[0].status == "ready");
  assert(save_json(offline.profile_dir_ + "/profile-settings.json", {{"video_downloads", {{"enabled", true}}}}));
  cached_download_path = offline.profile_dir_;
  offline.profile_ready_ = false;
  offline.prefs_.auth_key = "cached-context";
  json context{{"localOnly", true}, {"path", cached_download_path}, {"owner", cached_download_owner},
               {"authKey", "cached-context"}, {"profile", {{"pin_enabled", false}, {"profile_index", 1}}}};
  auto bad = context; bad["owner"] = "different-owner";
  assert(!offline.downloads_offline_open(bad));
  bad = context; bad["path"] = cached_download_path + "/another-profile";
  assert(!offline.downloads_offline_open(bad));
  bad = context; bad["authKey"] = "old-context";
  assert(!offline.downloads_offline_open(bad));
  bad = context; bad["profile"]["pin_enabled"] = true;
  assert(!offline.downloads_offline_open(bad));
  bad = context; bad["profile"].erase("pin_enabled");
  assert(!offline.downloads_offline_open(bad));
  cached_download_context = context;
  offline.profiles_menu(true); offline.finish();
  assert(offline.dropdown_open && offline.choices.front() == "Play saved downloads");
  offline.pick(0);
  assert(!offline.profile_ready_ && offline.offline_downloads_mode_ && offline.progress_loads == 1);
  assert(offline.goto_ == Page::downloads && offline.jobs.empty());
  offline.downloads_activate(1); offline.pick(0);
  assert(offline.watching && starts_with(offline.played.url, downloads::scheme) && offline.jobs.empty());
  offline.w_item_ = offline.d_item_;
  offline.w_video_id_ = offline.d_video_id_;
  offline.watch_save_progress(true,false);
  json persisted;
  assert(load_json(cached_download_path + "/progress.json",persisted));
  assert(jnum(jobj(jobj(persisted,"items"),"offline-movie"),"time") == 123);
  assert(offline.jobs.empty() && account_library_writes == 0);
  offline.watching = false;
  offline.detail_download(0);
  assert(offline.jobs.empty());
  offline.downloads_reset();
  assert(!offline.offline_downloads_mode_ && !offline.downloads_store_);
  assert(save_json(cached_download_path + "/profile-settings.json", {{"video_downloads", {{"enabled", false}}}}));
  Session disabled;
  disabled.profile_ready_ = false;
  disabled.prefs_.auth_key = "cached-context";
  disabled.profiles_menu(true); disabled.finish();
  assert(!disabled.dropdown_open && !disabled.offline_downloads_mode_);
  offline.profile_ready_ = true;
  offline.watch_save_progress(true,false);
  assert(offline.jobs.size() == 1);
  offline.finish();
  assert(account_library_writes == 1);
  // Run the real library-refresh callback: older/absent cloud state must not
  // erase resume for a valid saved file. Newer cloud state still wins.
  Session reconnect;
  reconnect.profile_dir_ = cached_download_path;
  reconnect.prefs_.auth_key = "cached-context";
  reconnect.downloads_load({{"video_downloads", {{"enabled", true}}}});
  const auto owned = reconnect.downloads_store_->entries().front();
  Progress local;
  local.type=owned.type; local.name=owned.title; local.video_id=owned.video_id;
  local.stream_video_id=owned.video_id; local.time=123; local.duration=600; local.updated=2000;
  ::Stream local_stream; local_stream.url=std::string(downloads::scheme)+owned.id;
  local.stream_json=stream_to_json(local_stream).dump();
  reconnect.progress_[owned.content_id]=local;
  const auto remote = [&](int64_t updated, double seconds) {
    remote_download_library=json::array({{{"_id",owned.content_id},{"type",owned.type},{"name",owned.title},
      {"state",{{"nuvioSyncManaged",true},{"video_id",owned.video_id},{"timeOffset",seconds*1000},
        {"duration",600000},{"lastWatchedMs",updated}}}}});
    reconnect.load_library(); reconnect.finish();
  };
  remote(1000,45);
  assert(reconnect.progress_[owned.content_id].time==123);
  remote_download_library=json::array();
  reconnect.load_library(); reconnect.finish();
  assert(reconnect.progress_[owned.content_id].time==123);
  remote(3000,90);
  assert(reconnect.progress_[owned.content_id].time==90);
  reconnect.progress_[owned.content_id]=local;
  reconnect.progress_[owned.content_id].stream_json=stream_to_json(stream).dump();
  remote(1000,45);
  assert(reconnect.progress_[owned.content_id].time==45);
  reconnect.progress_[owned.content_id]=local;
  reconnect.progress_[owned.content_id].stream_video_id="another-episode";
  remote(1000,45);
  assert(reconnect.progress_[owned.content_id].time==45);
  reconnect.progress_[owned.content_id]=local;
  reconnect.downloads_store_.reset();
  remote(1000,45);
  assert(reconnect.progress_[owned.content_id].time==45);
  assert(account_library_writes==1);
  Session queued;
  queued.profile_dir_=cached_download_path+"/queue-profile";assert(make_dirs(queued.profile_dir_));
  queued.downloads_load({{"video_downloads",{{"enabled",true}}}});
  const downloads::Request qr{stream.url,{}};
  const auto qp=downloads::probe(qr);assert(qp.ok());
  const auto ticket=[&](char key){downloads::Entry e;e.id=std::string(32,key);e.content_id=std::string("queue-")+key;e.video_id=e.content_id;e.type="movie";e.title="Queued movie";return e;};
  queued.downloads_start(qr,ticket('a'),qp);
  queued.downloads_start(qr,ticket('b'),qp);
  assert(queued.jobs.size()==1 && queued.download_sources_.size()==2 && queued.download_queue_.size()==1);
  assert(queued.downloads_store_->entries().size()==2);
  queued.finish();
  assert(queued.download_sources_.empty() && queued.download_queue_.empty() && !queued.download_job_);
  for(const auto &e:queued.downloads_store_->entries())assert(e.status=="ready");
  queued.downloads_activate(0);queued.pick(0);
  queued.downloads_start(qr,ticket('c'),qp);
  assert(queued.download_queue_paused_ && queued.jobs.empty() && queued.download_queue_.size()==1);
  queued.downloads_activate(0);queued.pick(0);queued.finish();
  assert(queued.downloads_store_->entries().size()==3 && !queued.download_queue_paused_);
  queued.downloads_start(qr,ticket('d'),qp);queued.downloads_build();
  queued.downloads_activate(4);queued.pick(0);queued.finish();
  assert(queued.download_queue_paused_ && !queued.download_job_ && queued.download_sources_.size()==1);
  queued.downloads_activate(0);queued.pick(0);queued.finish();
  assert(queued.download_sources_.empty() && queued.downloads_store_->entries().back().status=="ready");
  queued.downloads_start(qr,ticket('e'),qp);queued.downloads_start(qr,ticket('f'),qp);queued.downloads_build();
  queued.downloads_activate(6);queued.pick(0);queued.pick(0);queued.finish();
  assert(queued.downloads_store_->entries().size()==5 && queued.download_queue_.empty());
  queued.downloads_start(qr,ticket('0'),qp);queued.downloads_build();
  queued.downloads_activate(6);queued.pick(1);queued.finish();
  assert(queued.downloads_store_->entries().size()==5 && queued.download_sources_.empty());
  queued.download_queue_paused_=true;
  for(char c='0';c<='9';++c)queued.downloads_start(qr,ticket(c),qp);
  for(char c='0';c<='9';++c){auto entry=ticket(c);entry.content_id+="-more";entry.video_id=entry.content_id;entry.id=std::string(30,'1')+"a"+c;queued.downloads_start(qr,entry,qp);}
  assert(queued.download_sources_.size()==20);
  auto extra=ticket('f');extra.id=std::string(32,'2');extra.content_id="extra";extra.video_id="extra";
  queued.downloads_start(qr,extra,qp);assert(queued.download_sources_.size()==20);
  queued.downloads_reset();assert(queued.download_sources_.empty()&&queued.download_queue_.empty());

  Session toggled;
  toggled.profile_dir_=cached_download_path+"/toggle-profile";assert(make_dirs(toggled.profile_dir_));
  toggled.downloads_load({{"video_downloads",{{"enabled",true}}}});
  toggled.downloads_start(qr,ticket('a'),qp);toggled.downloads_toggle();toggled.downloads_toggle();
  toggled.downloads_start(qr,ticket('b'),qp);toggled.finish();
  assert(!toggled.download_queue_paused_ && toggled.download_queue_.empty() && toggled.download_sources_.empty());
  assert(toggled.downloads_store_->entries().back().status=="ready");

  Session captions;
  captions.profile_dir_=cached_download_path+"/caption-profile";assert(make_dirs(captions.profile_dir_));
  captions.downloads_load({{"video_downloads",{{"enabled",true}}}});captions.page_=Page::downloads;
  captions.downloads_start(qr,ticket('a'),qp);captions.finish();
  auto addon=std::make_shared<::Addon>();addon->name="Fixture subtitles";
  addon->base=stream.url.substr(0,stream.url.rfind('/'));addon->types={"movie"};
  addon->resources.emplace_back();addon->resources.back().name="subtitles";captions.addons_.push_back(addon);
  const auto saved_video=captions.downloads_store_->entries().front();
  captions.downloads_subtitles(saved_video);captions.finish();
  assert(captions.dropdown_open && captions.dropdown.title=="Save subtitles");
  captions.pick(0);captions.finish();
  const auto subs=captions.downloads_store_->subtitles(saved_video.id);assert(subs.size()==1);
  captions.downloads_subtitles(saved_video);captions.page_=Page::board;captions.finish();
  assert(!captions.dropdown_open);
  captions.page_=Page::downloads;captions.downloads_subtitles(saved_video);captions.watching=true;++captions.w_gen_;captions.finish();
  assert(!captions.dropdown_open);captions.watching=false;

  captions.w_offline_=true;captions.offline_downloads_mode_=true;captions.profile_ready_=false;
  captions.w_stream_.url=std::string(downloads::scheme)+saved_video.id;
  captions.watch_load_saved_subtitles();captions.finish();
  assert(captions.w_subs_.size()==1 && !captions.w_subs_[0].cues.empty() && captions.jobs.empty());
  assert(captions.player_.renderer.text==subs[0].text && captions.auto_subtitle_calls==1);
  captions.downloads_subtitles(saved_video);assert(captions.jobs.empty());
  captions.w_subs_.clear();captions.watch_load_saved_subtitles();++captions.w_gen_;captions.finish();
  assert(captions.w_subs_.empty());
  captions.watch_load_saved_subtitles();captions.downloads_reset();++captions.profile_generation_;captions.finish();
  assert(captions.w_subs_.empty());
  return {{"ok", true}, {"sessionChecks", 8}, {"offlineStartupChecks", 9}, {"offlineProgressChecks", 3}, {"reconnectProgressChecks", 6}, {"queueChecks",9}, {"savedSubtitleSessionChecks",7}};
}
} // namespace sx
