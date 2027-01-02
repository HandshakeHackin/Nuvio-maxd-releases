// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "usenet_data.hpp"
#include <memory>
namespace usenet {
class Runtime {
public:
  Runtime(std::vector<Provider>);
  ~Runtime();
  Playback prepare(const std::string &, int file, int season, int episode,
                   const std::atomic<bool> *);
  void cancel();
  static void check_provider(const Provider &, const std::atomic<bool> *);

private:
  struct State;
  std::unique_ptr<State> state_;
};
} // namespace usenet
