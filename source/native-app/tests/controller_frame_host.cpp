// Compile the production main-loop input block, with platform boundaries only.
#include "controller_frame_merge.hpp"
#include "controller_session_boundary.hpp"
#include "media_remote.hpp"
#include <algorithm>
#include <array>
#include <iostream>
using hui::Action;
struct Loop {
  sx::Session session;
  struct {
    std::vector<hui::PadSample> batch;
    size_t read(std::span<hui::PadSample> out) {
      std::copy(batch.begin(), batch.end(), out.begin());
      return batch.size();
    }
  } pad;
  struct {
    sx::RemoteFrame queued;
    void configure(const std::vector<sx::RemoteBinding> &) {}
    sx::RemoteFrame poll(std::uint64_t, bool) { return queued; }
  } media_remote;
  struct {
    hui::InputFrame received;
    int cursor() { return 0; }
    void update(const hui::InputFrame &frame, float) { received = frame; }
  } shell;
  struct {
    std::string clock;
  } env;
  hui::InputTracker tracker, remote_tracker;
  hui::PadSample samples[64];
  std::uint64_t now = 0;
  float dt = 1.f / 60;
  void buttons(std::uint32_t bits) {
    hui::PadSample p;
    p.connected = true;
    p.buttons = bits;
    pad.batch = {p};
  }
  void frame() {
    using hui::InputFrame;
    using hui::PadSample;
    now += 16667;
#include "controller_main_frame.hpp"
  }
};
int main() {
  using namespace hui::pad_bits;
  using hui::action_bit;
  Loop profile;
  profile.session.controller_bindings_[1] = Action::north;
  profile.buttons(0);
  profile.frame();
  profile.buttons(kSquare);
  profile.session.frame_update = [&] {
    ++profile.session.profile_generation_;
    profile.session.profile_dir_ = "profile/2";
    profile.session.controller_bindings_[1] = Action::menu;
  };
  profile.frame();
  assert(profile.shell.received.pressed == 0 &&
         "old-profile mapping reached the new profile");
  profile.buttons(0);
  profile.frame();
  profile.buttons(kSquare);
  profile.frame();
  assert(profile.shell.received.is_pressed(Action::menu) &&
         !profile.shell.received.is_pressed(Action::north));

  Loop scope;
  scope.session.controller_bindings_[1] = Action::north;
  scope.buttons(0);
  scope.frame();
  scope.buttons(kSquare);
  scope.session.frame_update = [&] { scope.session.dropdown_open = true; };
  scope.frame();
  assert(!scope.shell.received.is_pressed(Action::north) &&
         !scope.session.controller_hints_.active);

  Loop remote;
  remote.session.controller_bindings_[1] = Action::north;
  remote.buttons(0);
  remote.frame();
  remote.buttons(kSquare);
  remote.media_remote.queued.pad.connected = true;
  remote.media_remote.queued.pad.buttons = kSquare;
  remote.frame();
  assert(remote.shell.received.is_pressed(Action::north) &&
         remote.shell.received.is_pressed(Action::west));

  Loop taps;
  taps.buttons(kCross);
  taps.frame();
  auto release = taps.pad.batch.front();
  release.buttons = 0;
  taps.pad.batch = {release, taps.pad.batch.front()};
  taps.frame();
  assert(taps.shell.received.is_pressed(Action::confirm));
  std::cout << "Controller frame integration: post-update profile/scope "
               "guards, buffered taps and independent remotes passed\n";
}
