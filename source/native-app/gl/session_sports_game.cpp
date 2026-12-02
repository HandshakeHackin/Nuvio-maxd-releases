// SPDX-License-Identifier: GPL-3.0-or-later
#include "../ui/i18n.hpp"
#include "feature_http.h"
#include "session.hpp"
#include <algorithm>
namespace sx {
void Session::sports_game_reset() {
  if (sports_game_cancel_)
    *sports_game_cancel_ = true;
  ++sports_game_request_;
  sports_game_loading_ = false;
  game_panel = {};
  sports_current_game_.reset();
  sports_panel_event_.reset();
  sports_game_cache_.clear();
  sports_table_cache_.clear();
}
void Session::sports_game_open(const sports::Event &event) {
  if (!profile_ready_ || !sports_visible || multiview_active)
    return;
  if (watching &&
      (!sports_current_game_ || sports_current_game_->id != event.id))
    return;
  if (sports_game_cancel_)
    *sports_game_cancel_ = true;
  ++sports_game_request_;
  sports_game_loading_ = false;
  sports_panel_event_ = event;
  sports_game_watch_generation_ = w_gen_;
  game_panel = {};
  game_panel.open = true;
  game_panel.title = event.title;
  game_panel.hide_scores = sports_prefs_.hide_scores;
  const auto i = sports_game_cache_.find(event.id);
  if (i != sports_game_cache_.end())
    game_panel.game = i->second;
  if (watching)
    playing.menu = false;
  sports_game_tick();
}
void Session::sports_game_tick() {
  if (!game_panel.open || !sports_panel_event_)
    return;
  if (!profile_ready_ || !sports_visible ||
      sports_game_watch_generation_ != w_gen_) {
    if (sports_game_cancel_)
      *sports_game_cancel_ = true;
    ++sports_game_request_;
    game_panel.open = false;
    sports_game_loading_ = false;
    return;
  }
  game_panel.hide_scores = sports_prefs_.hide_scores;
  if (game_panel.hide_scores || sports_game_loading_)
    return;
  const auto event = *sports_panel_event_;
  const auto now = now_epoch_ms() / 1000;
  const auto state =
      game_panel.game.state.empty() ? event.state : game_panel.game.state;
  if (game_panel.game.fetched &&
      now - game_panel.game.fetched < (state == "in" ? 30 : 300))
    return;
  const auto url = sports::summary_url(sports_catalogue_, event);
  if (url.empty()) {
    game_panel.notice =
        i18n::tr("Live game details are not available for this competition.");
    return;
  }
  const auto profile = profile_generation_, generation = sports_generation_,
             request = ++sports_game_request_;
  const auto cancel = std::make_shared<std::atomic<bool>>(false);
  sports_game_cancel_ = cancel;
  sports_game_loading_ = game_panel.loading = true;
  game_panel.notice.clear();
  const auto table_url = sports::standings_url(sports_catalogue_, event);
  std::vector<sports::GameLine> table;
  bool refresh_table = true;
  if (const auto t = sports_table_cache_.find(event.league);
      t != sports_table_cache_.end()) {
    table = t->second.second;
    refresh_table = now - t->second.first >= 600;
  }
  bg<sports::Game>(
      [url, table_url, event, now, cancel, table, refresh_table] {
        feature_http::Query q;
        q.url = url;
        q.limit = 2u << 20;
        q.timeout_ms = 12000;
        const auto r = feature_http::perform(q, cancel.get());
        if (!r.ok()) {
          sports::Game g;
          g.id = event.id;
          g.fetched = now;
          g.error = "Game details could not be refreshed.";
          return g;
        }
        auto g = sports::parse_game(r.body, event, now);
        g.sections[4] = table;
        if (refresh_table && !table_url.empty() && !cancel->load()) {
          q.url = table_url;
          const auto standings = feature_http::perform(q, cancel.get());
          if (standings.ok()) {
            auto rows = sports::parse_standings(standings.body);
            if (!rows.empty()) {
              g.sections[4] = std::move(rows);
              g.standings_refreshed = true;
            }
          }
        }
        return g;
      },
      [this, profile, generation, request, cancel, event, refresh_table,
       now](sports::Game &g) {
        if (profile != profile_generation_ ||
            generation != sports_generation_ ||
            request != sports_game_request_ || cancel->load() ||
            !game_panel.open)
          return;
        sports_game_loading_ = game_panel.loading = false;
        if (!g.error.empty()) {
          game_panel.notice = i18n::tr("Game details could not be refreshed.");
          const auto old = sports_game_cache_.find(event.id);
          if (old != sports_game_cache_.end()) {
            const auto fetched = g.fetched;
            g = old->second;
            g.fetched = fetched;
            g.standings_refreshed = false;
          }
        }
        if (refresh_table && g.standings_refreshed && !g.sections[4].empty())
          sports_table_cache_[event.league] = {now, g.sections[4]};
        sports_game_cache_[event.id] = g;
        game_panel.game = g;
        while (sports_game_cache_.size() > 16)
          sports_game_cache_.erase(sports_game_cache_.begin());
        while (sports_table_cache_.size() > 8)
          sports_table_cache_.erase(sports_table_cache_.begin());
      });
}
void Session::sports_game_input(const hui::InputFrame &in) {
  if (!game_panel.open)
    return;
  using hui::Action;
  using hui::Direction;
  if (in.is_pressed(Action::back) || in.is_pressed(Action::r3) ||
      in.is_pressed(Action::menu)) {
    game_panel.open = false;
    if (sports_game_cancel_)
      *sports_game_cancel_ = true;
    ++sports_game_request_;
    sports_game_loading_ = false;
    return;
  }
  if (in.nav == Direction::left || in.nav == Direction::right) {
    game_panel.tab =
        (game_panel.tab + (in.nav == Direction::right ? 1 : 4)) % 5;
    game_panel.row = 0;
  }
  const auto count =
      int(game_panel.game.sections[size_t(game_panel.tab)].size());
  const auto page_rows = sports::game_page_rows(game_panel.tab);
  if (in.nav == Direction::up)
    --game_panel.row;
  else if (in.nav == Direction::down)
    ++game_panel.row;
  if (in.is_pressed(Action::page_prev))
    game_panel.row -= page_rows;
  if (in.is_pressed(Action::page_next))
    game_panel.row += page_rows;
  game_panel.row =
      std::clamp(game_panel.row, 0, std::max(0, count - page_rows));
}
} // namespace sx
