// Profile-local search keyboard settings; secret entry stays in the PS5 IME.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "search_keyboard_preferences.hpp"
#include "util.h"
namespace sx::search_keyboard {
inline bool valid_settings(const json& root){
 if(!root.contains("search_keyboard"))return true;
 const auto& saved=root["search_keyboard"];
 if(!saved.is_object()||saved.size()>2)return false;
 for(const auto& field:saved.items())if(field.key()!="layout"&&field.key()!="shortcuts")return false;
 if(saved.contains("layout")&&(!saved["layout"].is_string()||(saved["layout"]!="language"&&saved["layout"]!="alphabetical")))return false;
 if(!saved.contains("shortcuts"))return true;
 const auto& shortcuts=saved["shortcuts"];
 if(!shortcuts.is_object()||shortcuts.size()>std::size(button_ids))return false;
 for(const auto& field:shortcuts.items()){
  bool button=false,action=false;
  for(const auto* id:button_ids)if(field.key()==id)button=true;
  if(!button||!field.value().is_string())return false;
  for(const auto* id:shortcut_ids)if(field.value()==id)action=true;
  if(!action)return false;
 }
 return true;
}
inline Preferences load_settings(const json& root){
 Preferences result;const auto& saved=jobj(root,"search_keyboard");
 if(jstr(saved,"layout")=="alphabetical")result.layout=Layout::alphabetical;
 const auto& shortcuts=jobj(saved,"shortcuts");
 for(std::size_t n=0;n<result.shortcuts.size();++n){
  const auto id=jstr(shortcuts,button_ids[n]);if(id.empty())continue;
  for(std::size_t a=0;a<std::size(shortcut_ids);++a)if(id==shortcut_ids[a]){result.shortcuts[n]=Shortcut(a);break;}
 }
 return result;
}
inline void save_settings(json& root,const Preferences& prefs){
 json shortcuts=json::object();
 for(std::size_t n=0;n<prefs.shortcuts.size();++n){
  const auto action=std::size_t(prefs.shortcuts[n]);
  shortcuts[button_ids[n]]=shortcut_ids[action<std::size(shortcut_ids)?action:0];
 }
 root["search_keyboard"]={{"layout",prefs.layout==Layout::alphabetical?"alphabetical":"language"},{"shortcuts",shortcuts}};
}
}
