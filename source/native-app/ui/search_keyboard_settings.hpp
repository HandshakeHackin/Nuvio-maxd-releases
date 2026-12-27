// Profile-local search keyboard settings; secret entry stays in the PS5 IME.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "search_keyboard.hpp"
#include "util.h"
namespace sx::search_keyboard {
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
