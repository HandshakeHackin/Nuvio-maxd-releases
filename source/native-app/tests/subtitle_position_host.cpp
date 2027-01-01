#include "subtitle_position_boundary.hpp"
#include <cassert>
#include <climits>
#include <iostream>
using nlohmann::json;
int main() {
 using namespace subtitle_position;
 assert(normalize(-1)==2&&normalize(INT_MAX)==2&&offset(2)==0);
 assert(translation(900,1000,0)>0&&translation(900,1000,0)<=56);
 assert(translation(900,1000,4)<0&&translation(900,1000,2)==0);
 assert(translation(0,2000,0)==0&&translation(LLONG_MIN,10,0)==0);
 assert(baseline(960,0,50,0)>baseline(960,0,50,2));
 assert(baseline(960,0,50,4)<baseline(960,0,50,2));
 for(const auto& bad:std::vector<json>{nullptr,true,"bad",.5,-1,5,ULLONG_MAX})assert(load({{"subtitle_position",bad}})==2);
 for(int i=0;i<5;++i){json j;save(j,i);assert(load(j)==i);}
 sx::Session s;s.subtitle_position_menu();assert(s.dropdown.options.size()==5&&s.dropdown.selected==2);
 s.pick(0);assert(s.prefs_.subtitle_style.position==0&&s.playing.subtitle_style.position==0);
 assert(load(sx::position_files["profile/1/profile-settings.json"])==0);
 s.fail_save=true;s.subtitle_position_menu();s.pick(4);assert(s.prefs_.subtitle_style.position==0&&!s.notice.empty());s.fail_save=false;
 s.subtitle_position_menu(true);s.pick(1);assert(s.menus==1&&s.prefs_.subtitle_style.position==1);
 s.subtitle_position_menu(true);auto old=s.chosen;const int before=s.saves;++s.w_gen_;old(4);assert(s.saves==before);
 s.subtitle_position_menu();old=s.chosen;++s.profile_generation_;old(4);assert(s.saves==before);
 const auto first=sx::position_files["profile/1/profile-settings.json"];
 s.profile_dir_="profile/2";s.prefs_.subtitle_style.position=load(json::object());assert(s.prefs_.subtitle_style.position==2);
 s.subtitle_position_menu();s.pick(4);assert(load(sx::position_files["profile/2/profile-settings.json"])==4);
 assert(sx::position_files["profile/1/profile-settings.json"]==first);
 s.subtitle_position_menu(true);old=s.chosen;s.watching=false;const int stopped=s.saves;old(0);assert(s.saves==stopped);
 s.profile_ready_=false;s.subtitle_position_menu();assert(!s.subtitle_position_save(0));
 std::cout<<"Subtitle position: five choices, safe bounds, live menu, private profile roundtrip, invalid values, failed-save rollback and stale profile/playback guards passed\n";
}
