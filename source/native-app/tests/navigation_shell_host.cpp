#include "audio/cues.hpp"
#include "navigation_shell_boundary.hpp"
#include <cassert>
#include <iostream>
using hui::Action;using hui::Direction;
static hui::InputFrame press(Action a){hui::InputFrame f;f.pressed=hui::action_bit(a);return f;}
int main(){
 sx::Shell shell;shell.top_focused_=true;
 for(size_t n=0;n<sx::top_navigation::tabs(true,true,true,true).size();++n)assert(shell.route_top_navigation(press(Action::page_next)));
 assert(shell.page_==0); // visits every enabled section exactly once
 for(auto page:{sx::Page::livetv,sx::Page::torrents}){shell.go_page(int(page));assert(!shell.route_top_navigation(press(Action::page_prev)));shell.top_focused_=true;shell.top_page_=int(page);assert(shell.route_top_navigation(press(Action::page_prev))&&shell.top_focused_);}
 for(auto screen:{sx::Shell::Screen::detail,sx::Shell::Screen::person}){shell.screen_=screen;assert(!shell.route_top_navigation(press(Action::page_next)));}
 shell.go_page(0);shell.top_focused_=true;hui::InputFrame right;right.nav=Direction::right;assert(shell.route_top_navigation(right)&&shell.top_page_==10);
 assert(shell.route_top_navigation(press(Action::confirm))&&shell.screen_==sx::Shell::Screen::search&&shell.s_.searches==1);
 assert(shell.route_top_navigation(press(Action::page_next))&&shell.page_==1&&!shell.s_.search_open&&shell.s_.closes>0);
 shell.s_.iptv_visible=shell.s_.media_visible=shell.s_.torrents_visible=shell.s_.sports_visible=false;shell.go_page(5);
 shell.top_focused_=true;shell.top_page_=5;shell.route_top_navigation(press(Action::page_next));assert(shell.page_==3); // disabled tabs skipped
 shell.s_.top_navigation=false;assert(!shell.route_top_navigation(press(Action::page_next))&&!shell.top_focused_);
 shell.s_.top_navigation=true;shell.go_page(10);shell.route_search(press(Action::back),.016f);assert(shell.page_==0&&!shell.s_.search_open);
 shell.go_page(2);shell.screen_=sx::Shell::Screen::search;shell.s_.search_open=true;shell.route_search(press(Action::back),.016f);assert(shell.page_==2&&!shell.s_.search_open);
 shell.go_page(10);shell.top_focused_=true;shell.top_page_=10;shell.route_top_navigation(press(Action::back));assert(shell.page_==0&&!shell.s_.search_open);
 shell.s_.downloads_visible=true;shell.go_page(3);shell.top_focused_=true;shell.top_page_=3;
 assert(shell.route_top_navigation(press(Action::page_prev))&&shell.page_==int(sx::Page::downloads));
 assert(shell.route_top_navigation(press(Action::page_next))&&shell.page_==3);
 shell.s_.top_navigation=false;int focuses=0;
 hui::InputFrame up;up.nav=Direction::up;hui::InputFrame down;down.nav=Direction::down;
 for(int page:{0,1,2,3,4,5,6,7,8,9,11,12}){
     shell.go_page(page);shell.search_focused_=false;
     assert(shell.route_search_focus(up)&&shell.search_focused_);++focuses;
     assert(shell.route_search_focus(down)&&!shell.search_focused_&&shell.page_==page);
 }
 shell.screen_=sx::Shell::Screen::search;
 assert(shell.route_search_focus(up)&&shell.search_focused_);++focuses;
 const int searches=shell.s_.searches;
 assert(shell.route_search_focus(press(Action::confirm))&&!shell.search_focused_&&shell.s_.searches==searches+1);
 shell.go_page(0);shell.board_.edge=false;assert(!shell.route_search_focus(up));
 shell.board_.edge=true;up.nav_repeat=true;assert(!shell.route_search_focus(up));up.nav_repeat=false;
 assert(shell.route_search_focus(up));assert(shell.route_search_focus(press(Action::back))&&!shell.search_focused_);
 shell.s_.top_navigation=true;shell.top_focused_=true;assert(shell.route_search_focus(up)&&!shell.top_focused_);
 assert(shell.route_search_focus(down)&&shell.top_focused_);
 shell.top_focused_=false;assert(!shell.route_search_focus(up));
 for(auto screen:{sx::Shell::Screen::detail,sx::Shell::Screen::person}){shell.screen_=screen;assert(!shell.route_search_focus(up));}
 shell.screen_=sx::Shell::Screen::page;shell.s_.watching=true;shell.search_focused_=true;
 assert(!shell.route_search_focus(up)&&!shell.search_focused_);
 std::cout<<"D-pad Search focus: "<<focuses<<" page/result routes, OK, Down/Back restoration, repeat, top navigation and playback/detail guards passed\n";
 std::cout<<"Production shell navigation: complete tab traversal, Search activation, Downloads, hidden sections, result cleanup and Live TV/torrent/detail shortcut preservation passed\n";
}
