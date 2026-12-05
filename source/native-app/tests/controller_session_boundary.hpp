// Boundaries only: session_controls.cpp is compiled unchanged except its
// include.
#pragma once
#include "chrome.hpp"
#include "controller_bindings.hpp"
#include "i18n.hpp"
#include "remote_bindings.hpp"
#include <functional>
#include <map>
namespace sx {
using json = nlohmann::json;
inline std::map<std::string, json> control_files;
inline bool load_json(const std::string &path, json &out) {
  auto i = control_files.find(path);
  if (i == control_files.end())
    return false;
  out = i->second;
  return true;
}
struct Session {
  bool profile_ready_ = true, pin_open = false, sign_in_open = false,
       dropdown_open = false, search_keyboard_open = false,
       release_notes_open = false, typing = false, fail_save = false;
  unsigned profile_generation_ = 1;
  int saves = 0, refreshes = 0;
  std::string profile_dir_ = "profile/1";
  controller::Bindings controller_bindings_ = controller::defaults();
  controller::Mapper controller_mapper_;
  ControlHints controller_hints_;
  struct {
    std::string title, message;
    std::vector<std::string> options;
    int selected = 0;
    bool wide = false;
  } dropdown;
  std::function<void(int)> chosen;
  std::vector<std::string> messages;
  std::string clock = "21:45";
  std::vector<RemoteBinding> frame_remote_bindings;
  std::function<void()> frame_update;
  const auto &remote_bindings() const { return frame_remote_bindings; }
  bool remote_learning() const { return false; }
  void remote_receive(const RemoteButton &) {}
  void media_transport(int, int) {}
  void poll_presentation_timing() {}
  void update(float, int) {
    auto fn = std::move(frame_update);
    frame_update = nullptr;
    if (fn)
      fn();
  }
  bool system_typing() const { return typing; }
  hui::InputFrame controller_input(const hui::InputFrame &);
  bool controller_save(const controller::Bindings &);
  void controller_menu();
  void save_profile_settings() {
    ++saves;
    if (!fail_save) {
      auto &j = control_files[profile_dir_ + "/profile-settings.json"];
      controller::save(j, controller_bindings_);
    }
  }
  void refresh_settings() { ++refreshes; }
  void say(const std::string &s, double = 4, bool = false) {
    messages.push_back(s);
  }
  void open_dropdown(const std::string &title,
                     const std::vector<std::string> &options, int selected,
                     std::function<void(int)> fn) {
    dropdown = {title, "", options, selected};
    chosen = std::move(fn);
    dropdown_open = true;
  }
  void pick(int choice) {
    auto fn = chosen;
    dropdown_open = false;
    chosen = nullptr;
    if (fn)
      fn(choice);
  }
};
} // namespace sx
