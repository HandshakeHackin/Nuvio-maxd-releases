#pragma once
#include "live_recovery.hpp"
#include "connection_health.h"
#include "live_timeshift.h"
#include "../ui/content.hpp"
#include "../ui/overlays.hpp"
#include "stremio.h"
#include <optional>
#include <memory>
#include <functional>
namespace sx {
struct Session {
 bool profile_ready_=true,watching=false,resuming_=false,backup_busy_=false,multiview_active=false,launch_open=false;
 bool live_loading_=false,live_refresh_failed_=false,live_guide_loading_=false,health_open_=false,health_busy_=false;
 unsigned profile_generation_=1,health_generation_=0;
 json live_state_=json::object();std::string live_source_="one",profile_dir_;
 std::vector<live_tv::Channel> live_channels_,live_recovery_channels_;
 std::vector<connection_health::Item> health_results_;
 std::shared_ptr<std::atomic<bool>> health_cancel_;
 std::optional<int> sports_current_game_;
 struct Item {std::string id="live:one",type="tv";} w_item_;
 struct Guide {std::vector<int> channels;} live_guide_xml_;
 std::vector<int> live_guide_channels_,live_guide_documents_,media_accounts_;
 std::vector<std::shared_ptr<::Addon>> addons_;
 std::string live_guide_auto_url_;
 std::map<std::string,std::string> live_source_guides_;
 struct Subtitle {bool loading=false,failed=false;std::string url;} ;std::vector<Subtitle> w_subs_;int w_sub_active_=-1;
 struct PlayerStub {LiveTimeshift::Snapshot live_window() const{return {};}} player_;
 DropdownState dropdown;std::function<void(int)> picked;
 std::function<void()> worker,ready;
 std::vector<live_tv::Channel> played;
 int stops=0,opens=0,refreshes=0;bool save_ok=true;
 void open_dropdown(const std::string& title,const std::vector<std::string>& rows,int selected,std::function<void(int)> callback){dropdown=DropdownState{};dropdown.title=title;dropdown.options=rows;dropdown.selected=selected;picked=std::move(callback);++opens;}
 void choose(int pick){const auto callback=picked;callback(pick);}
 void say(const std::string&,double=4,bool=false){}
 void refresh_settings(){++refreshes;}
 bool live_save(){return save_ok;}
 void watch_stop(bool){watching=false;++stops;live_recovery_channels_.clear();}
 void live_play(const live_tv::Channel& c,const std::optional<int>&,bool){if(watching)throw std::runtime_error("overlapping connections");watching=true;played.push_back(c);}
 void diagnostic_menu(){}
 template<class T>void bg(std::function<T()> work,std::function<void(T&)> done,bool=false){worker=[this,work=std::move(work),done=std::move(done)]{auto result=std::make_shared<T>(work());ready=[result,done]{done(*result);};};}
 void live_reliability_reset();bool live_try_recovery();void live_reliability_menu(bool);
 void connection_health_menu();void connection_health_check();std::string connection_health_summary() const;
};
}
