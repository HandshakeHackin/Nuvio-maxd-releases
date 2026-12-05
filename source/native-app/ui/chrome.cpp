#include "../ui/i18n.hpp"
#include "chrome.hpp"
#include "top_navigation.hpp"

#include "core/tween.hpp"

#include <algorithm>
#include <cmath>

namespace sx
{

using hui::gfx::Align;
using hui::gfx::Color;
using hui::gfx::kFullUv;
using hui::gfx::Rect;
using hui::ui::text;

namespace
{

constexpr const char *kPageNames[13] = {"Board", "Discover", "Library", "Addons", "Settings", "Live TV", "IPTV Library", "Media Servers", "Torrents", "Sports Hub","Search","Downloads","Pick for Me"};
constexpr float kItemW = 100.0f;
constexpr float kItemH = 108.0f;
constexpr float kItemGap = 12.0f;

} // namespace

Rail::Rail()
{
    pill_.snap(item_rect(0));
}

Rect Rail::item_rect(int index) const
{
    const float count=7.0f+float(iptv_visible_)+float(servers_visible_)+float(torrents_visible_)+float(sports_visible_)+float(downloads_visible_);
    const float height=count>=10?74.0f:count>=8? (count==9?82.0f:94.0f):kItemH;
    int position=index;
    if(index>6&&!iptv_visible_)--position;
    if(index>7&&!servers_visible_)--position;
    if(index>8&&!torrents_visible_)--position;
    if(index>9&&!sports_visible_)--position;
    if(index>10)--position;
    if(index>11&&!downloads_visible_)--position;
    const float total = count * height + (count-1) * kItemGap;
    const float top = (theme::kScreenH - total) * 0.5f;
    return {(theme::kRailWidth - kItemW) * 0.5f, top + static_cast<float>(position) * (height + kItemGap),
            kItemW, height};
}

void Rail::set_page(Page page)
{
    page_ = static_cast<int>(page);
    if (!focused_)
        cursor_ = page_;
}

void Rail::focus(bool on)
{
    focused_ = on;
    if (on)
        cursor_ = page_;
}

void Rail::move(int delta)
{
    int next=cursor_;
    do { next+=delta>0?1:-1; }
    while(next>=0 && next<13 && ((next==6&&!iptv_visible_)||(next==7&&!servers_visible_)||(next==8&&!torrents_visible_)||(next==9&&!sports_visible_)||next==10||(next==11&&!downloads_visible_)));
    if(next>=0 && next<13)cursor_=next;
}

void Rail::reset(Page page)
{
    page_ = static_cast<int>(page);
    focused_ = false;
    cursor_ = page_;
    pill_.snap(item_rect(cursor_));
    glow_.snap(0.0f);
}

void Rail::set_iptv_visible(bool visible) {
    iptv_visible_=visible;
    if(!iptv_visible_&&cursor_==6)cursor_=0;
    if(!iptv_visible_&&page_==6)page_=0;
}
void Rail::update(float dt, bool iptv_visible, bool servers_visible, bool torrents_visible, bool sports_visible,bool downloads_visible)
{
    downloads_visible_=downloads_visible;
    if(!downloads_visible_&&cursor_==11)cursor_=0;
    if(!downloads_visible_&&page_==11)page_=0;
    sports_visible_=sports_visible;
    if(!sports_visible_&&cursor_==9)cursor_=0;
    if(!sports_visible_&&page_==9)page_=0;
    torrents_visible_=torrents_visible;
    if(!torrents_visible_ && cursor_==8)cursor_=0;
    if(!torrents_visible_ && page_==8)page_=0;
    servers_visible_=servers_visible;
    if(!servers_visible_&&cursor_==7)cursor_=0;
    if(!servers_visible_&&page_==7)page_=0;
    set_iptv_visible(iptv_visible);
    pill_.target(item_rect(cursor_));
    pill_.update(dt, 22.0f);
    glow_.target = focused_ ? 1.0f : 0.0f;
    glow_.update(dt, 16.0f);
}

void Rail::draw(hui::gfx::DrawList &list, const Env &env, float age) const
{
    if(env.top_navigation&&*env.top_navigation)return;
    // The pill under the cursor: violet with a white edge, only while the rail has the focus.
    if (glow_.value > 0.01f)
    {
        const Rect p = pill_.value();
        list.push_opacity(glow_.value);
        list.glow(p, 26, 26, theme::accent.with_alpha(0.45f));
        list.bordered_rect(p, 26, theme::accent, 3.0f, Color::rgb(0xffffff));
        list.pop_opacity();
    }
    for (int i = 0; i < 13; ++i)
    {
        if((i==6&&!iptv_visible_)||(i==7&&!servers_visible_)||(i==8&&!torrents_visible_)||(i==9&&!sports_visible_)||i==10||(i==11&&!downloads_visible_))continue;
        const Rect r = item_rect(i);
        const bool compact=int(iptv_visible_)+int(servers_visible_)+int(torrents_visible_)+int(sports_visible_)+int(downloads_visible_)>=1;
        const bool active = i == page_;
        const bool under_cursor = focused_ && i == cursor_;
        // Items arrive one after the other when a page opens.
        const float in = hui::tween::stagger(age, i, 0.05f, 0.35f);
        list.push_opacity(in);
        if (active && !under_cursor)
            list.rounded_rect(r, 26, theme::surface);
        const Color tint = (active || under_cursor) ? Color::rgb(0xffffff) : theme::ink_3;
        const std::uint32_t icon = (active || under_cursor) ? env.icons.nav_solid[i>=6?2:i] : env.icons.nav_line[i>=6?2:i];
        if(i==12){
            const float size=r.h<80?20:r.h<90?24:r.h<100?30:42;
            const float cy=r.y+(r.h<80?13:r.h<90?18:r.h<100?23:35);
            list.bordered_rect({r.cx()-size/2,cy-size/2,size,size},5,theme::ground,2,tint);
            for(auto d:{std::pair{-size/4,-size/4},std::pair{0.f,0.f},std::pair{size/4,size/4}})list.circle(r.cx()+d.first,cy+d.second,size/12,tint);
        }
        else if(i==11){
            const float cy=r.y+(compact?18:35);list.line(r.cx(),cy-10,r.cx(),cy+8,3,tint);list.line(r.cx()-8,cy,r.cx(),cy+8,3,tint);list.line(r.cx()+8,cy,r.cx(),cy+8,3,tint);
        }
        else if(i==9){
            const float cy=r.y+(compact?(r.h<80?18:22):37);const float radius=compact?(r.h<80?11:13):23;
            list.circle(r.cx(),cy,radius,tint);list.circle(r.cx(),cy,radius-3,theme::ground);
            list.line(r.cx()-radius+4,cy,r.cx()+radius-4,cy,2,tint);
            list.line(r.cx(),cy-radius+3,r.cx(),cy+radius-3,2,tint);
        }
        else if(i==5){
            const bool tiny=r.h<80;
            const Rect tv{r.cx()-(compact?(tiny?13.0f:17.0f):24.0f),r.y+(compact?(tiny?10.0f:12.0f):19.0f),compact?(tiny?26.0f:34.0f):48.0f,compact?(tiny?18.0f:24.0f):34.0f};
            list.bordered_rect(tv,6,Color::rgb(0xffffff,0),3,tint);
            list.rounded_rect({r.cx()-10,r.y+(compact?(tiny?32:40):57),20,3},1,tint);
        }
        else if (icon != 0)
        {
            const float size=compact?(r.h<80?24.0f:32.0f):48.0f;
            list.image(icon, {r.cx() - size/2, r.y + (compact?8.0f:14.0f) + 6.0f * (1.0f - in), size, size}, kFullUv, tint);
        }
        if(i>=6){
            text(list,env.fonts.regular,(i==6?"IPTV":i==7?sx::i18n::tr("Media"):i==8?sx::i18n::tr("Torrent"):i==12?sx::i18n::tr("Pick"):i==11?sx::i18n::tr("Saved"):sx::i18n::tr("Sports")),r.cx(),r.y+r.h-(i==12?34:27),theme::kLabel,tint,Align::center);
            text(list,env.fonts.regular,(i==6?sx::i18n::tr("Library"):i==7?sx::i18n::tr("Servers"):i==8?sx::i18n::tr("Streams"):i==12?sx::i18n::tr("for Me"):i==11?sx::i18n::tr("Videos"):sx::i18n::tr("Hub")),r.cx(),r.y+r.h-(i==12?14:7),theme::kLabel,tint,Align::center);
        } else text(list, env.fonts.regular, i18n::tr(kPageNames[i]), r.cx(), r.y + r.h-18.0f, theme::kLabel, tint, Align::center);
        list.pop_opacity();
    }
}

void draw_top_navigation(hui::gfx::DrawList& list,const Env& env,Page active,int cursor,bool focused) {
    const auto tabs=top_navigation::tabs(env.iptv_visible&&*env.iptv_visible,env.media_servers_visible&&*env.media_servers_visible,env.torrents_visible&&*env.torrents_visible,env.sports_visible&&*env.sports_visible,env.downloads_visible&&*env.downloads_visible);
    cursor=std::clamp(cursor,0,int(tabs.size())-1);
    const auto visible=top_navigation::window(int(tabs.size()),cursor);
    list.rounded_rect({0,0,1920,112},0,theme::ground);
    draw_logo(list,env);
    hui::ui::draw_button(list,env.fonts,hui::ui::GlyphStyle::dark(),control_button(env,hui::ui::Button::l1),178,60,28);
    for(int n=0;n<visible.count;++n){
        const int index=visible.first+n;const auto& tab=tabs[index];
        const Rect r{228+n*211.0f,28,201,60};
        const bool under=focused&&index==cursor;
        list.bordered_rect(r,18,under?theme::accent:tab.page==active?theme::surface_hi:theme::ground,under?3:0,theme::ink);
        text(list,env.fonts.semibold,env.fonts.semibold.font->fit(i18n::tr(tab.label),25,181),r.cx(),r.cy()+8,25,tab.page==active||under?theme::ink:theme::ink_3,Align::center);
        if(tab.page==active)list.rounded_rect({r.x+35,96,r.w-70,3},1,theme::accent_soft);
    }
    if(visible.first>0)text(list,env.fonts.regular,"‹",205,72,27,theme::ink_2);
    if(visible.first+visible.count<int(tabs.size()))text(list,env.fonts.regular,"›",1718,72,27,theme::ink_2);
    hui::ui::draw_button(list,env.fonts,hui::ui::GlyphStyle::dark(),control_button(env,hui::ui::Button::r1),1750,60,28);
    text(list,env.fonts.regular,env.clock,1880,72,24,theme::ink_3,Align::right);
}

void draw_logo(hui::gfx::DrawList &list, const Env &env)
{
    // Top left, level with the search pill, over the rail's column.
    if (env.icons.logo != 0)
        list.image(env.icons.logo, {theme::kRailWidth * 0.5f - 30.0f, 34.0f, 60.0f, 60.0f}, kFullUv,
                   Color::rgb(0xffffff, 0.92f));
}

hui::ui::Button control_button(const Env& env,hui::ui::Button b) {
    const auto i=static_cast<size_t>(b);
    return env.control_hints&&env.control_hints->active&&i<env.control_hints->buttons.size()?env.control_hints->buttons[i]:b;
}
float draw_control_hints(hui::gfx::DrawList& list,const Env& env,const hui::ui::Hint* hints,int count,float x,bool right,const hui::ui::HintLayout& layout) {
    std::vector<hui::ui::Hint> mapped;
    for(int i=0;i<count&&i<32;++i){auto h=hints[i];h.button=control_button(env,h.button);h.second=control_button(env,h.second);mapped.push_back(h);}
    return hui::ui::draw_hints(list,env.fonts,hui::ui::GlyphStyle::dark(),mapped.data(),int(mapped.size()),x,right,layout);
}

void draw_topbar(hui::gfx::DrawList &list, const Env &env, bool search_focused, float age, const std::string *query,
                 float clock, const char* hint)
{
    const float in = hui::tween::stagger(age, 0, 0.0f, 0.4f);
    list.push_opacity(in);
    draw_logo(list, env);
    // The search pill; its Triangle glyph says which button opens it.
    const Rect pill{theme::kLeft, 34.0f, 620.0f, 60.0f};
    if (search_focused)
    {
        list.glow(pill, 30, 22, theme::accent.with_alpha(0.4f));
        list.bordered_rect(pill, 30, theme::surface_hi, 3.0f, Color::rgb(0xffffff));
    }
    else
    {
        list.rounded_rect(pill, 30, theme::surface);
    }
    if (env.icons.search != 0)
        list.image(env.icons.search, {pill.x + 24.0f, pill.cy() - 14.0f, 28.0f, 28.0f}, kFullUv,
                   search_focused ? Color::rgb(0xffffff) : theme::ink_3);
    if (query != nullptr && !query->empty())
    {
        const float w = text(list, env.fonts.semibold, env.fonts.semibold.font->fit(*query, theme::kBody + 2.0f, 440.0f),
                             pill.x + 70.0f, pill.cy() + 9.0f, theme::kBody + 2.0f, theme::ink);
        if (std::fmod(clock, 1.0f) < 0.6f)
            list.rounded_rect({pill.x + 74.0f + w, pill.cy() - 15.0f, 3.0f, 30.0f}, 1.5f, theme::accent_soft);
    }
    else
    {
        text(list, env.fonts.regular, hint?hint:sx::i18n::tr("Search movies, series and more"), pill.x + 70.0f, pill.cy() + 8.0f, theme::kBody,
             search_focused ? theme::ink_2 : theme::ink_3);
    }
    const auto search_button=control_button(env,hui::ui::Button::triangle);
    hui::ui::draw_button(list, env.fonts, hui::ui::GlyphStyle::dark(), search_focused?hui::ui::Button::cross:(search_button==hui::ui::Button::none?hui::ui::Button::dpad:search_button),
                         pill.x + pill.w - 54.0f, pill.cy(), 34.0f);

    // The clock, at the right edge of the page (Nuvio has no profile picture to show).
    text(list, env.fonts.semibold, env.clock, theme::kRight, 74.0f, 30.0f, theme::ink_2, Align::right);
    list.pop_opacity();
}

float draw_chip(hui::gfx::DrawList &list, const Env &env, hui::ui::Button button, const char *label, float x,
                float cy, bool strong, float max_text)
{
    const float h = 52.0f;
    const float glyph = 36.0f;
    std::string shown = label;
    if (max_text > 0.0f)
        shown = env.fonts.semibold.font->fit(shown, theme::kBody, max_text);
    label = shown.c_str();
    const float text_w = env.fonts.semibold.measure(label, theme::kBody);
    const float w = 12.0f + glyph + 12.0f + text_w + 22.0f;
    const Rect r{x, cy - h * 0.5f, w, h};
    if (strong)
        list.rounded_rect(r, h * 0.5f, Color::rgb(0xffffff, 0.94f));
    else
        list.rounded_rect(r, h * 0.5f, theme::surface_hi);
    hui::ui::draw_button(list, env.fonts, hui::ui::GlyphStyle::dark(), control_button(env,button), x + 12.0f, cy, glyph);
    text(list, env.fonts.semibold, label, x + 12.0f + glyph + 12.0f, cy + 8.0f, theme::kBody,
         strong ? Color::rgb(0x0c0b11) : theme::ink);
    return w;
}

float draw_imdb(hui::gfx::DrawList &list, const Env &env, const std::string &rating, float x, float baseline)
{
    if (rating.empty())
        return 0.0f;
    const Rect badge{x, baseline - 25.0f, 62.0f, 32.0f};
    list.rounded_rect(badge, 7, theme::imdb);
    text(list, env.fonts.semibold, "IMDb", badge.cx(), baseline - 1.0f, 19.0f, Color::rgb(0x000000), Align::center);
    const float w = text(list, env.fonts.semibold, rating, x + 74.0f, baseline, theme::kBody + 2.0f, theme::ink);
    return 74.0f + w;
}

void fade_down(hui::gfx::DrawList &list, float x, float y, float w, float h, float strength, float solid)
{
    if (solid > 0.5f)
        list.rounded_rect({x, y, w, solid}, 0, theme::ground.with_alpha(strength));
    list.gradient_rect({x, y + solid, w, h - solid}, 0, theme::ground.with_alpha(strength),
                       theme::ground.with_alpha(0.0f));
}

void fade_up(hui::gfx::DrawList &list, float x, float y, float w, float h, float strength)
{
    list.gradient_rect({x, y, w, h}, 0, theme::ground.with_alpha(0.0f), theme::ground.with_alpha(strength));
}

} // namespace sx
