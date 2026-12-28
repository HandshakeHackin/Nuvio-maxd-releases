// Search-only viewport: the logical append position stays visible; input is never modified.
#pragma once
#include "search_keyboard.hpp"
#include "bidi.h"
#include <cmath>
namespace sx::search_keyboard {
struct Viewport { std::string text; float caret=0; bool clipped=false; };
template<class Measure,class VisualMeasure>
Viewport viewport(const std::string& value,float width,Measure measure,VisualMeasure visual_measure) {
 Viewport out;auto points=decode(value);
 const auto encode=[](std::u32string_view p){std::string s;for(auto cp:p)s+=utf8(cp);return s;};
 out.text=encode(points);
 width=std::isfinite(width)?std::max(0.0f,width):0;
 while(!points.empty() && measure(out.text)>width) {
  points.erase(points.begin());
  // Keep a clipped viewport from beginning in a combining/emoji joiner sequence.
  while(!points.empty() && (bidi_combining_mark(points.front())||points.front()==0x200d)) {
   const bool join=points.front()==0x200d;points.erase(points.begin());
   if(join&&!points.empty())points.erase(points.begin());
  }
  out.clipped=true;out.text=encode(points);
 }
 const auto line=bidi_caret_line(out.text);
 out.caret=std::clamp(float(visual_measure(std::string_view(line.visual).substr(0,line.caret))),0.0f,width);
 return out;
}
}
