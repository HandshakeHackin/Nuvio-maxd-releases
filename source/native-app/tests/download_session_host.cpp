// SPDX-License-Identifier: GPL-3.0-or-later
#include "download_session_boundary.hpp"
#include <cassert>
namespace sx {
json download_session_regressions(const json &args) {
  Session s;
  s.profile_dir_ = jstr(args, "profile");
  s.downloads_load(
      {{"video_downloads", {{"enabled", true}, {"quota_gb", 20}}}});
  assert(s.downloads_visible && s.downloads_store_);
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
  return {{"ok", true}, {"sessionChecks", 8}};
}
} // namespace sx
