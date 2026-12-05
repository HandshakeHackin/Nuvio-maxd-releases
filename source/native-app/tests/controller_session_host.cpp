#include "controller_session_boundary.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
using hui::Action;
using hui::action_bit;
static hui::InputFrame press(Action a) {
  hui::InputFrame f;
  f.pressed = f.held = action_bit(a);
  return f;
}
int main(int argc, char **argv) {
  using namespace sx;
  using B = hui::ui::Button;
  Session s;
  s.controller_menu();
  assert(s.dropdown.options.size() == 11);
  s.pick(1);
  assert(s.dropdown.options.size() == 14);
  s.pick(1);
  assert(s.controller_bindings_[1] == Action::north && s.saves == 1 &&
         s.dropdown_open);
  assert(controller::load(control_files["profile/1/profile-settings.json"]) ==
         s.controller_bindings_);
  s.dropdown_open = false;
  auto f = s.controller_input(press(Action::west));
  assert(f.is_pressed(Action::north) && !f.is_pressed(Action::west));
  s.controller_input({});
  s.controller_bindings_[0] = Action::menu;
  s.controller_input({});
  assert(s.controller_hints_.active &&
         s.controller_hints_.buttons[size_t(B::triangle)] == B::square);
  assert(s.controller_hints_.buttons[size_t(B::cross)] == B::cross &&
         s.controller_hints_.buttons[size_t(B::circle)] == B::circle);
  for (bool *flag :
       {&s.pin_open, &s.sign_in_open, &s.dropdown_open, &s.search_keyboard_open,
        &s.release_notes_open, &s.typing}) {
    *flag = true;
    s.controller_input({});
    f = s.controller_input(press(Action::west));
    assert(f.is_pressed(Action::west) && !s.controller_hints_.active);
    *flag = false;
    s.controller_input({});
    s.controller_input({});
  }
  s.controller_menu();
  s.pick(10);
  s.pick(0);
  assert(controller::count(s.controller_bindings_) == 2);
  s.controller_menu();
  s.pick(10);
  s.pick(1);
  assert(s.controller_bindings_ == controller::defaults());
  s.controller_menu();
  s.pick(0);
  s.pick(3);
  assert(s.controller_bindings_[0] == Action::menu);
  const auto before = s.controller_bindings_;
  s.fail_save = true;
  s.controller_menu();
  s.pick(0);
  s.pick(2);
  assert(s.controller_bindings_ == before && !s.messages.empty());
  s.controller_menu();
  s.pick(10);
  s.pick(1);
  assert(s.controller_bindings_ == before);
  s.fail_save = false;
  s.controller_menu();
  s.pick(0);
  ++s.profile_generation_;
  const int saves = s.saves;
  s.pick(2);
  assert(s.saves == saves && s.controller_bindings_ == before);
  s.controller_menu();
  s.pick(10);
  ++s.profile_generation_;
  s.pick(1);
  assert(s.saves == saves);
  s.controller_menu();
  ++s.profile_generation_;
  s.pick(0);
  assert(!s.dropdown_open);
  s.profile_dir_ = "profile/2";
  s.controller_bindings_ = controller::load(json::object());
  assert(s.controller_bindings_ == controller::defaults());
  assert(controller::load(control_files["profile/1/profile-settings.json"]) ==
         before);
  s.profile_ready_ = false;
  s.controller_menu();
  s.pick(0);
  assert(!s.dropdown_open && s.saves == saves);
  s.dropdown_open = false;
  s.controller_bindings_[0] = Action::menu;
  s.controller_input({});
  f = s.controller_input(press(Action::north));
  assert(f.is_pressed(Action::north) && !s.controller_hints_.active);
  if (argc == 2) {
    json scenes = json::object();
    for (const auto &locale : i18n::locales()) {
      i18n::set_language(locale.code);
      Session preview;
      const std::string prefix = std::string(locale.code) + "-";
      const auto snapshot = [&](const char *mode) {
        scenes[prefix + mode] = {{"title", preview.dropdown.title},
                                 {"message", preview.dropdown.message},
                                 {"options", preview.dropdown.options},
                                 {"selected", preview.dropdown.selected},
                                 {"wide", preview.dropdown.wide}};
      };
      preview.controller_menu();
      snapshot("controller-mapping");
      preview.pick(1);
      snapshot("controller-actions");
    }
    std::ofstream(argv[1]) << scenes.dump(2) << '\n';
  }
  std::cout << "Controller production Session: menu assign/reset/cancel, "
               "profile persistence/isolation, stale callbacks, save/reset "
               "rollback, six standard-input scopes and mapped glyphs passed\n";
}
