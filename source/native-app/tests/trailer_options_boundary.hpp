// Compile the production fallback with only account/UI edges held here.
#pragma once
#include "overlays.hpp"
#include "i18n.hpp"
#include "util.h"
#include <atomic>
#include <functional>
#include <memory>
namespace sx {
struct Session {
 bool profile_ready_=true,d_open_=true,watching=false,resuming_=false,sign_in_open=false;
 unsigned profile_generation_=1;int d_meta_gen_=1,tries=0;std::shared_ptr<std::atomic<bool>> d_cancel_=std::make_shared<std::atomic<bool>>(false);
 SignInState sign_in;
 struct {std::string title,message;std::vector<std::string> options;bool wide=false;} dropdown;
 std::function<void(int)> chosen;std::string notice;
 bool detail_trailer_unavailable(const std::string&);
 void detail_trailers(){++tries;}
 void say(const std::string& s,double,bool){notice=s;}
 void open_dropdown(const std::string& title,const std::vector<std::string>& options,int,std::function<void(int)> callback){dropdown.title=title;dropdown.options=options;chosen=std::move(callback);}
 void pick(int n){auto fn=std::move(chosen);chosen=nullptr;if(fn)fn(n);}
};
}
