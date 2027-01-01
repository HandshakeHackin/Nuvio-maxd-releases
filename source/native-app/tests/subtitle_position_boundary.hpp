// Compile the actual subtitle-position menu; hold account/file edges here.
#pragma once
#include "../gl/subtitle_position_preferences.hpp"
#include "../ui/subtitle_style.hpp"
#include "../ui/i18n.hpp"
#include <functional>
#include <map>
#include <string>
#include <vector>
namespace sx {
using json=nlohmann::json;
inline std::map<std::string,nlohmann::json> position_files;
inline bool load_json(const std::string& path,nlohmann::json& out) {
 auto i=position_files.find(path);if(i==position_files.end())return false;out=i->second;return true;
}
struct Session {
 bool profile_ready_=true,watching=true,fail_save=false;unsigned profile_generation_=1;int w_gen_=1,saves=0,menus=0;
 std::string profile_dir_="profile/1",notice;
 struct {SubtitleStyle subtitle_style;} prefs_,playing;
 struct {std::string title,message;std::vector<std::string> options;int selected=0;} dropdown;
 std::function<void(int)> chosen;
 void subtitle_position_menu(bool in_player=false);
 bool subtitle_position_save(int);
 void save_profile_settings(){++saves;if(!fail_save)subtitle_position::save(position_files[profile_dir_+"/profile-settings.json"],prefs_.subtitle_style.position);}
 void refresh_settings(){}
 void watch_style(){++menus;}
 void say(const std::string& text,double,bool){notice=text;}
 void open_dropdown(const std::string& title,const std::vector<std::string>& options,int selected,std::function<void(int)> cb){dropdown.title=title;dropdown.options=options;dropdown.selected=selected;chosen=std::move(cb);}
 void pick(int value){auto cb=std::move(chosen);chosen=nullptr;if(cb)cb(value);}
};
}
