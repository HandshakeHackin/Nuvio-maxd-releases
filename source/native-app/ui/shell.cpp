#include "../ui/i18n.hpp"
#include "shell.hpp"
#include "search_keyboard_draw.hpp"
#include "top_navigation.hpp"
#include "game_panel.hpp"

#include <algorithm>
#include <cmath>

namespace sx
{

using hui::Action;
using hui::Direction;

namespace
{
constexpr int kPageCount = 13;
}

Shell::Shell(const Env &env, Session &session)
    : env_(env), s_(session), board_(env), search_board_(env), discover_(env), library_(env), iptv_library_(env,Page::iptv), media_library_(env,Page::servers), addons_(env), live_tv_(env,Page::livetv), torrents_page_(env,Page::torrents), sports_page_(env,Page::sports), downloads_page_(env,Page::downloads), picker_page_(env), settings_(env),
      detail_(env), person_(env), player_ui_(env)
{
    board_.set_content(&s_.board);
    search_board_.set_search(&s_.search_query);
    search_board_.set_content(&s_.search);
    discover_.set_content(&s_.discover);
    library_.set_content(&s_.library);
    iptv_library_.set_content(&s_.iptv_content);
    media_library_.set_content(&s_.media_content);
    addons_.set_content(&s_.addons);
    live_tv_.set_content(&s_.live_content);
    torrents_page_.set_content(&s_.torrents_content);
    sports_page_.set_content(&s_.sports_content);
    downloads_page_.set_content(&s_.downloads_content);
    picker_page_.set_content(&s_.picker_content);
    settings_.set_content(&s_.settings);
    go_page(0);
}

Session::Cursor Shell::cursor() const
{
    Session::Cursor c;
    c.board_row = board_.cursor_row();
    c.board_col = board_.cursor_col();
    c.discover = discover_.cursor_index();
    c.library = library_.cursor_index();
    c.media=media_library_.cursor_index();
    c.torrents=torrents_page_.cursor_index();
    c.sports=sports_page_.cursor_index();
    c.iptv=iptv_library_.cursor_index();
    c.live=live_tv_.cursor_index();
    c.episode = detail_.episode_index();
    c.stream = detail_.stream_index();
    c.stream_addon = detail_.stream_addon();
    c.cast=detail_.cast_index();c.person_movie=person_.focus().movie;c.person_series=person_.focus().series;
    c.streams_open = screen_ == Screen::detail && detail_.mode() == Detail::Mode::streams;
    c.search_row = search_board_.cursor_row();
    c.search_col = search_board_.cursor_col();
    return c;
}

void Shell::go_page(int page)
{
    search_focused_=false;
    history_.clear();s_.person_leave();
    page_ = std::clamp(page, 0, kPageCount - 1);
    if(page_==6 && !s_.iptv_visible)page_=0;
    if(page_==7 && !s_.media_visible)page_=0;
    if(page_==8 && !s_.torrents_visible)page_=0;
    if(page_==9 && !s_.sports_visible)page_=0;
    if(page_==11 && !s_.downloads_visible)page_=0;
    screen_ = Screen::page;
    top_focused_=false;top_page_=page_;
    switch (page_)
    {
    case 12:
        picker_page_.enter();break;
    case 11:
        downloads_page_.enter();break;
    case 10:
        s_.open_search_page();screen_=Screen::search;search_board_.enter();
        break;
    case 0:
        board_.enter();
        break;
    case 1:
        discover_.enter();
        break;
    case 2:
        library_.enter();
        break;
    case 3:
        addons_.enter();
        break;
    case 9:
        sports_page_.enter();
        break;
    case 8:
        torrents_page_.enter();
        break;
    case 7:
        media_library_.enter();
        break;
    case 6:
        iptv_library_.enter();
        break;
    case 5:
        live_tv_.enter();
        break;
    default:
        settings_.enter();
        break;
    }
    s_.page_opened(static_cast<Page>(page_));
}

void Shell::open_title(const Title &title, const std::string &streams_video)
{
    history_.clear();s_.person_leave();
    came_from_ = screen_;
    s_.open_title(title, streams_video);
    detail_.set_content(&s_.detail);
    detail_.enter();
    screen_ = Screen::detail;
}

// Back from a title's page: to the page or the search results it was opened from.
void Shell::leave_title()
{
    if(browse_back())return;
    s_.close_detail();
    if (came_from_ == Screen::search && s_.search_open)
    {
        screen_ = Screen::search;
        search_board_.enter();
    }
    else
    {
        go_page(page_);
    }
}

// What the session changed since the last frame, passed on to the screens that show it.
void Shell::apply_changes()
{
    if(nav_epoch_!=s_.profile_epoch()) {search_focused_=false;nav_epoch_=s_.profile_epoch();history_.scope(nav_epoch_);if(screen_==Screen::person||screen_==Screen::detail)go_page(page_);}
    const unsigned c = s_.take_changed();
    if (c & Session::kBoard)
        board_.refresh();
    if (c & Session::kDiscoverNew)
        discover_.set_content(&s_.discover);
    else if (c & Session::kDiscover)
        discover_.refresh();
    if (c & Session::kLibraryNew)
        library_.set_content(&s_.library);
    else if (c & Session::kLibrary)
        library_.refresh();
    if (c & Session::kAddons)
        addons_.refresh();
    if(c & Session::kLive)live_tv_.refresh();
    if(c & Session::kTorrentPage)torrents_page_.refresh();
    if(c & Session::kSports)sports_page_.refresh();
    if(c & Session::kDownloads)downloads_page_.refresh();
    if(page_==11&&!s_.downloads_visible)go_page(0);
    if(page_==9&&!s_.sports_visible)go_page(0);
    if(page_==8&&!s_.torrents_visible)go_page(0);
    if(c & Session::kMediaNew)media_library_.set_content(&s_.media_content);
    else if(c & Session::kMedia)media_library_.refresh();
    if(page_==7 && !s_.media_visible)go_page(0);
    if(c & Session::kIptvNew)iptv_library_.set_content(&s_.iptv_content);
    else if(c & Session::kIptv)iptv_library_.refresh();
    if(page_==6 && !s_.iptv_visible)go_page(0);
    if (c & Session::kSettings)
        settings_.refresh();
    if (c & Session::kDetail)
        detail_.refresh();
    if(c & Session::kPerson)person_.refresh();
    if (c & Session::kSearchNew)
    {
        search_board_.set_content(&s_.search);
        search_board_.enter();
        if (s_.search_open)
            screen_ = Screen::search;
        else if (screen_ == Screen::search)
            screen_ = Screen::page;
    }
    else if (c & Session::kSearch)
    {
        search_board_.refresh();
    }
    Item person_title;
    if(s_.take_person_title(&person_title)&&screen_==Screen::person){
        if(history_.full())s_.say(sx::i18n::tr("Browsing history is full. Go back before opening another title."),7);
        else {
            BrowseFrame frame;frame.person=true;frame.content=s_.person;frame.focus=person_.focus();history_.push(std::move(frame));
            s_.person_leave();s_.open_title_item(person_title);detail_.set_content(&s_.detail);detail_.enter();screen_=Screen::detail;
        }
    }
    Title requested;
    std::string requested_streams;
    if (s_.take_open(&requested, &requested_streams))
        open_title(requested, requested_streams);
    Page page;
    if (s_.take_goto(&page))
    {
        sound_.play(hui::audio::Cue::tab);
        go_page(static_cast<int>(page));
    }
}

void Shell::route_detail(const hui::InputFrame &input, float dt)
{
    if(input.pressed!=0||input.nav!=Direction::none)s_.cancel_autoplay();
    if(input.is_pressed(Action::jump_next)){s_.detail_browse_people();detail_.toggle_cast();return;}
    if(detail_.mode()==Detail::Mode::people){
        if(input.is_pressed(Action::back)){detail_.toggle_cast();return;}
        if(input.is_pressed(Action::north))s_.cast_load();
        if(input.is_pressed(Action::confirm)){
            const int index=detail_.cast_index();
            if(index>=0&&index<int(s_.detail.people.size())){
                if(history_.full())s_.say(sx::i18n::tr("Browsing history is full. Go back before opening another person."),7);
                else if(s_.person_show(index)){BrowseFrame frame;frame.title=s_.detail_item();frame.detail=detail_.focus();history_.push(std::move(frame));person_.set_content(&s_.person);screen_=Screen::person;}
            }
        }
        detail_.update(input,dt);return;
    }
    if(input.is_pressed(Action::menu)) {if(detail_.mode()==Detail::Mode::streams&&s_.downloads_visible)s_.detail_stream_actions(detail_.stream_index());else s_.detail_actions();return;}
    const bool streams = detail_.mode() == Detail::Mode::streams;
    const bool series = s_.detail.series;
    // Back leaves the page, except from a series' streams, where it goes back to the episodes.
    const bool leave = input.is_pressed(Action::back) && !(series && streams);
    if (streams)
    {
        if(input.is_pressed(Action::r3)){s_.detail_download(detail_.stream_index());return;}
        if (input.is_pressed(Action::confirm) && detail_.source_options_focused())
            s_.source_options();
        else if (input.is_pressed(Action::north) || (input.is_pressed(Action::confirm) && detail_.reload_focused()))
            s_.detail_reload_streams();
        else if (input.is_pressed(Action::confirm))
            s_.detail_play(detail_.stream_index(), false);
        else if (input.is_pressed(Action::west))
            s_.detail_play(detail_.stream_index(), true);
    }
    else
    {
        if (input.is_pressed(Action::page_prev))
            s_.detail_change_season(-1);
        else if (input.is_pressed(Action::page_next))
            s_.detail_change_season(1);
        else if (input.is_pressed(Action::north))
            s_.detail_toggle_watched(detail_.episode_index());
        else if (input.is_pressed(Action::confirm) && detail_.seasons_focused())
            s_.detail_change_season(detail_.season_index() - s_.detail.season);
        else if (input.is_pressed(Action::confirm) && !s_.detail.episodes.empty())
            s_.detail_pick_episode(detail_.episode_index());
    }
    detail_.update(input, dt);
    if (leave)
        leave_title();
}

bool Shell::browse_back() {
    auto frame=history_.pop();if(!frame)return false;
    s_.person_leave();s_.close_detail();
    if(frame->person){s_.person_restore(std::move(frame->content));person_.set_content(&s_.person);person_.restore(frame->focus);screen_=Screen::person;}
    else {s_.open_title_item(frame->title);detail_.set_content(&s_.detail);detail_.enter();detail_.restore(frame->detail);screen_=Screen::detail;}
    return true;
}
void Shell::route_person(const hui::InputFrame& input,float dt) {
    if(input.is_pressed(Action::back)){if(!browse_back()){s_.person_leave();go_page(page_);}return;}
    if(input.is_pressed(Action::north))s_.person_retry();
    if(input.is_pressed(Action::confirm))if(const auto* credit=person_.selected())s_.person_pick(*credit);
    person_.update(input,dt);
}

void Shell::route_search(const hui::InputFrame &input, float dt)
{
    search_board_.update(input, dt);
    const bool on_rail = search_board_.rail_focused();
    if(s_.top_navigation&&on_rail){
        if(input.is_pressed(Action::north)||input.is_pressed(Action::confirm)||input.is_pressed(Action::menu))s_.begin_search();
        else if(input.is_pressed(Action::back)){s_.close_search();go_page(0);}
        else {top_focused_=true;top_page_=10;}
        return;
    }
    if (input.is_pressed(Action::back))
    {
        s_.close_search();
        go_page(page_==10?0:page_);
        return;
    }
    if (input.is_pressed(Action::north) || input.is_pressed(Action::menu))
    {
        s_.begin_search();
        return;
    }
    if (!input.is_pressed(Action::confirm))
        return;
    if (on_rail)
    {
        const int cursor = search_board_.rail_cursor();
        s_.close_search();
        sound_.play(hui::audio::Cue::tab);
        go_page(cursor);
    }
    else if (const Title *under = search_board_.focused_title())
    {
        open_title(*under);
    }
}

void Shell::route_page(const hui::InputFrame &input, float dt)
{
    const bool confirm = input.is_pressed(Action::confirm);
    bool on_rail = false;
    int cursor = 0;
    const Title *under = nullptr;
    switch (page_)
    {
    case 0:
        board_.update(input, dt);
        on_rail = board_.rail_focused();
        cursor = board_.rail_cursor();
        under = board_.focused_title();
        if (!on_rail && input.is_pressed(Action::west))
            s_.board_square(board_.cursor_row(), board_.cursor_col());
        // Options on a Continue Watching card: remove it (after asking). Elsewhere it is search.
        if (!on_rail && input.is_pressed(Action::menu) && s_.board_options(board_.cursor_row(), board_.cursor_col()))
            return;
        break;
    case 1:
        discover_.update(input, dt);
        on_rail = discover_.rail_focused();
        cursor = discover_.rail_cursor();
        under = discover_.focused_title();
        if (confirm && discover_.filter_cursor() >= 0)
        {
            s_.filter_activate(Page::discover, discover_.filter_cursor());
            return;
        }
        break;
    case 2:
        library_.update(input, dt);
        on_rail = library_.rail_focused();
        cursor = library_.rail_cursor();
        under = library_.focused_title();
        if (!on_rail && input.is_pressed(Action::back) && s_.library_search_active())
        {
            s_.library_clear_search();
            return;
        }
        if (confirm && library_.filter_cursor() >= 0)
        {
            s_.filter_activate(Page::library, library_.filter_cursor());
            return;
        }
        break;
    case 3:
        addons_.update(input, dt);
        on_rail = addons_.rail_focused();
        cursor = addons_.rail_cursor();
        if (!on_rail && confirm)
            s_.addon_activate(addons_.cursor_index());
        if (!on_rail && input.is_pressed(Action::west))
            s_.addons_reload();
        break;
    case 12:
        picker_page_.update(input,dt);on_rail=picker_page_.rail_focused();cursor=picker_page_.rail_cursor();
        if(!on_rail&&confirm){if(picker_page_.cursor_index()==6){if(s_.picker_prepare())under=picker_page_.focused_title();}else s_.picker_activate(picker_page_.cursor_index());}
        break;
    case 11:
        downloads_page_.update(input,dt);on_rail=downloads_page_.rail_focused();cursor=downloads_page_.rail_cursor();
        if(!on_rail&&confirm)s_.downloads_activate(downloads_page_.cursor_index());
        break;
    case 9:
        sports_page_.update(input,dt);on_rail=sports_page_.rail_focused();cursor=sports_page_.rail_cursor();
        if(!on_rail){
            if(confirm)s_.sports_activate(sports_page_.cursor_index());
            else if(input.is_pressed(Action::north))s_.sports_search();
            else if(input.is_pressed(Action::menu)||input.is_pressed(Action::west))s_.sports_menu();
            if(!input.is_pressed(Action::back))return;
        }
        break;
    case 8:
        torrents_page_.update(input,dt);on_rail=torrents_page_.rail_focused();cursor=torrents_page_.rail_cursor();
        if(!on_rail){
            if(confirm)s_.torrent_activate(torrents_page_.cursor_index(),false);
            else if(input.is_pressed(Action::west))s_.torrent_activate(torrents_page_.cursor_index(),true);
            else if(input.is_pressed(Action::north))s_.torrent_search();
            else if(input.is_pressed(Action::menu))s_.torrent_menu();
            else if(input.is_pressed(Action::page_prev))s_.torrent_rescan();
            else if(input.is_pressed(Action::page_next))s_.torrent_cycle();
            if(!input.is_pressed(Action::back))return;
        }
        break;
    case 7:
        media_library_.update(input,dt);on_rail=media_library_.rail_focused();cursor=media_library_.rail_cursor();
        if(!on_rail){
            if(input.is_pressed(Action::back)&&s_.media_back())return;
            if(confirm){if(media_library_.filter_cursor()>=0)s_.media_filter(media_library_.filter_cursor());else s_.media_activate(media_library_.cursor_index());return;}
            if(input.is_pressed(Action::north)){s_.media_search();return;}
            if(input.is_pressed(Action::menu)||input.is_pressed(Action::west)){s_.media_menu();return;}
        }
        break;
    case 6:
        iptv_library_.update(input,dt);on_rail=iptv_library_.rail_focused();cursor=iptv_library_.rail_cursor();
        if(!on_rail){
            if(input.is_pressed(Action::back)&&s_.iptv_back())return;
            if(confirm){if(iptv_library_.filter_cursor()>=0)s_.iptv_filter(iptv_library_.filter_cursor());else s_.iptv_activate(iptv_library_.cursor_index());return;}
            if(input.is_pressed(Action::north)){s_.iptv_search();return;}
            if(input.is_pressed(Action::menu)||input.is_pressed(Action::west)){s_.iptv_menu();return;}
        }
        break;
    case 5:
        live_tv_.update(input,dt);
        on_rail=live_tv_.rail_focused();cursor=live_tv_.rail_cursor();
        if(!on_rail){
            if(confirm)s_.live_activate(live_tv_.cursor_index());
            else if(input.is_pressed(Action::west))s_.live_activate(live_tv_.cursor_index(),true);
            else if(input.is_pressed(Action::north))s_.live_search();
            else if(input.is_pressed(Action::menu))s_.live_channel_menu(live_tv_.cursor_index());
            else if(input.is_pressed(Action::page_prev))s_.live_groups();
            else if(input.is_pressed(Action::page_next))s_.live_cycle();
            if(!input.is_pressed(Action::back))return;
        }
        break;
    default:
        settings_.update(input, dt);
        if(settings_.navigation_consumed()) return;
        on_rail = settings_.rail_focused();
        cursor = settings_.rail_cursor();
        if (confirm && (settings_.cursor_row() >= 0 || settings_.cursor_row() == SettingsNavigation::search_action))
        {
            s_.settings_activate(settings_.cursor_row());
            return;
        }
        break;
    }
    if(on_rail&&s_.top_navigation){top_focused_=true;top_page_=page_;return;}
    // Circle from any page but the Board goes to the Board (and from the Board it does nothing: the end of
    // the way back).
    if (page_ != 0 && input.is_pressed(Action::back))
    {
        go_page(0);
        return;
    }
    // Triangle or Options: search the current Library, or global catalogs on other pages.
    if (!on_rail && (input.is_pressed(Action::north) || input.is_pressed(Action::menu)))
    {
        s_.begin_search();
        return;
    }
    if (!confirm)
        return;
    if (on_rail)
    {
        if (cursor != page_)
        {
            sound_.play(hui::audio::Cue::tab);
            go_page(cursor);
        }
    }
    else if (under)
    {
        // A card of Continue Watching asks what to do (or goes to the next episode's streams); any other opens.
        if (page_ == 0 && s_.board_is_continue(board_.cursor_row()))
            s_.continue_press(board_.cursor_row(), board_.cursor_col());
        else
            open_title(*under);
    }
}

bool Shell::search_edge() const {
    if(screen_==Screen::search)return search_board_.search_edge();
    switch(page_){
    case 0:return board_.search_edge();
    case 1:return discover_.search_edge();
    case 2:return library_.search_edge();
    case 3:return addons_.search_edge();
    case 5:return live_tv_.search_edge();
    case 6:return iptv_library_.search_edge();
    case 7:return media_library_.search_edge();
    case 8:return torrents_page_.search_edge();
    case 9:return sports_page_.search_edge();
    case 11:return downloads_page_.search_edge();
    case 12:return picker_page_.search_edge();
    default:return settings_.search_edge();
    }
}

bool Shell::route_search_focus(const hui::InputFrame& input) {
    if(s_.watching || (screen_!=Screen::page && screen_!=Screen::search)){
        search_focused_=false;return false;
    }
    if(search_focused_){
        if(input.is_pressed(Action::confirm)){
            search_focused_=false;s_.begin_search();
        }else if(input.nav==Direction::down || input.is_pressed(Action::back)){
            search_focused_=false;top_focused_=search_from_top_ && s_.top_navigation;
        }
        return true;
    }
    // A fresh Up press reaches the field. Holding Up through a list must not
    // accidentally leave it when the repeat arrives at its first row.
    if(input.nav==Direction::up && !input.nav_repeat &&
       (top_focused_ || (!s_.top_navigation && search_edge()))){
        search_from_top_=top_focused_;top_focused_=false;search_focused_=true;return true;
    }
    return false;
}

bool Shell::route_top_navigation(const hui::InputFrame& input) {
    if(!s_.top_navigation){top_focused_=false;return false;}
    if(screen_!=Screen::page&&screen_!=Screen::search)return false;
    const auto active=screen_==Screen::search?Page::search:static_cast<Page>(page_);
    const auto tabs=top_navigation::tabs(s_.iptv_visible,s_.media_visible,s_.torrents_visible,s_.sports_visible,s_.downloads_visible);
    int selected=top_navigation::index(tabs,top_focused_?static_cast<Page>(top_page_):active);
    const bool shoulder=top_navigation::shoulders(true,true,top_focused_,active)&&(input.is_pressed(Action::page_prev)||input.is_pressed(Action::page_next));
    if(shoulder){
        selected=(selected+int(tabs.size())+(input.is_pressed(Action::page_prev)?-1:1))%int(tabs.size());
        const bool focused=top_focused_;if(s_.search_open&&tabs[selected].page!=Page::search)s_.close_search();
        go_page(int(tabs[selected].page));top_focused_=focused;top_page_=int(tabs[selected].page);
        sound_.play(hui::audio::Cue::tab);return true;
    }
    if(!top_focused_)return false;
    if(input.nav==Direction::left)selected=std::max(0,selected-1);
    else if(input.nav==Direction::right)selected=std::min(int(tabs.size())-1,selected+1);
    top_page_=int(tabs[selected].page);
    if(input.is_pressed(Action::confirm)){
        if(s_.search_open&&top_page_!=10)s_.close_search();
        go_page(top_page_);if(page_==10)s_.begin_search();
    }else if(input.is_pressed(Action::back)&&active==Page::search){
        s_.close_search();go_page(0);
    }else if(input.nav==Direction::down||input.is_pressed(Action::back)){
        top_focused_=false;go_page(int(active));
        if(active==Page::search&&s_.search.rows.empty())s_.begin_search();
    }else if(input.is_pressed(Action::north))s_.begin_search();
    return true;
}

unsigned Shell::view_key() const
{
    return static_cast<unsigned>(screen_) * 64u + static_cast<unsigned>(page_) + (s_.dropdown_open ? 1000u : 0u);
}

unsigned Shell::focus_signature()
{
    const Session::Cursor c = cursor();
    unsigned h = 17u;
    const auto mix = [&h](int v) { h = h * 131u + static_cast<unsigned>(v + 7); };
    mix(c.board_row);
    mix(c.board_col);
    mix(c.discover);
    mix(c.library);
    mix(c.episode);
    mix(c.cast);mix(c.person_movie);mix(c.person_series);mix(person_.focus().row);
    mix(c.search_row);
    mix(c.search_col);
    mix(board_.rail_focused());
    mix(search_focused_);
    mix(board_.rail_cursor());
    mix(discover_.rail_focused());
    mix(discover_.rail_cursor());
    mix(discover_.filter_cursor());
    mix(library_.rail_focused());
    mix(library_.rail_cursor());
    mix(library_.filter_cursor());
    mix(media_library_.rail_cursor());mix(media_library_.cursor_index());mix(media_library_.filter_cursor());
    mix(iptv_library_.rail_cursor());mix(iptv_library_.cursor_index());mix(iptv_library_.filter_cursor());
    mix(addons_.rail_focused());
    mix(addons_.rail_cursor());
    mix(addons_.cursor_index());
    mix(picker_page_.rail_focused());mix(picker_page_.rail_cursor());mix(picker_page_.cursor_index());
    mix(downloads_page_.rail_focused());mix(downloads_page_.rail_cursor());mix(downloads_page_.cursor_index());
    mix(sports_page_.rail_focused());mix(sports_page_.rail_cursor());mix(sports_page_.cursor_index());
    mix(torrents_page_.rail_focused());mix(torrents_page_.rail_cursor());mix(torrents_page_.cursor_index());
    mix(live_tv_.rail_focused());mix(live_tv_.rail_cursor());mix(live_tv_.cursor_index());
    mix(settings_.rail_focused());
    mix(settings_.rail_cursor());
    mix(settings_.cursor_row());
    mix(search_board_.rail_focused());
    mix(search_board_.rail_cursor());
    mix(detail_.stream_index());
    mix(detail_.filters_focused());
    mix(detail_.addon_filter());
    mix(detail_.episode_index());
    mix(detail_.seasons_focused());
    mix(detail_.season_index());
    mix(s_.dropdown_open ? s_.dropdown.selected : -1);
    return h;
}
void Shell::update(const hui::InputFrame &input, float dt)
{
    hui::tween::reduced_motion = s_.reduced_motion();
    theme::set_high_contrast(s_.high_contrast());
    if (!hui::tween::reduced_motion) clock_ += dt;
    // What arrived since the last frame, before any screen looks at its content.
    apply_changes();
    // The sounds: what the session wants played, and the cursor's move before and after the buttons.
    sound_.set_enabled(s_.ui_sounds());
    for (const hui::audio::Cue cue : s_.take_cues())
        sound_.play(cue);
    const bool sounds_ok = !s_.watching && !s_.sign_in_open && typing_hold_ <= 0.0f && boot_out_ >= 0.35f;
    const unsigned sig_before = sounds_ok ? focus_signature() : 0u;
    const unsigned view_before = view_key();
    if (sounds_ok && input.is_pressed(Action::back) && (s_.dropdown_open || screen_ != Screen::page || page_ != 0))
        sound_.play(hui::audio::Cue::back);
    const hui::InputFrame idle = [] {
        hui::InputFrame f;
        f.connected = true;
        return f;
    }();

    const bool pin_held=s_.pin_open;
    const bool game_panel_held=s_.game_panel.open;
    const bool search_keyboard_held=s_.search_keyboard_open;
    const bool system_keyboard_held=s_.system_typing();
    const bool release_notes_held=s_.release_notes_open;
    if (s_.release_notes_open) {
        if(boot_out_>=0.35f && (input.is_pressed(Action::confirm) || input.is_pressed(Action::back))) s_.release_notes_dismiss();
    }
    else if (s_.pin_open)
        s_.profile_pin_input(input);
    else if (s_.dropdown_open)
    {
        DropdownState &d = s_.dropdown;
        const int count = static_cast<int>(d.options.size());
        if (input.nav == Direction::up)
            d.selected = std::max(0, d.selected - 1);
        else if (input.nav == Direction::down)
            d.selected = std::min(std::max(0, count - 1), d.selected + 1);
        if (d.purpose==DropdownState::Purpose::free_tv_countries && input.is_pressed(Action::west)) {
            d.selected=0;s_.dropdown_confirm();
        }
        else if (input.is_pressed(Action::confirm))
            s_.dropdown_confirm();
        else if (input.is_pressed(Action::back))
            s_.dropdown_cancel();
    }
    else if (s_.sign_in_open)
    {
        if (input.is_pressed(Action::back))
            s_.sign_in_cancel();
    }
    else if(s_.game_panel.open)
        s_.sports_game_input(input);
    else if(s_.search_keyboard_open&&!system_keyboard_held&&typing_hold_<=0.0f)
        s_.search_keyboard_input(input);
    // The keyboard dialog has the controller; its last button presses must not reach the screens.
    typing_hold_ = (s_.system_typing()||s_.pin_open) ? 0.35f : std::max(0.0f, typing_hold_ - dt);
    // The pop-ups hold the controller while they are up; the screens underneath keep moving.
    // The first moments: the mark is up until the first screen has its catalogs and posters; the
    // screens underneath are idle, and start their entrance when it lifts.
    boot_t_ += dt; // also drives the controller palette after the boot screen closes
    if(boot_out_>=kBootOut && boot_t_>=18.0f) boot_t_=std::fmod(boot_t_,18.0f);
    if (!s_.boot_ready())
    {
        boot_out_ = -1.0f;
    }
    else if (boot_out_ < 0.0f)
    {
        boot_out_ = 0.0f;
        board_.enter();
        sound_.play(hui::audio::Cue::welcome);
    }
    else
    {
        boot_out_ += dt;
    }
    const bool booting = boot_out_ < 0.35f;
    if(s_.search_keyboard_open)s_.search_entry.tick_caret(dt);
    const bool held = game_panel_held || s_.game_panel.open || pin_held || s_.pin_open || search_keyboard_held || s_.search_keyboard_open || release_notes_held || s_.dropdown_open || s_.sign_in_open || dropdown_t_.value > 0.3f || typing_hold_ > 0.0f || booting;
    const hui::InputFrame &in = held ? idle : input;

    if (s_.watching)
    {
        search_focused_=false;
        if (!was_watching_)
            watch_t_ = 0.0f;
        watch_t_ += dt;
        s_.watch_input(in);
        player_ui_.state = s_.playing;
        player_ui_.update(dt);
    }
    else if(!held&&route_search_focus(in)) {}
    else if(!held&&route_top_navigation(in)) {}
    else if (screen_ == Screen::detail)
    {
        route_detail(in, dt);
    }
    else if(screen_==Screen::person)route_person(in,dt);
    else if (screen_ == Screen::search)
    {
        route_search(in, dt);
    }
    else
    {
        route_page(in, dt);
    }
    if (was_watching_ && !s_.watching)
        sound_.play_when_back(hui::audio::Cue::resume);
    if (sounds_ok && input.nav != Direction::none && view_key() == view_before)
    {
        // A direction that moved the focus makes a soft sound; one that could not (the end of a list) a
        // short one that says so.
        sound_.play(focus_signature() != sig_before ? hui::audio::Cue::focus : hui::audio::Cue::error);
    }
    sound_.update(dt);
    was_watching_ = s_.watching;

    dropdown_t_.target = s_.dropdown_open ? 1.0f : 0.0f;
    dropdown_t_.update(dt, 22.0f);
    sign_in_t_.target = s_.sign_in_open ? 1.0f : 0.0f;
    sign_in_t_.update(dt, 18.0f);
    toast_t_.target = s_.toast_open ? 1.0f : 0.0f;
    toast_t_.update(dt, 18.0f);
}

void Shell::draw(hui::gfx::DrawList &list, hui::gfx::BackdropSpec &backdrop) const
{
    // The first moments: the page's light and the mark, nothing else (the pages under it are not drawn).
    if (boot_out_ < 0.0f)
    {
        apply_page_backdrop(backdrop, boot_t_);
        draw_boot(list, env_, boot_t_, 0.0f);
        return;
    }
    if (s_.watching)
    {
        if(s_.multiview_active) {
            backdrop.mode=hui::gfx::BackdropMode::none;
            using hui::gfx::Color;
            list.rounded_rect({0,0,theme::kScreenW,theme::kScreenH},0,Color::rgb(0x070b14));
            text(list,env_.fonts.semibold,sx::i18n::tr("Live TV · Four screens (experimental)"),40,55,30,theme::ink);
            for(int i=0;i<4;++i) {
                const auto& tile=s_.multiview_tiles[i];
                const float x=40.0f+(i%2)*940.0f,y=85.0f+(i/2)*460.0f;
                list.bordered_rect({x,y,920,440},14,Color::rgb(0x101723),s_.multiview_focus==i?4:1,s_.multiview_focus==i?theme::accent_soft:theme::hairline);
                if(tile.texture) {
                    const auto r=video_fit(tile.w,tile.h,tile.sar,900,370);
                    list.image(tile.texture,{x+10+r.x,y+10+r.y,r.w,r.h},hui::gfx::kFullUv,Color::rgb(0xffffff));
                }
                text(list,env_.fonts.semibold,env_.fonts.semibold.font->fit(tile.name,24,870),x+20,y+402,24,theme::ink);
                text(list,env_.fonts.regular,env_.fonts.regular.font->fit(tile.status,20,870),x+20,y+429,20,theme::ink_2);
            }
            text(list,env_.fonts.regular,sx::i18n::tr("D-pad: focus · Cross: listen · Square: replace · Triangle: full screen · Circle: stop"),40,1040,24,theme::ink_2);
        }
        else if (s_.launch_open)
        {
            backdrop.mode = hui::gfx::BackdropMode::none;
            draw_launch(list, env_, s_.launch, watch_t_, std::min(1.0f, watch_t_ * 3.0f));
        }
        else
        {
            backdrop.mode = hui::gfx::BackdropMode::none;
            if (!s_.video_hdr)
                list.rounded_rect({0, 0, theme::kScreenW, theme::kScreenH}, 0, hui::gfx::Color::rgb(0x000000));
            if (s_.video_texture != 0 && !s_.video_hdr)
            {
                const VideoRect rect = video_fit(s_.video_w, s_.video_h, s_.video_sar,
                                                theme::kScreenW, theme::kScreenH);
                list.image(s_.video_texture, {rect.x, rect.y, rect.w, rect.h},
                           hui::gfx::kFullUv, hui::gfx::Color::rgb(0xffffff));
            }
            player_ui_.draw(list);
        }
    }
    else if (screen_ == Screen::detail)
    {
        detail_.draw(list, backdrop);
    }
    else if(screen_==Screen::person)person_.draw(list,backdrop);
    else if (screen_ == Screen::search)
    {
        search_board_.draw(list, backdrop);
    }
    else
    {
        switch (page_)
        {
        case 0:
            board_.draw(list, backdrop);
            break;
        case 1:
            discover_.draw(list, backdrop);
            break;
        case 2:
            library_.draw(list, backdrop);
            break;
        case 3:
            addons_.draw(list, backdrop);
            break;
        case 12:
            picker_page_.draw(list,backdrop);break;
        case 11:
            downloads_page_.draw(list,backdrop);break;
        case 9:
            sports_page_.draw(list,backdrop);
            break;
        case 8:
            torrents_page_.draw(list,backdrop);
            break;
        case 7:
            media_library_.draw(list,backdrop);
            break;
        case 6:
            iptv_library_.draw(list,backdrop);
            break;
        case 5:
            live_tv_.draw(list,backdrop);
            break;
        default:
            settings_.draw(list, backdrop);
            break;
        }
    }
    if(s_.top_navigation&&!search_focused_&&!s_.watching&&(screen_==Screen::page||screen_==Screen::search)){
        const auto tabs=top_navigation::tabs(s_.iptv_visible,s_.media_visible,s_.torrents_visible,s_.sports_visible,s_.downloads_visible);
        const auto active=screen_==Screen::search?Page::search:static_cast<Page>(page_);
        draw_top_navigation(list,env_,active,top_navigation::index(tabs,top_focused_?static_cast<Page>(top_page_):active),top_focused_);
        if(screen_==Screen::search&&!s_.search_query.empty())
            text(list,env_.fonts.semibold,env_.fonts.semibold.font->fit(i18n::tr("Search: ")+s_.search_query,26,1550),theme::kLeft,156,26,theme::ink_2);
    }
    if(search_focused_&&!s_.watching&&(screen_==Screen::page||screen_==Screen::search)) {
        list.rounded_rect({0,112,1920,968},0,hui::gfx::Color::rgb(0x000000,0.35f));
        list.rounded_rect({0,0,1920,112},0,theme::ground);
        draw_topbar(list,env_,true,1.0f,screen_==Screen::search?&s_.search_query:nullptr,clock_,i18n::tr("Search · press OK"));
    }
    draw_game_panel(list,env_,s_.game_panel);
    if(s_.search_keyboard_open)draw_search_keyboard(list,env_,s_.search_entry,s_.reduced_motion());
    if (dropdown_t_.value > 0.01f)
        draw_dropdown(list, env_, s_.dropdown, dropdown_t_.value);
    if (sign_in_t_.value > 0.01f)
        draw_sign_in(list, env_, s_.sign_in, clock_, sign_in_t_.value);
    if (toast_t_.value > 0.01f)
        draw_toast(list, env_, s_.toast, toast_t_.value);
    if (s_.pin_open) draw_pin_entry(list,env_,s_.pin_entry);
    if (s_.release_notes_open) draw_release_notes(list,env_,s_.release_notes_version);
    if (boot_out_ < kBootOut)
        draw_boot(list, env_, boot_t_, boot_out_ < 0.0f ? 0.0f : boot_out_ / kBootOut);
}

} // namespace sx
