// Exercise production page input with catalogs still loading or absent.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "board.hpp"
#include "addons.hpp"
#include "pick_for_me.hpp"
#include "library.hpp"
#include "discover.hpp"
#include <cstdio>
#include <stdexcept>

namespace {
struct Fixture {
    hui::ui::Fonts fonts;
    sx::Icons icons;
    sx::Env env{fonts, icons};
};
void expect(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}
template <typename Page> void move(Page& page, hui::Direction direction) {
    hui::InputFrame input;
    input.connected = true; input.nav = direction;
    page.update(input, 1.0f / 60.0f);
}
void home_without_catalogs() {
    Fixture f; sx::Board board(f.env); sx::BoardContent content;
    content.status = "Loading your catalogs...";
    board.set_content(&content); board.enter();
    move(board, hui::Direction::left);
    expect(board.rail_focused(), "empty home ignores the navigation menu");
    for (int i = 0; i < 4; ++i) move(board, hui::Direction::down);
    expect(board.rail_cursor() == 4, "cannot reach Settings while catalogs load");
}
void home_reload_and_arrival() {
    Fixture f; sx::Board board(f.env); sx::BoardContent content;
    sx::Row row; row.key = "catalog"; row.items.resize(3);
    content.rows.push_back(row); board.set_content(&content); board.enter();
    content.rows.clear(); board.refresh();
    move(board, hui::Direction::left);
    expect(board.rail_focused(), "catalog reload traps the cursor");
    move(board, hui::Direction::down);
    content.rows.push_back(row); board.refresh();
    move(board, hui::Direction::none);
    expect(board.rail_focused() && board.rail_cursor() == 1, "catalog arrival steals menu focus");
    move(board, hui::Direction::right);
    expect(!board.rail_focused(), "cannot return to loaded cards");
    move(board, hui::Direction::right);
    expect(board.cursor_col() == 1, "loaded cards cannot be selected");
}
void home_empty_frames_keep_menu_selection() {
    Fixture f; sx::Board board(f.env); sx::BoardContent content;
    board.set_content(&content); board.enter();
    move(board, hui::Direction::left); move(board, hui::Direction::down);
    move(board, hui::Direction::down);
    for (int i = 0; i < 600; ++i) move(board, hui::Direction::none);
    expect(board.rail_focused() && board.rail_cursor() == 2, "empty frames reset or lose menu focus");
    move(board, hui::Direction::right);
    expect(board.rail_focused() && board.rail_cursor() == 2, "empty content traps right navigation");
}
void empty_addons_can_reach_settings() {
    Fixture f; sx::Addons addons(f.env); sx::AddonsContent content;
    addons.set_content(&content); addons.enter();
    move(addons, hui::Direction::left); move(addons, hui::Direction::down);
    expect(addons.rail_focused() && addons.rail_cursor() == 4, "empty Addons page traps navigation");
}
void addons_arrival_keeps_menu_selection() {
    Fixture f; sx::Addons addons(f.env); sx::AddonsContent content;
    addons.set_content(&content); addons.enter();
    move(addons, hui::Direction::left); move(addons, hui::Direction::down);
    for (int i = 0; i < 600; ++i) move(addons, hui::Direction::none);
    content.items.resize(4); addons.refresh();
    move(addons, hui::Direction::none);
    expect(addons.rail_focused() && addons.rail_cursor() == 4, "addon arrival steals menu focus");
    move(addons, hui::Direction::right); move(addons, hui::Direction::right);
    expect(!addons.rail_focused() && addons.cursor_index() == 1, "loaded addons cannot be selected");
}
void populated_pages_keep_normal_navigation() {
    Fixture f; sx::Board board(f.env); sx::BoardContent content;
    sx::Row row; row.key = "catalog"; row.items.resize(3);
    content.rows.push_back(row); board.set_content(&content); board.enter();
    move(board, hui::Direction::right);
    expect(!board.rail_focused() && board.cursor_col() == 1, "home card navigation changed");
    sx::Addons addons(f.env); sx::AddonsContent installed; installed.items.resize(4);
    addons.set_content(&installed); addons.enter();
    move(addons, hui::Direction::right);
    expect(!addons.rail_focused() && addons.cursor_index() == 1, "addon tile navigation changed");
}
void live_tv_rail_and_channel_arrival() {
    Fixture f; sx::Board board(f.env); sx::BoardContent home;
    board.set_content(&home); board.enter(); move(board,hui::Direction::left);
    for(int i=0;i<5;++i)move(board,hui::Direction::down);
    expect(board.rail_cursor()==5,"Live TV tab cannot be reached from Home");
    sx::Addons tv(f.env,sx::Page::livetv); sx::AddonsContent content;
    content.items.resize(1); tv.set_content(&content); tv.enter();
    expect(!tv.rail_focused() && tv.cursor_index()==0,"source management unavailable without channels");
    content.items.resize(10);tv.refresh();move(tv,hui::Direction::right);
    expect(tv.cursor_index()==1,"cannot select an arriving live channel");
    content.items.resize(1);tv.refresh();
    expect(tv.cursor_index()==0,"source/profile change leaves an invalid channel selected");
    move(tv,hui::Direction::left);move(tv,hui::Direction::up);
    expect(tv.rail_focused() && tv.rail_cursor()==4,"cannot return to Settings from Live TV");
}

void iptv_visibility_changes() {
    Fixture f;bool visible=false;f.env.iptv_visible=&visible;
    sx::Board b(f.env);sx::BoardContent empty;b.set_content(&empty);b.enter();move(b,hui::Direction::left);
    for(int i=0;i<5;++i)move(b,hui::Direction::down);
    move(b,hui::Direction::down);expect(b.rail_cursor()==12,"Pick for Me is unreachable while IPTV is hidden");
    move(b,hui::Direction::up);expect(b.rail_cursor()==5,"hidden IPTV tab receives focus");
    visible=true;move(b,hui::Direction::down);expect(b.rail_cursor()==6,"enabled IPTV tab unreachable");
    visible=false;move(b,hui::Direction::none);expect(b.rail_cursor()==0,"removed IPTV tab retains invalid focus");
    move(b,hui::Direction::down);expect(b.rail_cursor()==1,"existing rail changed after hiding IPTV tab");
}


void media_server_visibility_changes() {
    Fixture f;bool iptv=false,servers=true;f.env.iptv_visible=&iptv;f.env.media_servers_visible=&servers;
    sx::Board b(f.env);sx::BoardContent empty;b.set_content(&empty);b.enter();move(b,hui::Direction::left);
    for(int i=0;i<6;++i)move(b,hui::Direction::down);
    expect(b.rail_cursor()==7,"Media Servers cannot be reached with IPTV hidden");
    move(b,hui::Direction::up);expect(b.rail_cursor()==5,"hidden IPTV receives focus moving upward");
    iptv=true;move(b,hui::Direction::down);expect(b.rail_cursor()==6,"IPTV disappears when servers connect");
    move(b,hui::Direction::down);expect(b.rail_cursor()==7,"both optional tabs cannot be reached");
    servers=false;move(b,hui::Direction::none);expect(b.rail_cursor()==0,"disconnected server retains focus");
    sx::Library page(f.env,sx::Page::servers);sx::LibraryContent content;content.filters={{"Server","Choose"},{"Browse","Libraries"},{"Continue watching","Resume"}};
    servers=true;content.items.resize(3);page.set_content(&content);page.enter();move(page,hui::Direction::right);
    expect(page.cursor_index()==1,"media server poster navigation changed");
    move(page,hui::Direction::up);expect(page.filter_cursor()>=0,"media server filters unavailable");
}

void torrent_visibility_combinations() {
    for(int mask=0;mask<8;++mask){
        Fixture f;bool iptv=mask&1,media=mask&2,torrents=mask&4;
        f.env.iptv_visible=&iptv;f.env.media_servers_visible=&media;f.env.torrents_visible=&torrents;
        sx::Board b(f.env);sx::BoardContent empty;b.set_content(&empty);b.enter();move(b,hui::Direction::left);
        for(int i=0;i<5;++i)move(b,hui::Direction::down);
        for(int page=6;page<=8;++page)if(mask&(1<<(page-6))){move(b,hui::Direction::down);expect(b.rail_cursor()==page,"optional tab skipped");}
        for(int page=8;page>=6;--page)if(mask&(1<<(page-6))){expect(b.rail_cursor()==page,"reverse optional navigation failed");move(b,hui::Direction::up);}
        expect(b.rail_cursor()==5,"hidden optional tab took focus");
    }
}

void library_search_controls() {
    Fixture f; sx::Library page(f.env);sx::LibraryContent content;
    content.filters={{"Show","All types"},{"Sort","A-Z"},{"Search","dark"},{"Clear","Search"}};
    content.items.resize(2);page.set_content(&content);page.enter();
    move(page,hui::Direction::up);move(page,hui::Direction::right);move(page,hui::Direction::right);
    expect(page.filter_cursor()==2,"Library Search chip is unreachable");
    move(page,hui::Direction::right);expect(page.filter_cursor()==3,"Clear Search is unreachable");
    content.filters.pop_back();page.refresh();move(page,hui::Direction::none);
    expect(page.filter_cursor()==2,"removing Clear Search leaves an invalid filter selected");
    content.items.clear();page.set_content(&content);move(page,hui::Direction::up);
    move(page,hui::Direction::right);move(page,hui::Direction::right);
    expect(page.filter_cursor()==2,"empty search results trap access to Search");
    move(page,hui::Direction::left);move(page,hui::Direction::left);move(page,hui::Direction::left);
    expect(page.rail_focused(),"empty Library search traps the navigation rail");
}

void picker_controls() {
    Fixture f;sx::PickForMe page(f.env);sx::PickContent content;page.set_content(&content);page.enter();
    expect(page.cursor_index()==5,"picker primary action is not initially focused");
    for(int n=0;n<5;++n)move(page,hui::Direction::up);
    expect(page.cursor_index()==0,"picker source filter is unreachable");
    move(page,hui::Direction::left);expect(page.rail_focused(),"empty picker traps rail navigation");
    move(page,hui::Direction::right);for(int n=0;n<7;++n)move(page,hui::Direction::down);
    expect(page.cursor_index()==7,"picker Reset control is unreachable");
    move(page,hui::Direction::up);content.has_pick=true;content.movie.id="tt1";content.movie.type="movie";
    expect(page.focused_title()&&page.focused_title()->id=="tt1","chosen movie cannot open details");
    content.busy=true;expect(!page.focused_title(),"picker can open an old movie while searching");
    content.busy=false;move(page,hui::Direction::none);expect(page.cursor_index()==6,"picker arrival changes selection");
    hui::InputFrame back;back.pressed=hui::action_bit(hui::Action::back);page.update(back,1.f/60);expect(page.rail_focused(),"picker Back cannot reach navigation");
}

void sports_navigation_combinations() {
    for(int mask=0;mask<32;++mask){
        sx::Rail rail;rail.update(1.f/60,bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8),bool(mask&16));rail.focus(true);
        std::vector<int> expected={0,1,2,3,4,5};for(int i=0;i<4;++i)if(mask&(1<<i))expected.push_back(6+i);
        if(mask&16){expected.push_back(11);}
        expected.push_back(12);
        for(size_t i=1;i<expected.size();++i){rail.move(1);expect(rail.cursor()==expected[i],"visible rail page skipped");}
        rail.move(1);expect(rail.cursor()==expected.back(),"rail moved beyond final page");
        for(size_t i=expected.size()-1;i>0;--i){rail.move(-1);expect(rail.cursor()==expected[i-1],"rail reverse traversal failed");}
        if(mask&8){rail.reset(sx::Page::sports);rail.update(1.f/60,bool(mask&1),bool(mask&2),bool(mask&4),false);expect(rail.cursor()==0,"disabled sports page retained focus");}
        if(mask&16){rail.reset(sx::Page::downloads);rail.update(1.f/60,bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8),false);expect(rail.cursor()==0,"disabled Downloads page retained focus");}
    }
    Fixture f;sx::Addons page(f.env,sx::Page::sports);sx::AddonsContent content;
    sx::Addon a;a.name="first";a.identity="first";sx::Addon b;b.name="chosen";b.identity="chosen";content.items={a,b};
    page.set_content(&content);page.enter();move(page,hui::Direction::right);expect(page.cursor_index()==1,"sports event inaccessible");
    content.items.insert(content.items.begin(),a);page.refresh();expect(page.cursor_index()==2,"schedule refresh changed focused event");
}

