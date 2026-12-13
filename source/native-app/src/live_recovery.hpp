// Profile-local, conservative recovery from loaded channels, without probing streams.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "live_channel_prefs.hpp"
namespace live_recovery {
inline bool enabled(const json& state) { return jbool(state,"smart_recovery",false); }
inline int buffer_mb(const json& state) {const auto& n=jobj(state,"timeshift_mb");return n.is_number_integer()&&(n==128||n==256)?n.get<int>():0;}
inline bool valid(const json& state) {
 if(state.contains("smart_recovery")&&!state["smart_recovery"].is_boolean())return false;
 if(state.contains("timeshift_mb")&&(!state["timeshift_mb"].is_number_integer()||
   (state["timeshift_mb"]!=0 && state["timeshift_mb"]!=128 && state["timeshift_mb"]!=256)))return false;
 return true;
}
inline std::vector<live_tv::Channel> candidates(const json& state,const std::string& view,
 const std::vector<live_tv::Channel>& channels,const live_tv::Channel& selected) {
 std::vector<live_tv::Channel> result;
 if(!enabled(state))return result;
 const auto current=std::find_if(channels.begin(),channels.end(),[&](const auto& c){
  return live_channel_prefs::key(view,c)==live_channel_prefs::key(view,selected);
 });
 if(current==channels.end())return result;
 for(auto n:live_channel_prefs::backups(channels,size_t(current-channels.begin()))) {
  const auto& c=channels[n];
  if(live_channel_prefs::hidden(state,view,c) || (!c.guide_country.empty()&&!selected.guide_country.empty()&&c.guide_country!=selected.guide_country) ||
     (!c.epg_id.empty()&&!selected.epg_id.empty()&&c.epg_id!=selected.epg_id))continue;
  if(!live_tv::http_url(c.url) && c.url.rfind("nuvio-stalker:",0)!=0)continue;
  result.push_back(c);if(result.size()==3)break;
 }
 return result;
}
}
