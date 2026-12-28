#include "search_keyboard_view.hpp"
#include <cassert>
#include <iostream>
using namespace sx::search_keyboard;
int main(){
 const auto width=[](std::string_view s){return float(decode(s).size())*10;};
 auto view=[&](const std::string& s,float cap=1000){return viewport(s,cap,width,width);};
 auto p=view("");assert(p.text.empty()&&p.caret==0&&!p.clipped);
 p=view("Dune ");assert(p.text=="Dune "&&p.caret==50);
 p=view("Dune  ");assert(p.caret==60);
 p=view("12345678901234567890 ",70);assert(p.clipped&&p.text=="567890 "&&p.caret==70);
 for(const auto* text:{"Amélie ","中文 ","にほんご ","한글 ","A😀 "}) {
  p=view(text,50);assert(!decode(p.text).empty()&&p.caret<=50);
 }
 auto rtl=bidi_caret_line("שלום ");assert(!rtl.visual.empty()&&rtl.caret==0);
 rtl=bidi_caret_line("العربية ");assert(rtl.caret==0);
 rtl=bidi_caret_line("שָ");assert(rtl.caret==0);
 rtl=bidi_caret_line("نُ");assert(rtl.caret==0);
 rtl=bidi_caret_line("Movie שלום");assert(rtl.caret>0&&rtl.caret<rtl.visual.size());
 p=view("Movie שלום",70);assert(p.clipped&&p.caret<=70);
 p=view("abc éx",20);assert(!p.text.empty()&&!bidi_combining_mark(decode(p.text).front()));
 p=view("éx",20);assert(p.text=="x");
 State state;assert(state.caret_visible());
 for(int n=0;n<3;++n)state.tick_caret(.25f);
 assert(!state.caret_visible()&&state.caret_visible(true));
 state.append(U' ');state.tick_caret(.01f);assert(state.caret_visible());
 for(int n=0;n<3;++n)state.tick_caret(.25f);
 state.erase();state.tick_caret(.01f);assert(state.caret_visible());
 state.text="PS5 keyboard result ";state.tick_caret(.01f);assert(state.caret_visible());
 const auto before=state.text;p=view(state.text,30);assert(state.text==before&&p.clipped);
 std::cout<<"Search caret: blink/reset/reduced motion, spaces, clipped suffix, UTF-8, combining marks, CJK, Hangul and RTL boundaries passed\n";
}
