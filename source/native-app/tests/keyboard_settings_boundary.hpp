// Account and file edges only; compile the production keyboard menu unchanged.
#pragma once
#include "search_keyboard_settings.hpp"
#include "i18n.hpp"
#include <functional>
#include <map>
namespace sx {
inline std::map<std::string,json> keyboard_files;
inline bool load_json(const std::string& path,json& out){auto i=keyboard_files.find(path);if(i==keyboard_files.end())return false;out=i->second;return true;}
struct Session {
 bool profile_ready_=true,fail_save=false;unsigned profile_generation_=1;int saves=0;
 std::string profile_dir_="profile/1",notice;
 search_keyboard::Preferences search_keyboard_preferences_;
 struct {std::string title,message;std::vector<std::string> options;int selected=0;bool wide=false;} dropdown;
 std::function<void(int)> chosen;
 void keyboard_menu();bool keyboard_save(const search_keyboard::Preferences&);
 void save_profile_settings(){++saves;if(profile_ready_&&!fail_save)search_keyboard::save_settings(keyboard_files[profile_dir_+"/profile-settings.json"],search_keyboard_preferences_);}
 void refresh_settings(){}
 void say(const std::string& s,double,bool){notice=s;}
 void open_dropdown(const std::string& title,const std::vector<std::string>& options,int selected,std::function<void(int)> done){dropdown.title=title;dropdown.options=options;dropdown.selected=selected;dropdown.message.clear();chosen=std::move(done);}
 void pick(int n){auto fn=std::move(chosen);chosen=nullptr;if(fn)fn(n);}
};
}
