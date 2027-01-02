// Exercise the production playback expression rather than its source spelling.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "iptv_library.h"
#include <cassert>
#include <string>
static bool parallel(const std::string& type,bool offline=false,bool trailer=false,
                     bool is_usenet=false,const std::string& url="https://example.test/video") {
 struct Item {std::string type;} w_item_{type};
 const bool w_offline_=offline,w_trailer_=trailer;
 struct Result {std::string url;} r{url};
 #include "iptv_parallel_expression.hpp"
}
int main(){
 for(const auto* type:{"movie","series"}) {
  assert(parallel(type));
  assert(!parallel(type,true));
  assert(!parallel(type,false,true));
  assert(!parallel(type,false,false,true));
  assert(!parallel(type,false,false,false,"https://example.test/hlsv2/master.m3u8"));
 }
 for(const auto* type:{"tv","media-video","torrent","iptv-movie","iptv-series"}) {
  assert(!parallel(type));
  assert(!parallel(type,false,false,true));
 }
}
