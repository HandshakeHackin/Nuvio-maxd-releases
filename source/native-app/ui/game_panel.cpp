// SPDX-License-Identifier: GPL-3.0-or-later
#include "game_panel.hpp"
#include "i18n.hpp"
#include <algorithm>
namespace sx {
void draw_game_panel(hui::gfx::DrawList &list, const Env &env,
                     const sports::GamePanel &p) {
  if (!p.open)
    return;
  using hui::gfx::Color;
  using hui::ui::text;
  const hui::gfx::Rect box{970, 48, 902, 982};
  list.shadow({box.x - 10, box.y + 16, box.w, box.h}, 30, 40,
              Color::rgb(0, 0.5f));
  list.bordered_rect(box, 28,
                     Color::rgb(0x101723, theme::high_contrast ? 1.0f : 0.95f),
                     2, theme::hairline);
  text(list, env.fonts.semibold, env.fonts.semibold.font->fit(p.title, 32, 830),
       1006, 105, 32, theme::ink);
  const auto score = p.hide_scores ? i18n::tr("Scores hidden") : p.game.score;
  text(list, env.fonts.semibold, env.fonts.semibold.font->fit(score, 26, 830),
       1006, 152, 26, theme::ink);
  const auto status = p.hide_scores
                          ? i18n::tr("Match details hidden to avoid spoilers.")
                          : p.game.status;
  text(list, env.fonts.regular, env.fonts.regular.font->fit(status, 22, 830),
       1006, 190, 22, theme::ink_2);
  float x = 1006;
  for (int n = 0; n < 5; ++n) {
    const auto name = i18n::tr(sports::game_tabs[n]);
    const float w = std::min(180.0f, env.fonts.semibold.measure(name, 21) + 22);
    if (n == p.tab)
      list.rounded_rect({x, 218, w, 40}, 10, theme::accent);
    text(list, env.fonts.semibold, name, x + 11, 246, 21,
         n == p.tab ? theme::ink : theme::ink_2);
    x += w + 6;
  }
  const auto &rows = p.game.sections[size_t(std::clamp(p.tab, 0, 4))];
  if (!p.hide_scores) {
    const auto page_rows = sports::game_page_rows(p.tab);
    const auto first =
        std::clamp(p.row, 0, std::max(0, int(rows.size()) - page_rows));
    for (int n = first; n < int(rows.size()) && n < first + page_rows; ++n) {
      const auto &r = rows[size_t(n)];
      const float y = 300 + float(n - first) * (p.tab == 0 ? 76 : 51);
      if ((n - first) % 2 == 0)
        list.rounded_rect({995, y - 24, 852, p.tab == 0 ? 72.0f : 48.0f}, 6,
                          Color::rgb(0xffffff, 0.035f));
      text(list, env.fonts.semibold,
           env.fonts.semibold.font->fit(r.label, 20, p.tab == 0 ? 150 : 390),
           1006, y, 20, theme::ink);
      if (p.tab == 0) {
        auto lines = env.fonts.regular.font->wrap(r.value, 20, 670);
        for (size_t i = 0; i < lines.size() && i < 2; ++i)
          text(list, env.fonts.regular,
               env.fonts.regular.font->fit(lines[i], 20, 670), 1170,
               y + float(i) * 25, 20, theme::ink_2);
      } else
        text(list, env.fonts.regular,
             env.fonts.regular.font->fit(i18n::tr(r.value.c_str()), 20, 420),
             1410, y, 20, theme::ink_2);
    }
    if (rows.empty())
      text(list, env.fonts.regular,
           i18n::tr(p.loading ? "Loading game details..."
                              : "No details available for this competition."),
           1006, 315, 23, theme::ink_2);
    if (rows.size() > size_t(page_rows))
      text(list, env.fonts.regular,
           std::to_string(first + 1) + "–" +
               std::to_string(std::min(first + page_rows, int(rows.size()))) +
               " / " + std::to_string(rows.size()),
           1006, 936, 20, theme::ink_3);
  }
  std::string note = p.notice;
  if (note.empty())
    note =
        p.tab == 4
            ? i18n::tr(
                  "Official standings may not include games still in progress.")
            : i18n::tr("Live details may be delayed. Coverage varies by "
                       "competition.");
  text(list, env.fonts.regular, env.fonts.regular.font->fit(note, 19, 830),
       1006, 973, 19, theme::ink_3);
  text(list, env.fonts.regular,
       i18n::tr("Left/Right: tabs · Up/Down: scroll · Circle: close"), 1006,
       1006, 20, theme::ink_2);
}
} // namespace sx
