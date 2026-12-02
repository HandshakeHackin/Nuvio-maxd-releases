// Native live-game details. Inspired by NuvioPlusIPTV's Game panel.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "sports_hub.hpp"
#include <array>
namespace sx::sports {
struct GameLine {
  std::string label, value;
};
struct Game {
  std::string id, state, status, score, error;
  std::array<std::vector<GameLine>, 5> sections;
  int64_t fetched = 0;
  bool standings_refreshed = false;
};
struct GamePanel {
  bool open = false, loading = false, hide_scores = false;
  std::string title, notice;
  Game game;
  int tab = 0, row = 0;
};
inline constexpr const char *game_tabs[] = {"Events", "Stats", "Line-ups",
                                            "Top Players", "Table"};
inline int game_page_rows(int tab) { return tab == 0 ? 8 : 12; }
std::string summary_url(const Catalogue &, const Event &);
std::string standings_url(const Catalogue &, const Event &);
Game parse_game(const std::string &, const Event &, int64_t now);
std::vector<GameLine> parse_standings(const std::string &);
} // namespace sx::sports
