// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "page.hpp"
namespace sx {
class PickForMe : public PageBase {
public:
  explicit PickForMe(const Env &e) : PageBase(e, Page::pick_for_me) {}
  void set_content(const PickContent *c) { content_ = c; }
  int cursor_index() const { return cursor_; }
  bool search_edge() const { return rail_.focused() ? rail_.cursor()==0 : cursor_==0; }
  const Title *focused_title() const {
    return content_ && content_->has_pick && !content_->busy &&
                   !rail_focused() && cursor_ == 6
               ? &content_->movie
               : nullptr;
  }
  void update(const hui::InputFrame &, float);
  void draw(hui::gfx::DrawList &, hui::gfx::BackdropSpec &) const;

private:
  const PickContent *content_ = nullptr;
  int cursor_ = 5;
};
} // namespace sx
