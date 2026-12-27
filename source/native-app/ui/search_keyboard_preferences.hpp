// Profile-local keyboard choices shared with configuration backup.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstddef>
namespace sx::search_keyboard {
enum class Layout {language,alphabetical};
enum class Shortcut {none,erase,shift,previous_language,next_language,space};
inline constexpr const char* button_ids[]={"square","l1","r1","l2","r2"};
inline constexpr const char* button_labels[]={"Square","L1","R1","L2","R2"};
inline constexpr const char* shortcut_ids[]={"none","delete","shift","previous_language","next_language","space"};
inline const char* shortcut_label(Shortcut action){
 switch(action){case Shortcut::erase:return "Delete";case Shortcut::shift:return "Shift";case Shortcut::previous_language:return "Previous language";case Shortcut::next_language:return "Next language";case Shortcut::space:return "Space";default:return "None";}
}
struct Preferences {
 Layout layout=Layout::language;
 std::array<Shortcut,5> shortcuts{Shortcut::shift,Shortcut::previous_language,Shortcut::next_language,Shortcut::none,Shortcut::none};
 bool operator==(const Preferences&)const=default;
};
}
