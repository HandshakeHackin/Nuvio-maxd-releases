// Search keyboard preferences are independent of browsing/playback mappings.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.hpp"
namespace sx {
bool Session::keyboard_save(const search_keyboard::Preferences& before){
 save_profile_settings();json stored;
 if(!profile_ready_ || !load_json(profile_dir_+"/profile-settings.json",stored) || search_keyboard::load_settings(stored)!=search_keyboard_preferences_){
  search_keyboard_preferences_=before;refresh_settings();
  say(i18n::tr("Could not save keyboard settings. Previous controls restored."),8,true);return false;
 }
 refresh_settings();return true;
}
void Session::keyboard_menu(){
 if(!profile_ready_)return;
 using namespace search_keyboard;
 std::vector<std::string> options{std::string(i18n::tr("Keyboard layout"))+": "+i18n::tr(search_keyboard_preferences_.layout==Layout::alphabetical?"Alphabetical (Latin)":"Language default")};
 for(std::size_t n=0;n<std::size(button_ids);++n)options.push_back(std::string(i18n::tr(button_labels[n]))+" → "+i18n::tr(shortcut_label(search_keyboard_preferences_.shortcuts[n])));
 options.push_back(i18n::tr("Reset keyboard settings"));const auto generation=profile_generation_;
 open_dropdown(i18n::tr("Search keyboard"),options,0,[this,generation](int choice){
  if(generation!=profile_generation_ || !profile_ready_ || choice<0 || choice>6)return;
  if(choice==0){
   open_dropdown(i18n::tr("Keyboard layout"),{i18n::tr("Language default"),i18n::tr("Alphabetical (Latin)")},search_keyboard_preferences_.layout==Layout::alphabetical?1:0,[this,generation](int pick){
    if(generation!=profile_generation_ || !profile_ready_ || pick<0 || pick>1)return;
    const auto before=search_keyboard_preferences_;search_keyboard_preferences_.layout=pick?Layout::alphabetical:Layout::language;
    if(keyboard_save(before))keyboard_menu();
   });
   dropdown.message=i18n::tr("Alphabetical order applies to Latin keyboards. Other languages keep their normal order.");
  }else if(choice==6){
   open_dropdown(i18n::tr("Reset keyboard settings"),{i18n::tr("Cancel"),i18n::tr("Reset")},0,[this,generation](int pick){
    if(pick!=1 || generation!=profile_generation_ || !profile_ready_)return;
    const auto before=search_keyboard_preferences_;search_keyboard_preferences_={};
    if(keyboard_save(before))keyboard_menu();
   });
  }else{
   const auto button=std::size_t(choice-1);std::vector<std::string> actions;
   for(std::size_t n=0;n<std::size(shortcut_ids);++n)actions.emplace_back(i18n::tr(shortcut_label(Shortcut(n))));
   open_dropdown(i18n::tr(button_labels[button]),actions,int(search_keyboard_preferences_.shortcuts[button]),[this,generation,button](int pick){
    if(generation!=profile_generation_ || !profile_ready_ || pick<0 || std::size_t(pick)>=std::size(shortcut_ids))return;
    const auto before=search_keyboard_preferences_;search_keyboard_preferences_.shortcuts[button]=Shortcut(pick);
    if(keyboard_save(before))keyboard_menu();
   });
  }
 });
 dropdown.wide=true;dropdown.message=i18n::tr("Keyboard layout and shortcuts are saved for this profile.");
}
}
