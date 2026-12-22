// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.hpp"
#include "live_recovery.hpp"
#include "diagnostics.h"
#include "config_backup.h"
#include "../update/core.hpp"
#include "i18n.hpp"
#include <algorithm>
#include <sstream>
namespace sx {
void Session::live_reliability_reset() {
 if(watching && w_item_.type=="tv")watch_stop(false);
 live_recovery_channels_.clear();
 if(health_cancel_)*health_cancel_=true;
 ++health_generation_;health_busy_=health_open_=false;health_results_.clear();
}
bool Session::live_try_recovery() {
 if(!profile_ready_ || !watching || w_item_.type!="tv" || w_item_.id.rfind("live:",0)!=0 ||
    !live_recovery::enabled(live_state_) || live_recovery_channels_.empty() || multiview_active)return false;
 auto next=live_recovery_channels_.front();
 auto remaining=live_recovery_channels_;remaining.erase(remaining.begin());
 const auto game=sports_current_game_;
 watch_stop(false); // close/join the previous player before opening another source
 live_recovery_channels_=std::move(remaining);
 say(i18n::tr("Trying a backup channel. The rewind buffer starts again."),6);
 live_play(next,game,true);return true;
}
void Session::live_reliability_menu(bool buffer) {
 if(!profile_ready_ || backup_busy_ || watching || resuming_){say(i18n::tr("Stop playback before changing Live TV buffering or recovery."),6);return;}
 const auto profile=profile_generation_;
 const std::vector<std::string> rows=buffer?std::vector<std::string>{i18n::tr("Off"),"128 MiB","256 MiB"}:std::vector<std::string>{i18n::tr("Off"),i18n::tr("On")};
 open_dropdown(i18n::tr(buffer?"Pause and rewind live TV":"Smart channel recovery"),rows,
   buffer?(live_recovery::buffer_mb(live_state_)==256?2:live_recovery::buffer_mb(live_state_)==128?1:0):int(live_recovery::enabled(live_state_)),
   [this,profile,buffer](int pick) {
    if(profile!=profile_generation_ || !profile_ready_ || watching || resuming_ || backup_busy_ || pick<0 || pick>(buffer?2:1))return;
    const auto previous=live_state_;
    if(buffer)live_state_["timeshift_mb"]=pick==2?256:pick==1?128:0;
    else live_state_["smart_recovery"]=bool(pick);
    if(!live_save())live_state_=previous;
    refresh_settings();
   });
 dropdown.wide=true;
 dropdown.message=i18n::tr(buffer?
  "Native/EVO only. Keeps up to ten minutes in RAM, limited by bitrate and the selected size. Cross pauses, Left/Right rewinds or advances, L3 goes live. Stops and channel changes erase the buffer. Audio track changes require buffering to be off.":
  "Try up to three matching, visible backups from the loaded channel list after a failure or 30 seconds without progress. Stops the previous connection first. Names, country tags and guide IDs must agree; matches may still be imperfect. Off by default.");
}
std::string Session::connection_health_summary() const {
 std::ostringstream out;
 out<<"Nuvio Max'd "<<nuvio_update::current_version<<"\nConfigured TV sources: "<<free_tv::sources(live_state_).size()
    <<"\nLoaded channels: "<<live_channels_.size()<<"\nPlaylist: "<<(live_loading_?"loading":live_refresh_failed_?"last refresh failed; saved list retained":live_channels_.empty()?"not loaded or empty":"loaded")
    <<"\nGuide: "<<(!jbool(live_state_,"guide_enabled",true)?"disabled":live_guide_loading_?"loading":!live_guide_xml_.channels.empty()||!live_guide_channels_.empty()||!live_guide_documents_.empty()?"cached listings available":"no cached listings")
    <<"\nAddons loaded: "<<addons_.size()<<"\nMedia servers configured: "<<media_accounts_.size()
    <<"\nChannel recovery: "<<(live_recovery::enabled(live_state_)?"on":"off")
    <<"\nRewind budget: "<<live_recovery::buffer_mb(live_state_)<<" MiB\n";
 const auto w=player_.live_window();
 if(w.ready)out<<"Rewind retained: "<<int(std::max(0.0,w.last-w.first))<<" seconds; "<<(w.bytes>>20)<<" MiB\n";
 size_t subtitle_loading=0,subtitle_failed=0;
 for(const auto& sub:w_subs_){subtitle_loading+=size_t(sub.loading);subtitle_failed+=size_t(sub.failed);}
 out<<"Subtitle tracks: "<<w_subs_.size()<<"; selected: "<<(w_sub_active_>=0?"yes":"no")<<"; downloading: "<<subtitle_loading<<"; failed: "<<subtitle_failed<<"\n";
 out<<nuvio_diagnostics::support_summary(nuvio_update::current_version)<<"\n"<<connection_health::report(health_results_);
 out<<"Portal handshakes, USB reads, individual streams and subtitle downloads are not requested by these checks.\n";
 return out.str();
}
void Session::connection_health_menu() {
 if(!profile_ready_)return;
 health_open_=true;
 std::vector<std::string> rows{i18n::tr(health_busy_?"Cancel connection checks":"Run connection checks"),i18n::tr("Save connection health report"),i18n::tr("Playback diagnostics")};
 for(const auto& item:health_results_)rows.push_back(std::string(i18n::tr(item.kind==connection_health::Kind::tv?"TV source":item.kind==connection_health::Kind::guide?"Guide":"Addon"))+" "+std::to_string(item.number)+": "+i18n::tr(connection_health::label(item.status)));
 open_dropdown(i18n::tr("Connection health"),rows,0,[this,profile=profile_generation_](int pick) {
  health_open_=false;if(profile!=profile_generation_||!profile_ready_)return;
  if(pick==0) {
   if(health_busy_){if(health_cancel_)*health_cancel_=true;connection_health_menu();}
   else connection_health_check();
  } else if(pick==1) {
   const bool ok=config_backup::save(profile_dir_+"/connection-health.txt",connection_health_summary());
   say(i18n::tr(ok?"Saved connection-health.txt in this profile's storage. No source names, filenames, URLs or credentials are included.":"Could not save the connection health report."),8,!ok);
  } else if(pick==2)diagnostic_menu();
  else if(pick>=3)connection_health_menu();
 });
 dropdown.active=-1;
 dropdown.wide=true;
 // Full detail remains available in the private, sanitized text report.
 dropdown.message=std::string(i18n::tr("Loaded channels"))+": "+std::to_string(live_channels_.size())+" · "+i18n::tr(live_refresh_failed_?"Last playlist refresh failed":live_loading_?"Loading channels...":"Saved channel list retained")+"\n"+
  i18n::tr("Guide")+": "+i18n::tr(live_guide_loading_?"Loading":!live_guide_xml_.channels.empty()||!live_guide_channels_.empty()||!live_guide_documents_.empty()?"Cached listings available":"No cached listings")+"\n"+
  i18n::tr("Metadata checks only. Save the report for playback and subtitle details.");
}
void Session::connection_health_check() {
 if(watching || resuming_ || launch_open || live_loading_ || live_guide_loading_ || multiview_active || health_busy_) {
  say(i18n::tr("Stop playback and wait for source loading before running checks."),6);return;
 }
 std::vector<connection_health::Endpoint> endpoints;
 unsigned number=0;
 for(const auto& source:free_tv::sources(live_state_)) {
  ++number;const auto type=jstr(source,"type");auto url=jstr(source,"url");
  if(type=="usb"||type=="stalker")continue;
  if(type=="free-tv")url=std::string(free_tv::data_root)+"countries.json";
  else if(type=="xtream") {
   while(!url.empty()&&url.back()=='/')url.pop_back();
   url+="/player_api.php?username="+feature_http::encode(jstr(source,"username"))+"&password="+feature_http::encode(jstr(source,"password"));
  }
  if(endpoints.size()<24)endpoints.push_back({connection_health::Kind::tv,number,url});
 }
 number=0;
 for(const auto& row:live_source_guides_)if(endpoints.size()<24)endpoints.push_back({connection_health::Kind::guide,++number,row.second});
 if(!live_guide_auto_url_.empty()&&endpoints.size()<24)endpoints.push_back({connection_health::Kind::guide,++number,live_guide_auto_url_});
 number=0;
 for(const auto& addon:addons_)if(addon && endpoints.size()<24)endpoints.push_back({connection_health::Kind::addon,++number,addon->transport_url});
 health_cancel_=std::make_shared<std::atomic<bool>>(false);const auto cancel=health_cancel_;
 const auto profile=profile_generation_,generation=++health_generation_;health_busy_=true;
 bg<std::vector<connection_health::Item>>([endpoints,cancel]{return connection_health::check(endpoints,cancel.get());},
  [this,profile,generation](auto& results) {
   if(profile!=profile_generation_||generation!=health_generation_)return;
   health_busy_=false;health_results_=std::move(results);
   if(health_open_)connection_health_menu();
  });
 connection_health_menu();
}
}
