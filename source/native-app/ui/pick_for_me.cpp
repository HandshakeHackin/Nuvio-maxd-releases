// SPDX-License-Identifier: GPL-3.0-or-later
#include "pick_for_me.hpp"
#include "i18n.hpp"
#include <algorithm>
namespace sx {
using hui::gfx::Color;
using hui::gfx::Rect;
using hui::ui::text;
void PickForMe::update(const hui::InputFrame &input, float dt) {
  tick(dt);
  if (rail_input(input))
    return;
  if (input.nav == hui::Direction::left || input.is_pressed(hui::Action::back))
    to_rail();
  else if (input.nav == hui::Direction::up) {
    if (cursor_ == 0 && env_.top_navigation && *env_.top_navigation)
      to_rail();
    else
      cursor_ = std::max(0, cursor_ - 1);
  } else if (input.nav == hui::Direction::down)
    cursor_ = std::min(7, cursor_ + 1);
}
void PickForMe::draw(hui::gfx::DrawList &list,
                     hui::gfx::BackdropSpec &backdrop) const {
  auto wrap = [](const auto &font, const std::string &value, float size,
                 float width, size_t cap) {
    auto lines = font.font->wrap(value, size, width);
    if (lines.size() > cap) {
      lines.resize(cap);
      lines.back() = font.font->fit(lines.back() + " …", size, width);
    }
    for (auto &line : lines)
      line = font.font->fit(line, size, width);
    return lines;
  };
  apply_page_backdrop(backdrop, clock_);
  rail_.draw(list, env_, age_);
  draw_topbar(list, env_, false, age_);
  const float x = theme::kRailWidth + 58;
  text(list, env_.fonts.semibold, i18n::tr("Pick for Me"), x, 139, 48,
       theme::ink);
  text(list, env_.fonts.regular,
       i18n::tr("Not sure what to watch? Let Max'd choose a movie."), x, 184,
       25, theme::ink_2);
  for (int n = 0; n < 8; ++n) {
    Rect r{x, 220.0f + n * 80.0f, 540, 70};
    const bool focus = !rail_focused() && cursor_ == n;
    auto color = n == 5 ? theme::accent : theme::surface;
    list.bordered_rect(r, 16, color, focus ? 3 : 1,
                       focus ? theme::ink : theme::ink_3.with_alpha(.2f));
    if (n < 5 && content_ && n < int(content_->filters.size())) {
      text(list, env_.fonts.regular,
           env_.fonts.regular.font->fit(content_->filters[n].label, 19, 495),
           r.x + 22, r.y + 24, 19, theme::ink_2);
      text(list, env_.fonts.semibold,
           env_.fonts.semibold.font->fit(content_->filters[n].value, 24, 495),
           r.x + 22, r.y + 53, 24, theme::ink);
    } else {
      const char *label =
          n == 5   ? (content_ && content_->busy       ? "Cancel search"
                      : content_ && content_->has_pick ? "Pick again"
                                                       : "Pick a movie")
          : n == 6 ? "View movie"
                   : "Reset filters";
      text(list, env_.fonts.semibold, i18n::tr(label), r.x + 22, r.y + 44, 26,
           n == 6 && (!content_ || !content_->has_pick || content_->busy)
               ? theme::ink_3
               : theme::ink);
    }
  }
  const float right = x + 580;
  Rect panel{right, 220, theme::kScreenW - right - 65, 630};
  list.rounded_rect(panel, 24, theme::surface);
  if (content_ && content_->has_pick) {
    const auto &m = content_->movie;
    const Rect poster{right + 28, 253, 246, 369};
    if (m.poster)
      list.image(m.poster, poster, hui::gfx::kFullUv, theme::ink);
    else
      list.rounded_rect(poster, 14, theme::accent_deep);
    const float tx = right + 305, width = panel.w - 335;
    text(list, env_.fonts.regular, i18n::tr("Your movie pick"), tx, 272, 22,
         theme::ink_2);
    auto lines = wrap(env_.fonts.semibold, m.name, 36, width, 3);
    float y = 321;
    for (const auto &line : lines) {
      text(list, env_.fonts.semibold, line, tx, y, 36, theme::ink);
      y += 44;
    }
    text(list, env_.fonts.regular,
         m.year + (m.imdb.empty() ? "" : "   ·   " + m.imdb) +
             (m.certification.empty() ? "" : "   ·   " + m.certification),
         tx, y + 12, 22, theme::ink_2);
    y += 57;
    for (const auto &line :
         wrap(env_.fonts.regular, m.synopsis, 23, width, 7)) {
      text(list, env_.fonts.regular, line, tx, y, 23, theme::ink_2);
      y += 31;
    }
  } else {
    const float cx = panel.cx(), cy = 455;
    list.bordered_rect({cx - 58, cy - 58, 116, 116}, 24, theme::accent_deep, 3,
                       theme::accent);
    for (auto p :
         {std::pair{-25.f, -25.f}, std::pair{25.f, -25.f}, std::pair{0.f, 0.f},
          std::pair{-25.f, 25.f}, std::pair{25.f, 25.f}})
      list.circle(cx + p.first, cy + p.second, 7, theme::ink);
    text(list, env_.fonts.semibold,
         i18n::tr(content_ && content_->busy ? "Finding your next movie..."
                                             : "Leave the decision to Max'd."),
         cx, 575, 30, theme::ink, hui::gfx::Align::center);
  }
  if (content_) {
    float y = 900;
    for (const auto &line : wrap(env_.fonts.regular, content_->status, 22,
                                 theme::kScreenW - x - 70, 3)) {
      text(list, env_.fonts.regular, line, x, y, 22, theme::ink_2);
      y += 29;
    }
  }
  draw_chip(list, env_, hui::ui::Button::cross, i18n::tr("Choose"), x, 1031);
  draw_chip(list, env_, hui::ui::Button::circle, i18n::tr("Back"), x + 220,
            1031);
}
} // namespace sx