void search_field_boundaries() {
    Fixture f;sx::Board board(f.env);sx::BoardContent home;sx::Row row;row.items.resize(1);home.rows={row,row};board.set_content(&home);board.enter();
    expect(board.search_edge(),"Home top row cannot reach Search");move(board,hui::Direction::down);expect(!board.search_edge(),"Home lower row exits to Search");move(board,hui::Direction::up);expect(board.search_edge(),"Home first row not restored");
    move(board,hui::Direction::left);expect(board.search_edge(),"Home rail top cannot reach Search");move(board,hui::Direction::down);expect(!board.search_edge(),"rail lower row exits to Search");
    sx::Library library(f.env);sx::LibraryContent lib;lib.items.resize(13);lib.filters={{"Type","Movies"}};library.set_content(&lib);library.enter();
    expect(!library.search_edge(),"Library bypasses its filters");move(library,hui::Direction::up);expect(library.search_edge(),"Library filters cannot reach Search");move(library,hui::Direction::down);expect(!library.search_edge(),"Library filters retain Search edge");
    lib.filters.clear();library.set_content(&lib);expect(library.search_edge(),"unfiltered Library top row cannot reach Search");move(library,hui::Direction::down);expect(!library.search_edge(),"Library second row exits to Search");
    sx::Discover discover(f.env);sx::DiscoverContent disc;disc.items.resize(8);disc.filters={{"Type","Movies"}};discover.set_content(&disc);discover.enter();move(discover,hui::Direction::up);expect(discover.search_edge(),"Discover filters cannot reach Search");move(discover,hui::Direction::down);expect(!discover.search_edge(),"Discover cards bypass filters");
    disc.items.clear();discover.set_content(&disc);expect(!discover.search_edge(),"empty Discover bypasses its filters");move(discover,hui::Direction::up);expect(discover.search_edge(),"empty Discover filters cannot reach Search");
    lib.items.clear();lib.filters={{"Type","Movies"}};library.set_content(&lib);expect(!library.search_edge(),"empty Library bypasses its filters");move(library,hui::Direction::up);expect(library.search_edge(),"empty Library filters cannot reach Search");
    sx::Addons addons(f.env);sx::AddonsContent list;list.items.resize(7);addons.set_content(&list);addons.enter();expect(addons.search_edge(),"Addons first row cannot reach Search");move(addons,hui::Direction::down);expect(!addons.search_edge(),"Addons second row exits to Search");
    list.guide_grid=true;addons.set_content(&list);expect(addons.search_edge(),"Guide first row cannot reach Search");move(addons,hui::Direction::down);expect(!addons.search_edge(),"Guide second channel exits to Search");
    sx::PickForMe picker(f.env);sx::PickContent pick;picker.set_content(&pick);picker.enter();expect(!picker.search_edge(),"picker action exits to Search");for(int i=0;i<5;++i)move(picker,hui::Direction::up);expect(picker.search_edge(),"picker top filter cannot reach Search");
}
}
int main() {
    const struct { const char* name; void (*run)(); } tests[] = {
        {"search_field_boundaries",search_field_boundaries},
        {"sports_navigation_combinations",sports_navigation_combinations},
        {"picker_controls",picker_controls},
        {"library_search_controls",library_search_controls},
        {"torrent_visibility_combinations",torrent_visibility_combinations},
        {"iptv_visibility_changes",iptv_visibility_changes},
        {"live_tv_rail_and_channel_arrival",live_tv_rail_and_channel_arrival},
        {"media_server_visibility_changes",media_server_visibility_changes},
        {"home_without_catalogs", home_without_catalogs},
        {"home_reload_and_arrival", home_reload_and_arrival},
        {"home_empty_frames_keep_menu_selection", home_empty_frames_keep_menu_selection},
        {"empty_addons_can_reach_settings", empty_addons_can_reach_settings},
        {"addons_arrival_keeps_menu_selection", addons_arrival_keeps_menu_selection},
        {"populated_pages_keep_normal_navigation", populated_pages_keep_normal_navigation},
    };
    int failed = 0;
    for (const auto& test : tests) {
        try { test.run(); std::printf("%s: PASS\n", test.name); }
        catch (const std::exception& e) { ++failed; std::printf("%s: FAIL (%s)\n", test.name, e.what()); }
    }
    std::printf("UI navigation: %zu tests, %d failures\n", sizeof(tests)/sizeof(tests[0]), failed);
    return failed ? 1 : 0;
}
