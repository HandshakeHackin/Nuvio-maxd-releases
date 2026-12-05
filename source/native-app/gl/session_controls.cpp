// Profile-local controller mappings; no operating-system remapping.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.hpp"

namespace sx {
hui::InputFrame Session::controller_input(const hui::InputFrame &input) {
  const bool active = profile_ready_ && !pin_open && !sign_in_open &&
                      !dropdown_open && !search_keyboard_open &&
                      !release_notes_open && !system_typing();
  using B = hui::ui::Button;
  constexpr B glyphs[] = {B::triangle,   B::square,     B::options, B::touchpad,
                          B::l1,         B::r1,         B::l2,      B::r2,
                          B::left_stick, B::right_stick};
  controller_hints_.active =
      active && controller::count(controller_bindings_) > 0;
  for (size_t i = 0; i < controller_hints_.buttons.size(); ++i)
    controller_hints_.buttons[i] = B(i);
  if (controller_hints_.active)
    for (size_t target = 0; target < controller_bindings_.size(); ++target) {
      auto &glyph = controller_hints_.buttons[size_t(glyphs[target])];
      glyph = B::none;
      if (controller_bindings_[target] == controller::buttons[target].action)
        glyph = glyphs[target];
      else
        for (size_t source = 0; source < controller_bindings_.size(); ++source)
          if (controller_bindings_[source] ==
              controller::buttons[target].action) {
            glyph = glyphs[source];
            break;
          }
    }
  return controller_mapper_.update(input, controller_bindings_, active,
                                   profile_generation_);
}

bool Session::controller_save(const controller::Bindings &before) {
  save_profile_settings();
  json stored;
  if (!profile_ready_ ||
      !load_json(profile_dir_ + "/profile-settings.json", stored) ||
      controller::load(stored) != controller_bindings_) {
    controller_bindings_ = before;
    refresh_settings();
    say(i18n::tr(
            "Could not save controller mappings. Previous controls restored."),
        8, true);
    return false;
  }
  refresh_settings();
  return true;
}

void Session::controller_menu() {
  std::vector<std::string> options;
  for (size_t i = 0; i < controller_bindings_.size(); ++i) {
    const auto action = controller_bindings_[i];
    options.push_back(std::string(i18n::tr(controller::buttons[i].label)) +
                      " → " +
                      i18n::tr(action == controller::buttons[i].action
                                   ? "Default action"
                                   : controller::label(action)));
  }
  options.push_back(i18n::tr("Reset controller mappings"));
  const auto generation = profile_generation_;
  open_dropdown(
      i18n::tr("Controller button mapping"), options, 0,
      [this, generation](int choice) {
        if (generation != profile_generation_ || !profile_ready_)
          return;
        if (choice == int(controller_bindings_.size())) {
          open_dropdown(
              i18n::tr("Reset controller mappings?"),
              {i18n::tr("Cancel"), i18n::tr("Reset")}, 0,
              [this, generation](int pick) {
                if (pick != 1 || generation != profile_generation_ ||
                    !profile_ready_)
                  return;
                const auto before = controller_bindings_;
                controller_bindings_ = controller::defaults();
                if (controller_save(before))
                  say(i18n::tr("Default controller controls restored"));
              });
          return;
        }
        if (choice < 0 || choice >= int(controller_bindings_.size()))
          return;
        std::vector<std::string> actions = {i18n::tr("Default action")};
        int selected = 0;
        for (const auto &target : controller::actions) {
          actions.emplace_back(i18n::tr(target.label));
          if (controller_bindings_[choice] !=
                  controller::buttons[choice].action &&
              controller_bindings_[choice] == target.action)
            selected = int(actions.size()) - 1;
        }
        open_dropdown(i18n::tr(controller::buttons[choice].label), actions,
                      selected, [this, generation, choice](int pick) {
                        if (generation != profile_generation_ ||
                            !profile_ready_ || pick < 0 ||
                            pick > int(std::size(controller::actions)))
                          return;
                        const auto before = controller_bindings_;
                        controller_bindings_[choice] =
                            pick == 0 ? controller::buttons[choice].action
                                      : controller::actions[pick - 1].action;
                        if (controller_save(before))
                          controller_menu();
                      });
        dropdown.wide = true;
        dropdown.message =
            i18n::tr("Choose the default button action to use here. Actions "
                     "follow the current screen: Triangle opens Search while "
                     "browsing and changes audio during playback. Select, Back "
                     "and navigation keep their normal buttons.");
      });
  dropdown.wide = true;
  dropdown.message = i18n::tr(
      "Choose a controller button to change. For example, assign Square to the "
      "Triangle action to open Search with Square. Mappings are saved for this "
      "profile. Remote buttons have their own settings.");
}
} // namespace sx
