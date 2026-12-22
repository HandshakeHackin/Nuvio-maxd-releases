#include "live_health_session_boundary.hpp"
#include <iostream>
#include <stdexcept>
#include <fstream>
void require(bool value,const char* text){if(!value)throw std::runtime_error(text);}
int main(int argc,char** argv) try {
 require(argc==2,"profile fixture directory missing");sx::Session s;s.profile_dir_=argv[1];s.live_state_["smart_recovery"]=true;s.watching=true;
 json scenes;
 const auto capture=[&](const char* key){scenes[key]={{"title",s.dropdown.title},{"message",s.dropdown.message},{"options",s.dropdown.options},{"wide",s.dropdown.wide}};};
 for(int n=0;n<3;++n){live_tv::Channel c;c.id=std::to_string(n);c.url="https://private.invalid/secret";c.headers={"Authorization: credential-secret"};s.live_recovery_channels_.push_back(c);}
 s.w_item_.type="iptv-movie";require(!s.live_try_recovery(),"IPTV VOD is excluded from live recovery");s.w_item_.type="tv";
 s.multiview_active=true;require(!s.live_try_recovery(),"multiview is excluded from automatic recovery");s.multiview_active=false;
 s.profile_ready_=false;require(!s.live_try_recovery(),"recovery needs the active profile");s.profile_ready_=true;
 for(int n=0;n<3;++n)require(s.live_try_recovery(),"backup attempt starts");
 require(s.stops==3&&s.played.size()==3&&s.played[2].id=="2"&&!s.live_try_recovery(),"recovery budget remains consumed across switches");
 require(s.played[0].headers[0]=="Authorization: credential-secret","provider headers preserved only for selected backup");
 s.live_reliability_reset();require(!s.watching&&s.live_recovery_channels_.empty(),"profile reset stops live capture");
 s.live_reliability_menu(true);capture("live-timeshift-settings");
 s.live_reliability_menu(false);capture("smart-channel-recovery");
 s.connection_health_menu();capture("connection-health");
 std::ofstream(std::string(argv[1])+"/../ui-scenes.json")<<scenes.dump(2);
 s.health_cancel_=std::make_shared<std::atomic<bool>>(false);const auto cancel=s.health_cancel_;s.health_busy_=true;s.health_results_.push_back({connection_health::Kind::tv,1});
 s.live_reliability_reset();require(*cancel&&!s.health_busy_&&s.health_results_.empty(),"profile reset cancels and erases health results");
 s.live_reliability_menu(true);s.save_ok=false;s.choose(2);require(live_recovery::buffer_mb(s.live_state_)==0,"failed save rolls rewind setting back");
 s.save_ok=true;s.live_reliability_menu(true);s.choose(1);require(live_recovery::buffer_mb(s.live_state_)==128,"rewind setting saves");
 s.live_reliability_menu(false);++s.profile_generation_;s.choose(0);require(live_recovery::enabled(s.live_state_),"old profile settings callback ignored");
 s.w_subs_.push_back({true,true,"https://private.invalid/subtitle-secret.srt"});s.live_state_["sources"]=json::array({{{"id","one"},{"type","m3u"},{"name","Name-secret"},{"url","https://private.invalid/playlist-secret"}}});
 const auto report=s.connection_health_summary();require(report.find("secret")==std::string::npos&&report.find("private.invalid")==std::string::npos,"session report strips source names, subtitle URL and credentials");
 require(report.find("downloading: 1; failed: 1")!=std::string::npos,"subtitle state present without file details");
 s.live_state_["sources"]=json::array();s.connection_health_check();require(s.health_busy_&&s.health_open_,"explicit checks start asynchronously");
 s.choose(-1);const auto opens=s.opens;s.worker();s.ready();require(!s.health_busy_&&s.opens==opens,"completed checks do not reopen a closed screen");
 s.connection_health_check();s.worker();s.live_reliability_reset();++s.profile_generation_;s.health_results_.push_back({connection_health::Kind::tv,99});s.ready();
 require(s.health_results_.size()==1&&s.health_results_[0].number==99,"late health result cannot cross profiles");
 s.watching=true;s.worker=nullptr;s.connection_health_check();require(!s.worker,"active playback prevents probe scheduling");
 std::cout<<"Live health Session: sequential bounded recovery, profile cleanup, persistence rollback, privacy, cancelled UI and stale callbacks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
