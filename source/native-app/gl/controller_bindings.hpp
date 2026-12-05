// App-local controller remapping. The toolkit's pinned input code stays intact.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "core/input.hpp"
#include "json.hpp"
#include <array>
#include <string>
#include <string_view>

namespace sx::controller {
using hui::Action;
struct Button {
  const char *id;
  const char *label;
  Action action;
};
inline constexpr Button buttons[] = {{"triangle", "Triangle", Action::north},
                                     {"square", "Square", Action::west},
                                     {"options", "Options", Action::menu},
                                     {"touchpad", "Touchpad", Action::touch},
                                     {"l1", "L1", Action::page_prev},
                                     {"r1", "R1", Action::page_next},
                                     {"l2", "L2", Action::jump_prev},
                                     {"r2", "R2", Action::jump_next},
                                     {"l3", "L3", Action::l3},
                                     {"r3", "R3", Action::r3}};
inline constexpr Button actions[] = {
    {"north", "Triangle action (Search / Audio)", Action::north},
    {"west", "Square action", Action::west},
    {"menu", "Options action", Action::menu},
    {"touch", "Touchpad action (Play / Pause)", Action::touch},
    {"page_prev", "L1 action (Previous / Seek back)", Action::page_prev},
    {"page_next", "R1 action (Next / Seek forward)", Action::page_next},
    {"jump_prev", "L2 action (Subtitle delay -)", Action::jump_prev},
    {"jump_next", "R2 action (Subtitle delay +)", Action::jump_next},
    {"l3", "L3 action", Action::l3},
    {"r3", "R3 action", Action::r3},
    {"confirm", "Select / Play / Pause", Action::confirm},
    {"back", "Back", Action::back},
    {"disabled", "Do nothing", Action::count}};
using Bindings = std::array<Action, std::size(buttons)>;
inline Bindings defaults() {
  Bindings b{};
  for (size_t i = 0; i < b.size(); ++i)
    b[i] = buttons[i].action;
  return b;
}
inline bool valid(Action a) {
  for (const auto &x : actions)
    if (x.action == a)
      return true;
  return false;
}
inline const char *label(Action a) {
  for (const auto &x : actions)
    if (x.action == a)
      return x.label;
  return "Default action";
}
inline int count(const Bindings &b) {
  int n = 0;
  for (size_t i = 0; i < b.size(); ++i)
    n += b[i] != buttons[i].action;
  return n;
}
inline Bindings load(const nlohmann::json &j) {
  auto b = defaults();
  std::array<bool, std::size(buttons)> seen{};
  auto a = j.find("controller_button_mappings");
  if (a == j.end() || !a->is_array())
    return b;
  size_t checked = 0;
  for (const auto &entry : *a) {
    if (++checked > 64)
      break;
    if (!entry.is_object())
      continue;
    auto key = entry.find("button"), action = entry.find("action");
    if (key == entry.end() || action == entry.end() || !key->is_string() ||
        !action->is_string())
      continue;
    const auto &k = key->get_ref<const std::string &>();
    const auto &v = action->get_ref<const std::string &>();
    if (k.size() > 16 || v.size() > 16)
      continue;
    for (size_t i = 0; i < b.size(); ++i)
      if (k == buttons[i].id && !seen[i])
        for (const auto &target : actions)
          if (v == target.id) {
            b[i] = target.action;
            seen[i] = true;
            break;
          }
  }
  return b;
}
inline void save(nlohmann::json &j, const Bindings &b) {
  auto a = nlohmann::json::array();
  for (size_t i = 0; i < b.size(); ++i)
    if (b[i] != buttons[i].action)
      for (const auto &target : actions)
        if (b[i] == target.action) {
          a.push_back({{"button", buttons[i].id}, {"action", target.id}});
          break;
        }
  j["controller_button_mappings"] = std::move(a);
}

class Mapper {
  Bindings bindings_ = defaults();
  bool active_ = false, initialized_ = false;
  unsigned epoch_ = 0;
  std::uint32_t blocked_ = 0;
  std::uint32_t previous_ = 0;
  static std::uint32_t source_mask() {
    std::uint32_t mask = 0;
    for (const auto &b : buttons)
      mask |= hui::action_bit(b.action);
    return mask;
  }

public:
  hui::InputFrame update(const hui::InputFrame &raw, const Bindings &b,
                         bool active, unsigned epoch) {
    constexpr auto bit = hui::action_bit;
    const auto mask = source_mask();
    const bool changed = initialized_ && (b != bindings_ || active != active_ ||
                                          epoch != epoch_);
    if (changed)
      blocked_ |= raw.held & mask;
    initialized_ = true;
    bindings_ = b;
    active_ = active;
    epoch_ = epoch;
    const auto suppress = blocked_ | (changed ? raw.pressed & mask : 0);
    blocked_ &= raw.held;
    auto out = raw;
    const auto target_for = [&](size_t i) {
      return active && valid(b[i]) ? b[i] : buttons[i].action;
    };
    // Unique targets preserve every buffered edge, including release/repress
    // within one frame. Only aliases sharing a target need held-state folding.
    std::uint32_t seen = ((1u << unsigned(Action::count)) - 1) & ~mask,
                  duplicates = 0;
    for (size_t i = 0; i < b.size(); ++i) {
      const auto target = target_for(i);
      if (target == Action::count)
        continue;
      const auto target_bit = bit(target);
      duplicates |= seen & target_bit;
      seen |= target_bit;
    }
    const auto unique = seen & ~duplicates;
    const auto map = [&](std::uint32_t value) {
      std::uint32_t result = value & ~mask;
      for (size_t i = 0; i < b.size(); ++i)
        if ((value & ~suppress & bit(buttons[i].action)) != 0) {
          const auto target = target_for(i);
          if (target != Action::count)
            result |= bit(target);
        }
      return result;
    };
    out.held = map(raw.held);
    out.pressed =
        (map(raw.pressed) & (unique | ~previous_)) | (raw.pressed & ~mask);
    out.released = (map(raw.released) & (unique | ~out.held)) |
                   (raw.released & ~mask) | (previous_ & ~out.held);
    previous_ = out.held;
    return out;
  }
};
} // namespace sx::controller
