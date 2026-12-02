// Reference: homelessbrian/NuvioPlusIPTV
// 1335624c611f61bcb67cf7ca9b2152db7f96dd50. ESPN field/flow adaptations for the
// native PS5 app; see THIRD_PARTY.md. SPDX-License-Identifier: GPL-3.0-or-later
#include "sports_game.hpp"
#include <algorithm>
#include <functional>
namespace sx::sports {
namespace {
const json &array(const json &j, const char *k) {
  static const json empty = json::array();
  const auto &a = jobj(j, k);
  return a.is_array() ? a : empty;
}
void line(std::vector<GameLine> &rows, std::string a, std::string b = {}) {
  a = clean(a, 180);
  b = clean(b, 240);
  if (rows.size() < 160 && (!a.empty() || !b.empty()))
    rows.push_back({a, b});
}
bool number(const std::string &s) {
  return !s.empty() && s.size() <= 20 &&
         std::all_of(s.begin(), s.end(),
                     [](unsigned char c) { return c >= '0' && c <= '9'; });
}
std::string event_id(const Event &e) {
  if (e.provider != "ESPN" || !starts_with(e.id, e.league + ":"))
    return {};
  auto id = e.id.substr(e.league.size() + 1);
  return number(id) ? id : std::string();
}
bool path(const League *l) {
  return l && safe_id(l->path) && l->path.find('/') != std::string::npos;
}
std::string team(const json &j) {
  return clean(jstr(j, "displayName", jstr(j, "name", jstr(j, "abbreviation"))),
               80);
}
} // namespace
std::string summary_url(const Catalogue &c, const Event &e) {
  const auto *l = league(c, e.league);
  auto id = event_id(e);
  return path(l) && !id.empty()
             ? "https://site.api.espn.com/apis/site/v2/sports/" + l->path +
                   "/summary?event=" + id
             : "";
}
std::string standings_url(const Catalogue &c, const Event &e) {
  const auto *l = league(c, e.league);
  return path(l) && !event_id(e).empty()
             ? "https://site.api.espn.com/apis/v2/sports/" + l->path +
                   "/standings"
             : "";
}
Game parse_game(const std::string &raw, const Event &event, int64_t now) {
  Game g;
  g.id = event.id;
  g.fetched = now;
  if (raw.size() > 2u * 1024 * 1024) {
    g.error = "Game details exceeded the size limit.";
    return g;
  }
  const auto root = json::parse(raw, nullptr, false);
  if (!root.is_object()) {
    g.error = "Game details are unavailable.";
    return g;
  }
  const auto &header = jobj(root, "header");
  if (event_id(event).empty() || jstr(header, "id") != event_id(event)) {
    g.error = "The feed returned a different game.";
    return g;
  }
  for (const auto &competition : array(header, "competitions")) {
    g.state =
        clean(jstr(jobj(jobj(competition, "status"), "type"), "state"), 12);
    g.status =
        clean(jstr(jobj(jobj(competition, "status"), "type"), "shortDetail"));
    std::vector<std::string> scores;
    for (const auto &c : array(competition, "competitors")) {
      if (scores.size() == 8)
        break;
      const auto score = jstr(c, "score");
      if (!score.empty())
        scores.push_back(team(jobj(c, "team")) + " " + score);
    }
    g.score = join(scores, " · ");
    break;
  }
  std::set<std::string> seen;
  const auto events = [&](const json &rows, bool newest_first = false) {
    size_t visited = 0;
    for (size_t index = 0; index < rows.size(); ++index) {
      const auto &p = rows[newest_first ? index : rows.size() - 1 - index];
      if (++visited > 500 || g.sections[0].size() >= 160)
        break;
      auto text = jstr(p, "text", jstr(p, "shortText", jstr(p, "description")));
      if (text.empty())
        text = jstr(jobj(p, "type"), "text");
      text = clean(text, 240);
      if (text.empty())
        continue;
      auto at = jstr(jobj(p, "clock"), "displayValue", jstr(p, "clock"));
      const auto period = jstr(jobj(p, "period"), "number");
      if (!period.empty())
        at = "P" + period + " " + at;
      if (!seen.insert(at + "|" + text).second)
        continue;
      line(g.sections[0],
           at.empty() ? jstr(jobj(p, "type"), "text", "Event") : at, text);
    }
  };
  for (const char *k :
       {"plays", "keyEvents", "scoringPlays", "incidents", "commentary"})
    events(array(root, k), std::string(k) == "commentary");
  for (const auto &c : array(header, "competitions")) {
    events(array(c, "details"));
    break;
  }
  for (const auto &t : array(jobj(root, "boxscore"), "teams")) {
    if (g.sections[1].size() >= 120)
      break;
    const auto name = team(jobj(t, "team"));
    const auto stat = [&](const json &s) {
      line(g.sections[1],
           name + " · " +
               jstr(s, "label", jstr(s, "displayName", jstr(s, "name"))),
           jstr(s, "displayValue", jstr(s, "value")));
    };
    size_t n = 0;
    for (const auto &s : array(t, "statistics")) {
      if (++n > 100)
        break;
      if (jobj(s, "stats").is_array()) {
        for (const auto &v : array(s, "stats")) {
          if (g.sections[1].size() >= 120)
            break;
          stat(v);
        }
      } else
        stat(s);
    }
  }
  for (const auto &t : array(root, "rosters")) {
    if (g.sections[2].size() >= 120)
      break;
    const auto name = team(jobj(t, "team"));
    line(g.sections[2], name, jstr(t, "formation"));
    size_t n = 0;
    for (const auto &p : array(t, "roster")) {
      if (++n > 60)
        break;
      const auto athlete = team(jobj(p, "athlete"));
      if (athlete.empty())
        continue;
      line(g.sections[2], jstr(p, "jersey") + " " + athlete,
           jbool(p, "starter")
               ? "Starter"
               : jstr(jobj(p, "position"), "abbreviation", "Squad"));
    }
  }
  // Basketball and some other ESPN feeds publish participants in boxscore
  // stat groups instead of the football-style top-level rosters. A player can
  // appear in several groups; show that participant only once per team.
  if (g.sections[2].empty()) {
    size_t teams = 0;
    for (const auto &t : array(jobj(root, "boxscore"), "players")) {
      if (++teams > 8 || g.sections[2].size() >= 120)
        break;
      line(g.sections[2], team(jobj(t, "team")));
      std::set<std::string> participants;
      size_t groups = 0, visited = 0;
      for (const auto &group : array(t, "statistics")) {
        if (++groups > 16 || visited >= 60 || g.sections[2].size() >= 120)
          break;
        for (const auto &p : array(group, "athletes")) {
          if (++visited > 60 || g.sections[2].size() >= 120)
            break;
          const auto &athlete = jobj(p, "athlete");
          const auto name = team(athlete);
          if (name.empty() ||
              !participants.insert(jstr(athlete, "id", name)).second)
            continue;
          line(g.sections[2], jstr(athlete, "jersey") + " " + name,
               jbool(p, "starter")
                   ? "Starter"
                   : jstr(jobj(athlete, "position"), "abbreviation", "Squad"));
        }
      }
    }
  }
  size_t count = 0;
  for (const auto &t : array(root, "leaders")) {
    if (++count > 8)
      break;
    const auto name = team(jobj(t, "team"));
    size_t cats = 0;
    for (const auto &c : array(t, "leaders")) {
      if (++cats > 20)
        break;
      size_t players = 0;
      for (const auto &p : array(c, "leaders")) {
        if (++players > 3)
          break;
        line(g.sections[3],
             name + " · " + jstr(c, "displayName", jstr(c, "name")),
             team(jobj(p, "athlete")) + " · " + jstr(p, "displayValue"));
      }
    }
  }
  return g;
}
std::vector<GameLine> parse_standings(const std::string &raw) {
  std::vector<GameLine> out;
  if (raw.size() > 2u * 1024 * 1024)
    return out;
  const auto root = json::parse(raw, nullptr, false);
  if (!root.is_object())
    return out;
  size_t nodes = 0;
  std::function<void(const json &, int)> walk = [&](const json &node,
                                                    int depth) {
    if (depth > 5 || ++nodes > 256 || out.size() >= 160)
      return;
    const auto &entries = array(jobj(node, "standings"), "entries");
    if (!entries.empty()) {
      line(out, jstr(node, "name", "Standings"));
      for (const auto &e : entries) {
        if (out.size() >= 160)
          break;
        std::vector<std::string> values;
        size_t count = 0;
        for (const auto &s : array(e, "stats")) {
          if (++count > 60)
            break;
          const auto key = jstr(s, "name");
          if (key == "rank" || key == "points" || key == "wins" ||
              key == "losses" || key == "ties" || key == "gamesPlayed" ||
              key == "winPercent" || key == "pointDifferential")
            values.push_back(
                jstr(s, "abbreviation", jstr(s, "displayName", key)) + " " +
                jstr(s, "displayValue", jstr(s, "value")));
        }
        line(out,
             team(jobj(e, "team")).empty() ? team(jobj(e, "athlete"))
                                           : team(jobj(e, "team")),
             join(values, " · "));
      }
    }
    for (const auto &child : array(node, "children")) {
      if (nodes >= 256)
        break;
      walk(child, depth + 1);
    }
  };
  walk(root, 0);
  return out;
}
} // namespace sx::sports
