#include "keyboard_settings_boundary.hpp"
#include <cassert>
#include <iostream>
int main(){
 using namespace sx;using namespace search_keyboard;Session s;
 s.keyboard_menu();assert(s.dropdown.options.size()==7);
 s.pick(0);s.pick(1);assert(s.search_keyboard_preferences_.layout==Layout::alphabetical);
 s.pick(1);s.pick(1);assert(s.search_keyboard_preferences_.shortcuts[0]==Shortcut::erase);
 s.pick(2);s.pick(2);assert(s.search_keyboard_preferences_.shortcuts[1]==Shortcut::shift);
 s.pick(4);s.pick(4);assert(s.search_keyboard_preferences_.shortcuts[3]==Shortcut::next_language);
 const auto custom=s.search_keyboard_preferences_;assert(load_settings(keyboard_files["profile/1/profile-settings.json"])==custom);
 s.pick(6);s.pick(0);assert(s.search_keyboard_preferences_==custom);
 s.keyboard_menu();s.pick(6);s.pick(1);assert(s.search_keyboard_preferences_==Preferences{});
 s.fail_save=true;s.pick(0);s.pick(1);assert(s.search_keyboard_preferences_==Preferences{}&&!s.notice.empty());s.fail_save=false;
 s.keyboard_menu();auto old=s.chosen;++s.profile_generation_;const auto saves=s.saves;old(0);assert(s.saves==saves);
 s.keyboard_menu();s.pick(0);old=s.chosen;++s.profile_generation_;old(1);assert(s.saves==saves);
 s.keyboard_menu();s.pick(0);s.pick(1);const auto first=keyboard_files["profile/1/profile-settings.json"];
 s.profile_dir_="profile/2";++s.profile_generation_;s.search_keyboard_preferences_=load_settings(json::object());assert(s.search_keyboard_preferences_==Preferences{});
 s.keyboard_menu();s.pick(4);s.pick(2);assert(s.search_keyboard_preferences_.shortcuts[3]==Shortcut::shift);
 assert(keyboard_files["profile/1/profile-settings.json"]==first);
 s.keyboard_menu();old=s.chosen;s.profile_ready_=false;const auto before=s.saves;old(0);assert(s.saves==before);
 std::cout<<"Keyboard settings: ABC and shortcut menus, private profile roundtrip, cancel/reset, failed-save rollback and stale profile guards passed\n";
}
