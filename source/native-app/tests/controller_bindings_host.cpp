#include "controller_bindings.hpp"
#include <cassert>
#include <iostream>
using hui::Action;
using hui::action_bit;
using namespace sx::controller;
static int cases = 0;
static hui::InputFrame frame(std::uint32_t pressed = 0, std::uint32_t held = 0,
                             std::uint32_t released = 0) {
  hui::InputFrame f;
  f.connected = true;
  f.pressed = pressed;
  f.held = held;
  f.released = released;
  return f;
}
int main() {
  const auto normal = defaults();
  assert(count(normal) == 0);
  ++cases;
  nlohmann::json j;
  save(j, normal);
  assert(load(j) == normal && j["controller_button_mappings"].empty());
  ++cases;
  auto b = normal;
  b[0] = Action::menu;
  b[1] = Action::north;
  b[4] = Action::count;
  save(j, b);
  assert(load(j) == b && count(b) == 3);
  ++cases;
  for (const auto &bad : {nlohmann::json(nullptr), nlohmann::json(42),
                          nlohmann::json::object(), nlohmann::json("bad")}) {
    assert(load(bad) == normal);
    ++cases;
  }
  j = {{"controller_button_mappings",
        nlohmann::json::array(
            {{{"button", "cross"}, {"action", "disabled"}},
             {{"button", "up"}, {"action", "menu"}},
             {{"button", "triangle"}, {"action", -1}},
             {{"button", "square"}, {"action", "unknown"}},
             {{"button", "triangle"}, {"action", "menu"}},
             {{"button", "triangle"}, {"action", "disabled"}}})}};
  auto loaded = load(j);
  assert(loaded[0] == Action::menu && count(loaded) == 1);
  ++cases;
  j["controller_button_mappings"] = nlohmann::json::array();
  for (int i = 0; i < 65; ++i)
    j["controller_button_mappings"].push_back(nullptr);
  j["controller_button_mappings"].push_back(
      {{"button", "triangle"}, {"action", "menu"}});
  assert(load(j) == normal);
  ++cases;
  for (const auto &button : buttons) {
    Mapper m;
    const auto bit = action_bit(button.action);
    auto f = m.update(frame(bit, bit), normal, true, 1);
    assert(f.pressed == bit && f.held == bit);
    f = m.update(frame(0, 0, bit), normal, true, 1);
    assert(f.released == bit && f.held == 0);
    ++cases;
  }
  Mapper swap;
  auto swapped = normal;
  swapped[0] = Action::west;
  swapped[1] = Action::north;
  auto f =
      swap.update(frame(action_bit(Action::north), action_bit(Action::north)),
                  swapped, true, 1);
  assert(f.is_pressed(Action::west) && !f.is_pressed(Action::north));
  ++cases;
  f = swap.update(frame(action_bit(Action::west),
                        action_bit(Action::north) | action_bit(Action::west)),
                  swapped, true, 1);
  assert(f.is_pressed(Action::north) && f.is_held(Action::west));
  ++cases;
  f = swap.update(frame(0, action_bit(Action::west), action_bit(Action::north)),
                  swapped, true, 1);
  assert(f.released == action_bit(Action::west) &&
         f.held == action_bit(Action::north));
  ++cases;
  Mapper duplicate;
  auto duplicate_b = normal;
  duplicate_b[0] = duplicate_b[1] = Action::menu;
  duplicate.update(frame(action_bit(Action::north), action_bit(Action::north)),
                   duplicate_b, true, 1);
  f = duplicate.update(
      frame(action_bit(Action::west),
            action_bit(Action::west) | action_bit(Action::north)),
      duplicate_b, true, 1);
  assert(!f.is_pressed(Action::menu) && f.is_held(Action::menu));
  ++cases;
  f = duplicate.update(
      frame(0, action_bit(Action::west), action_bit(Action::north)),
      duplicate_b, true, 1);
  assert(!(f.released & action_bit(Action::menu)) && f.is_held(Action::menu));
  ++cases;
  Mapper tap;
  f = tap.update(frame(action_bit(Action::north), 0, action_bit(Action::north)),
                 b, true, 1);
  assert(f.pressed == action_bit(Action::menu) &&
         f.released == action_bit(Action::menu) && !f.held);
  ++cases;
  Mapper guard;
  guard.update(frame(action_bit(Action::north), action_bit(Action::north)), b,
               true, 1);
  f = guard.update(frame(0, action_bit(Action::north)), b, false, 1);
  assert(!f.held && !f.pressed);
  ++cases;
  guard.update(frame(0, 0, action_bit(Action::north)), b, false, 1);
  f = guard.update(frame(action_bit(Action::north), action_bit(Action::north)),
                   b, false, 1);
  assert(f.is_pressed(Action::north) && !f.is_pressed(Action::menu));
  ++cases;
  f = guard.update(frame(0, action_bit(Action::north)), b, true, 2);
  assert(!f.held && !f.pressed);
  ++cases;
  guard.update(frame(0), b, true, 2);
  f = guard.update(
      frame(action_bit(Action::north), 0, action_bit(Action::north)), b, true,
      3);
  assert(!f.pressed);
  ++cases;
  Mapper disabled;
  auto off = normal;
  off.fill(Action::count);
  std::uint32_t all = 0;
  for (const auto &x : buttons)
    all |= action_bit(x.action);
  const auto fixed = action_bit(Action::confirm) | action_bit(Action::back) |
                     action_bit(Action::up);
  auto raw = frame(all | fixed, all | fixed);
  raw.nav = hui::Direction::up;
  raw.stick_x = .8f;
  raw.trigger_r = .75f;
  f = disabled.update(raw, off, true, 1);
  assert(f.pressed == fixed && f.held == fixed && f.nav == raw.nav &&
         f.stick_x == raw.stick_x && f.trigger_r == raw.trigger_r);
  ++cases;
  Mapper invalid;
  auto corrupt = normal;
  corrupt[0] = Action(250);
  f = invalid.update(frame(action_bit(Action::north)), corrupt, true, 1);
  assert(f.is_pressed(Action::north));
  ++cases;
  Mapper reconnect;
  reconnect.update(frame(action_bit(Action::north), action_bit(Action::north)),
                   b, true, 1);
  auto lost = frame(0, 0, action_bit(Action::north));
  lost.focus_lost = true;
  lost.connected = false;
  f = reconnect.update(lost, b, true, 1);
  assert(f.focus_lost && !f.connected && !f.held &&
         (f.released & action_bit(Action::menu)));
  ++cases;
  std::cout << "Controller mappings: " << cases << " cases passed\n";
}
