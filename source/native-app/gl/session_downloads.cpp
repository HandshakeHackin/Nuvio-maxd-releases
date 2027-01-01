// SPDX-License-Identifier: GPL-3.0-or-later
#include "../ui/i18n.hpp"
#include "session.hpp"
#include "../update/core.hpp"
#include "nuvio_account.h"
#include "http.h"
#include "subtitles.h"
#include <algorithm>
#include <openssl/rand.h>
namespace sx {
namespace {
std::string download_id() {
  unsigned char bytes[16];
  if (RAND_bytes(bytes, sizeof(bytes)) != 1)
    return {};
  const char *h = "0123456789abcdef";
  std::string id;
  for (auto b : bytes) {
    id += h[b >> 4];
    id += h[b & 15];
  }
  return id;
}
std::string status_label(const std::string &s) {
  return i18n::tr(s == "ready"         ? "Ready offline"
                  : s == "downloading" ? "Downloading"
                  : s == "queued" ? "Queued"
                  : s == "source-needed" ? "Choose source to continue"
                  : s == "cancelled"   ? "Cancelled"
                  : s == "interrupted" ? "Interrupted"
                                       : "Failed");
}
std::string initial(const std::string &name) {
  if (name.empty())
    return "D";
  size_t n = 1;
  while (n < name.size() &&
         (static_cast<unsigned char>(name[n]) & 0xc0) == 0x80)
    ++n;
  return name.substr(0, n);
}
} // namespace
void Session::downloads_reset() {
  offline_downloads_mode_ = false;
  download_diagnostic_={};
  if(download_subtitle_cancel_)*download_subtitle_cancel_=true;
  download_sources_.clear();download_queue_.clear();download_queue_paused_=false;
  if (download_job_)
    download_job_->cancel = true;
  if (download_probe_cancel_)
    *download_probe_cancel_ = true;
  ++download_request_;
  download_checking_ = false;
  download_job_.reset();
  downloads_store_.reset();
  downloads_visible = false;
  download_rows_.clear();
  downloads_content.items.clear();
  downloads_next_tick_ = 0;
  changed_ |= kDownloads;
}
void Session::downloads_cancel_probe() {
  if (download_probe_cancel_)
    *download_probe_cancel_ = true;
  ++download_request_;
  download_checking_ = false;
}
void Session::downloads_load(const json &j) {
  downloads_reset();
  downloads_visible = jbool(jobj(j, "video_downloads"), "enabled");
  const double n = jnum(jobj(j, "video_downloads"), "quota_gb", 20);
  download_quota_ = (n == 5 || n == 10 || n == 20 || n == 50 || n == 100)
                        ? uint64_t(n) * downloads::gib
                        : 20 * downloads::gib;
  downloads_store_ = std::make_shared<downloads::Store>(profile_dir_);
  downloads_build();
}
bool Session::downloads_offline_open(const json &context) {
  const auto path = jstr(context, "path");
  const auto profile = jobj(context, "profile");
  if (profile_ready_ || watching || resuming_ || !signed_in() ||
      !jbool(context, "localOnly") || prefs_.auth_key.empty() ||
      jstr(context, "authKey") != prefs_.auth_key ||
      jstr(context, "owner").empty() ||
      jstr(context, "owner") != nuvio_account_user_id() ||
      path.empty() || path != nuvio_profile_path() ||
      !profile.contains("pin_enabled") || !profile["pin_enabled"].is_boolean() ||
      profile["pin_enabled"] != false)
    return false;
  json settings;
  if (!load_json(path + "/profile-settings.json", settings) ||
      !jbool(jobj(settings, "video_downloads"), "enabled"))
    return false;
  downloads::Store saved(path);
  const auto entries = saved.entries();
  if (std::none_of(entries.begin(), entries.end(), [&](const downloads::Entry &e) {
        return e.status == "ready" && !saved.playback_path(e.id).empty();
      }))
    return false;
  clear_profile_views();
  profile_dir_ = path;
  active_profile_ = profile;
  downloads_load(settings);
  offline_downloads_mode_ = true;
  // Never turn this local-file capability into a verified account profile.
  profile_ready_ = false;
  load_progress();
  goto_ = Page::downloads;
  say(i18n::tr("Offline downloads only. Connect and select a profile to use online features."), 10);
  return true;
}
void Session::downloads_toggle() {
  if (!profile_ready_ || watching || resuming_)
    return;
  downloads_visible = !downloads_visible;
  if (!downloads_visible) {
    if (download_job_)
      download_job_->cancel = true;
    if (download_probe_cancel_)
      *download_probe_cancel_ = true;
    download_sources_.clear();download_queue_.clear();download_queue_paused_=false;
    if(download_subtitle_cancel_)*download_subtitle_cancel_=true;
    if (page_ == Page::downloads)
      goto_ = Page::settings;
  }
  save_profile_settings();
  refresh_settings();
  downloads_build();
}
void Session::downloads_limit() {
  if (!profile_ready_)
    return;
  const auto profile = profile_generation_;
  const std::vector<uint64_t> sizes = {5, 10, 20, 50, 100};
  std::vector<std::string> labels;
  int selected = 2;
  for (size_t n = 0; n < sizes.size(); ++n) {
    labels.push_back(std::to_string(sizes[n]) + " GB");
    if (download_quota_ == sizes[n] * downloads::gib)
      selected = int(n);
  }
  open_dropdown(
      i18n::tr("Download storage limit"), labels, selected,
      [this, profile, sizes](int n) {
        if (profile != profile_generation_ || n < 0 || n >= int(sizes.size()))
          return;
        uint64_t used = 0;
        if (downloads_store_)
          for (const auto &e : downloads_store_->entries()) {
            if(e.status=="ready"||e.status=="queued"||e.status=="downloading"||e.partial_owned)used+=e.bytes;
            for(const auto &sub:e.subtitles)used+=sub.bytes;
          }
        if (used > sizes[size_t(n)] * downloads::gib) {
          say(i18n::tr("Delete some downloads before lowering this limit."), 7);
          return;
        }
        if (downloads::Store::busy()) {
          say(i18n::tr("Wait for the current download to finish or cancel it "
                       "first."),
              7);
          return;
        }
        download_quota_ = sizes[size_t(n)] * downloads::gib;
        save_profile_settings();
        refresh_settings();
        downloads_build();
      });
  dropdown.message = i18n::tr("Limits this profile's saved videos. It does not reserve or expand PS5 storage. Existing downloads are never removed automatically.");
}
void Session::downloads_diagnostics(const downloads::Diagnostic &report) {
  open_dropdown(i18n::tr("Diagnostic summary"),{i18n::tr("Back")},0,[](int){});
  dropdown.wide=true;
  dropdown.message=downloads::diagnostic_text(report,nuvio_update::current_version);
}
void Session::downloads_build() {
  downloads_content.items.clear();
  download_rows_.clear();
  if (!downloads_store_) {
    changed_ |= kDownloads;
    return;
  }
  download_rows_ = downloads_store_->entries();
  uint64_t used = 0;
  for (const auto &e : download_rows_) {
    if (e.status == "ready" || e.status == "queued" || e.status == "downloading" || e.partial_owned) used += e.bytes;
    for(const auto &sub:e.subtitles)used+=sub.bytes;
  }
  Addon header;
  header.name = i18n::tr("Downloads");
  header.initial = "D";
  header.version = downloads::size_label(used) + " / " +
                   downloads::size_label(download_quota_);
  header.description = i18n::tr(download_queue_paused_ ? "Download queue paused. Select this row to resume." :
      "Movies and episodes saved on this PS5. Keep Max'd open until downloads finish.");
  downloads_content.items.push_back(header);
  for (const auto &e : download_rows_) {
    Addon row;
    row.identity = e.id;
    row.name = e.title;
    row.initial = initial(e.title);
    row.colour = e.status == "ready" ? 0x138b69 : 0x334b75;
    row.version =
        status_label(e.status=="queued" && !download_sources_.count(e.id)?"source-needed":e.status) + " · " + downloads::size_label(e.bytes);
    if (e.status == "downloading" && download_job_ && download_job_->id == e.id)
      row.version += " · " +
                     std::to_string(int(std::min(
                         uint64_t(100), download_job_->bytes.load() * 100 /
                                            std::max(uint64_t(1), e.bytes)))) +
                     "%";
    row.description =
        e.episode.empty()
            ? i18n::tr("Select to play offline, cancel or delete.")
            : e.episode;
    if(!e.subtitles.empty())row.description += std::string(" · ") + i18n::tr("Saved subtitles") + ": " + std::to_string(e.subtitles.size());
    if(e.status!="ready" && e.received)row.description += " · " + downloads::size_label(e.received) + " " + i18n::tr("saved");
    if (!e.error.empty())
      row.description += std::string(" · ") + i18n::tr(e.error.c_str());
    downloads_content.items.push_back(std::move(row));
  }
  changed_ |= kDownloads;
}
void Session::downloads_tick() {
  if (!downloads_store_)
    return;
  const auto now = now_seconds();
  if (now < downloads_next_tick_)
    return;
  downloads_next_tick_ = now + 1;
  downloads_pump();
  if (page_ == Page::downloads || download_job_)
    downloads_build();
}
void Session::detail_stream_actions(int index) {
  if (index < 0 || index >= int(d_streams_.size()))
    return;
  const auto profile = profile_generation_;
  const int generation = d_gen_;
  open_dropdown(i18n::tr("Video source"),
                {i18n::tr("Play"), i18n::tr("Download video"),
                 i18n::tr("Play through streaming server"),
                 i18n::tr("Title actions")},
                0, [this, profile, generation, index](int n) {
                  if (profile != profile_generation_ || generation != d_gen_)
                    return;
                  if (n == 0)
                    detail_play(index, false);
                  else if (n == 1)
                    detail_download(index);
                  else if (n == 2)
                    detail_play(index, true);
                  else if (n == 3)
                    detail_actions();
                });
}
void Session::detail_download(int index) {
  if (!profile_ready_ || watching || resuming_ || index < 0 ||
      index >= int(d_streams_.size()))
    return;
  if (!downloads_visible || !downloads_store_) {
    say(i18n::tr("Enable Video downloads in Settings first."), 7);
    return;
  }
  if (download_checking_ || download_sources_.size() >= 20) {
    say(i18n::tr("Wait for the source check or free a place in the download queue."), 7);
    return;
  }
  if (d_item_.type == "tv") {
    say(i18n::tr("Live channels cannot be downloaded."), 7);
    return;
  }
  const auto stream = d_streams_[size_t(index)];
  const bool resolve = services_.can_resolve(stream);
  if (!stream.direct_http() && !resolve) {
    say(i18n::tr("Downloads need a direct file or a cached debrid source."), 7);
    return;
  }
  downloads::Entry entry;
  entry.id = download_id();
  entry.content_id = d_item_.id;
  entry.type = d_item_.type;
  entry.title = sports::clean(d_item_.name, 240);
  entry.video_id = d_video_id_;
  if (entry.id.empty()) {
    say(i18n::tr("Could not prepare a download. Try again."), 7, true);
    return;
  }
  if (entry.title.find("://") != std::string::npos)
    entry.title = i18n::tr("Video");
  for (const auto &v : d_meta_.videos)
    if (v.id == d_video_id_) {
      entry.season = v.season;
      entry.number = v.episode;
      entry.display_season = display_season(v);
      entry.display_number = display_episode(v);
      entry.episode = "S" + std::to_string(display_season(v)) + " E" +
                      std::to_string(display_episode(v)) + " · " +
                      sports::clean(v.title, 120);
    }
  for (const auto &e : downloads_store_->entries())
    if (e.content_id == entry.content_id && e.type == entry.type && e.video_id == entry.video_id) {
      if(e.status=="ready" || download_sources_.count(e.id)) {
        say(i18n::tr("This video is already in Downloads."),7);return;
      }
      entry.id=e.id;
    }
  const auto profile = profile_generation_, request = ++download_request_;
  const auto services = services_generation_;
  const auto cancel = std::make_shared<std::atomic<bool>>(false);
  download_probe_cancel_ = cancel;
  download_checking_ = true;
  const auto prepared = prepared_;
  const auto epoch = prepared->epoch();
  const auto season =
      entry.display_season >= 0 ? entry.display_season : entry.season;
  const auto episode =
      entry.display_number > 0 ? entry.display_number : entry.number;
  open_dropdown(i18n::tr("Checking download"), {i18n::tr("Cancel")}, 0,
                [this, request, cancel](int) {
                  *cancel = true;
                  if (request == download_request_) {
                    ++download_request_;
                    download_checking_ = false;
                  }
                });
  dropdown.purpose = DropdownState::Purpose::download_probe;
  struct Checked {
    downloads::Request request;
    downloads::Probe probe;
  };
  bg<Checked>(
      [stream, resolve, prepared, epoch, cancel, season, episode] {
        Checked result;
        auto source = stream;
        if (resolve) {
          const auto r =
              prepared->resolve(stream, season, episode, epoch, cancel);
          if (!r.ok) {
            result.probe.error = r.error;
            return result;
          }
          source = r.stream;
        }
        result.request = {source.url, source.request_headers};
        result.probe = downloads::probe(result.request, cancel.get());
        return result;
      },
      [this, profile, request, services, entry, cancel](Checked &checked) {
        if (profile != profile_generation_ || request != download_request_)
          return;
        download_checking_ = false;
        if (cancel->load() || !dropdown_open ||
            dropdown.purpose != DropdownState::Purpose::download_probe)
          return;
        dropdown_cancel();
        if (services != services_generation_) {
          say(i18n::tr("Connected Services changed. Select the stream again."),
              7);
          return;
        }
        if (!checked.probe.ok()) {
          say(i18n::tr(checked.probe.error.c_str()), 9, true);
          return;
        }
        open_dropdown(i18n::tr("Save video offline"),
                      {i18n::tr("Download video"), i18n::tr("Cancel")}, 0,
                      [this, profile, entry, checked](int n) {
                        if (n == 0 && profile == profile_generation_)
                          downloads_start(checked.request, entry,
                                          checked.probe);
                      });
        dropdown.message =
            entry.title + " · " + downloads::size_label(checked.probe.bytes) +
            "\n" +
            i18n::tr(
                "Save to this PS5 for offline playback. Keep Max'd open until "
                "finished. You can cancel or delete it in Downloads.");
      });
}
void Session::downloads_start(const downloads::Request &request, downloads::Entry entry,
                              const downloads::Probe &probe) {
  if(!profile_ready_ || offline_downloads_mode_ || !downloads_visible || !downloads_store_ || watching ||
      download_sources_.size()>=20 || download_sources_.count(entry.id))return;
  if(!downloads_store_->enqueue(entry,probe,download_quota_)) {
    say(i18n::tr("This video exceeds the remaining download limit. Delete videos or raise the storage limit."),9,true);return;
  }
  download_sources_[entry.id]={request,entry,probe};download_queue_.push_back(entry.id);
  downloads_pump();goto_=Page::downloads;downloads_next_tick_=0;downloads_build();
}
void Session::downloads_pump() {
  if(!profile_ready_ || offline_downloads_mode_ || !downloads_visible || !downloads_store_ ||
      download_queue_paused_ || download_job_ || downloads::Store::busy() || watching || resuming_)return;
  while(!download_queue_.empty()) {
    const auto id=download_queue_.front();download_queue_.erase(download_queue_.begin());
    const auto found=download_sources_.find(id);if(found==download_sources_.end())continue;
    const auto pending=found->second;const auto store=downloads_store_;
    const auto job=std::make_shared<downloads::Job>();job->id=id;download_job_=job;
    const auto quota=download_quota_;const auto profile=profile_generation_;
    bg<bool>([store,job,pending,quota] {
      auto current=downloads::probe(pending.request,&job->cancel);
      if(!current.ok() || current.bytes!=pending.probe.bytes){
        job->error=current.ok()?"The source file size changed. Choose the source again.":current.error;
        current=pending.probe;
        // The transfer still validates the headers and never publishes a partial file.
      }
      const auto ok=store->download(pending.request,pending.entry,current,quota,job);job->done=true;return ok;
    },[this,job,profile,id](bool &ok) {
      if(profile!=profile_generation_ || download_job_!=job)return;
      download_diagnostic_=ok?downloads::Diagnostic{}:job->diagnostic;
      download_job_.reset();
      if(!downloads_visible){downloads_build();return;}
      if(!ok && !job->discard && (job->interrupted || job->cancel) && download_sources_.count(id)) {
        download_queue_paused_=true;
        if(std::find(download_queue_.begin(),download_queue_.end(),id)==download_queue_.end())download_queue_.insert(download_queue_.begin(),id);
      } else {
        download_sources_.erase(id);
        if(job->discard && downloads_store_)downloads_store_->erase(id);
      }
      downloads_build();
      say(i18n::tr(ok?"Download ready for offline playback.":job->error.empty()?"Download stopped. Open Downloads for details; check storage and choose the source again if needed.":job->error.c_str()),9,!ok&&!job->cancel);
      downloads_pump();
    });
    break;
  }
}
bool Session::downloads_play(const downloads::Entry &entry) {
  if ((!profile_ready_ && !offline_downloads_mode_) || watching || resuming_ || !downloads_store_)
    return false;
  if (downloads_store_->playback_path(entry.id).empty()) {
    say(i18n::tr("The downloaded file is missing or incomplete."), 8, true);
    return false;
  }
  close_detail();
  d_item_ = {};
  d_item_.id = entry.content_id;
  d_item_.type = entry.type;
  d_item_.name = entry.title;
  d_video_id_ = entry.video_id;
  d_meta_ = {};
  d_meta_loaded_ = true;
  detail = {};
  detail.title = make_title(d_item_, true);
  detail.series = entry.type == "series";
  if (detail.series) {
    ::Video v;
    v.id = entry.video_id;
    v.season = entry.season;
    v.episode = entry.number;
    v.order_season = entry.display_season;
    v.order_episode = entry.display_number;
    const auto split = entry.episode.find(" · ");
    v.title = split == std::string::npos ? entry.episode
                                         : entry.episode.substr(split + 4);
    d_meta_.videos.push_back(v);
  }
  ::Stream stream;
  stream.url = std::string(downloads::scheme) + entry.id;
  stream.name = i18n::tr("Downloaded video");
  stream.addon = i18n::tr("Downloads");
  play_stream(stream, false);
  return watching;
}
bool Session::downloads_resume(const Item &item) {
  if (!downloads_store_)
    return false;
  ::Stream stream;
  if (!saved_stream(item.id,
                    item.type == "series" ? item.video_id : std::string(),
                    &stream) ||
      !starts_with(stream.url, downloads::scheme))
    return false;
  const auto id =
      stream.url.substr(std::char_traits<char>::length(downloads::scheme));
  for (const auto &entry : downloads_store_->entries())
    if (entry.id == id && entry.content_id == item.id &&
        entry.type == item.type &&
        (item.type != "series" || entry.video_id == item.video_id))
      return downloads_play(entry);
  return false;
}
void Session::downloads_activate(int index) {
  if (!downloads_store_ || watching || resuming_)
    return;
  if (index == 0) {
    if(!profile_ready_){say(i18n::tr("Connect and select a profile before streaming."),7);return;}
    open_dropdown(i18n::tr("Download queue"),
      {i18n::tr(download_queue_paused_?"Resume queue":"Pause queue"),i18n::tr("Download storage limit"),i18n::tr("Diagnostic summary")},0,
      [this](int n){if(n==0){download_queue_paused_=!download_queue_paused_;if(download_queue_paused_&&download_job_)download_job_->cancel=true;downloads_pump();downloads_build();}else if(n==1)downloads_limit();else if(n==2){auto report=download_diagnostic_;if(report.step==downloads::Step::none)for(const auto &row:download_rows_)if(row.diagnostic.step!=downloads::Step::none){report=row.diagnostic;break;}downloads_diagnostics(report);}});
    dropdown.message=i18n::tr("Download queue: select sources for movies or episodes; files download one at a time.");
    return;
  }
  if (index < 1 || size_t(index - 1) >= download_rows_.size())
    return;
  const auto entry = download_rows_[size_t(index - 1)];
  const auto profile = profile_generation_;
  if (download_job_ && download_job_->id==entry.id) {
    open_dropdown(entry.title,{i18n::tr("Pause download"),i18n::tr("Cancel download")},0,
      [this,profile,entry](int n){if(n<0||profile!=profile_generation_||!download_job_||download_job_->id!=entry.id)return;
        download_queue_paused_=n==0;download_job_->discard=n==1;download_job_->cancel=true;});
    return;
  }
  const bool ready = entry.status == "ready";
  std::vector<std::string> choices;
  if (ready)
    choices.push_back(i18n::tr("Play offline"));
  choices.push_back(i18n::tr("Delete download"));
  choices.push_back(i18n::tr(ready?"Save subtitles":download_sources_.count(entry.id)?"Resume download":"Choose source"));
  const int diagnostic_index=int(choices.size());
  choices.push_back(i18n::tr("Diagnostic summary"));
  open_dropdown(entry.title, choices, 0, [this, profile, entry, ready, diagnostic_index](int n) {
    if (n < 0 || profile != profile_generation_ || !downloads_store_)
      return;
    if(n==diagnostic_index){downloads_diagnostics(entry.diagnostic);return;}
    if (ready && n == 0) {
      downloads_play(entry);
      return;
    }
    if(n==(ready?2:1)) {
      if(!profile_ready_ || offline_downloads_mode_){say(i18n::tr("Connect and select a profile before streaming."),7);return;}
      if(ready){downloads_subtitles(entry);return;}
      if(download_sources_.count(entry.id)) {
        download_queue_.erase(std::remove(download_queue_.begin(),download_queue_.end(),entry.id),download_queue_.end());
        download_queue_.insert(download_queue_.begin(),entry.id);download_queue_paused_=false;downloads_pump();downloads_build();return;
      }
      Item item;item.id=entry.content_id;item.type=entry.type;item.name=entry.title;item.video_id=entry.video_id;
      open_title(make_title(item,false),entry.video_id);return;
    }
    open_dropdown(i18n::tr("Delete download?"),
                  {i18n::tr("Delete download"), i18n::tr("Cancel")}, 1,
                  [this, profile, entry](int pick) {
                    if (pick != 0 || profile != profile_generation_ ||
                        !downloads_store_)
                      return;
                    download_queue_.erase(std::remove(download_queue_.begin(),download_queue_.end(),entry.id),download_queue_.end());
                    download_sources_.erase(entry.id);
                    if (!downloads_store_->erase(entry.id))
                      say(i18n::tr("Could not delete the download. Cancel any "
                                   "active download first."),
                          8, true);
                    downloads_build();
                  });
  });
}
void Session::downloads_subtitles(const downloads::Entry &entry) {
  if(!profile_ready_ || offline_downloads_mode_ || !downloads_store_ || entry.status!="ready" ||
      watching || resuming_ || page_!=Page::downloads)return;
  if(download_subtitle_cancel_)*download_subtitle_cancel_=true;
  const auto cancel=std::make_shared<std::atomic<bool>>(false);download_subtitle_cancel_=cancel;
  std::vector<std::pair<std::string,std::string>> sources;
  for(const auto &addon:addons_)if(addon->supports("subtitles",entry.type,entry.video_id)) {
    sources.push_back({addon->name,addon->resource_url("subtitles",entry.type,entry.video_id)});if(sources.size()==4)break;
  }
  const auto profile=profile_generation_;const auto playback=w_gen_;
  say(i18n::tr("Looking for subtitles to save..."),5);
  bg<std::vector<SubtitleTrack>>([sources,cancel] {
    std::vector<SubtitleTrack> tracks;
    for(const auto &source:sources) {
      if(*cancel)break;
      json response;std::string error;
      if(!fetch_json(source.second,response,error,8))continue;
      for(auto track:parse_subtitles(response,source.first)){tracks.push_back(std::move(track));if(tracks.size()==80)return tracks;}
    }
    return tracks;
  },[this,profile,playback,entry,cancel](std::vector<SubtitleTrack> &tracks) {
    if(*cancel || profile!=profile_generation_ || !profile_ready_ || !downloads_store_ ||
        playback!=w_gen_ || watching || resuming_ || page_!=Page::downloads)return;
    if(tracks.empty()){say(i18n::tr("No subtitle files are available for this video."),8);return;}
    std::vector<std::string> labels;for(const auto &track:tracks)labels.push_back(track.label+" · "+track.addon);
    open_dropdown(i18n::tr("Save subtitles"),labels,0,[this,profile,entry,tracks](int n){
      if(profile==profile_generation_ && n>=0 && n<int(tracks.size()))downloads_save_subtitle(entry,tracks[size_t(n)]);
    });
    dropdown.message=i18n::tr("Save subtitle files from Downloads before going offline.");
  });
}
void Session::downloads_save_subtitle(const downloads::Entry &entry,const SubtitleTrack &track) {
  if(!profile_ready_ || offline_downloads_mode_ || !downloads_store_)return;
  const auto store=downloads_store_;const auto quota=download_quota_;const auto profile=profile_generation_;
  const auto cancel=download_subtitle_cancel_;
  struct Result {bool ok=false;std::string error;};
  bg<Result>([store,quota,entry,track,cancel] {
    Result result;if(cancel&&*cancel)return result;
    auto response=http_get_subtitle(track.url,cancel.get());
    if(!response.ok()){result.error="Could not download the subtitles.";return result;}
    if(cancel&&*cancel)return result;
    result.ok=store->save_subtitle(entry.id,language_to_iso639_2(track.lang),track.label,to_utf8(response.body,track.lang),quota,result.error);
    return result;
  },[this,profile,cancel](Result &result){
    if(profile!=profile_generation_ || (cancel&&*cancel))return;
    say(i18n::tr(result.ok?"Subtitles saved for offline playback.":result.error.empty()?"Could not save the subtitles.":result.error.c_str()),8,!result.ok);
    downloads_build();
  });
}
} // namespace sx
