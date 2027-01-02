// Only UI/async boundaries are faked; production menus and private saving run.
#pragma once
#include "../src/usenet.h"
#include "../gl/stream_result_cache.hpp"
#include <functional>
#include <cassert>
namespace sx {
struct Session {
 bool profile_ready_=true,watching=false,d_open_=false;std::string profile_dir_,d_video_id_;
 ::Stream w_stream_;
 usenet::Settings usenet_settings_;
 std::shared_ptr<usenet::Service> usenet_=std::make_shared<usenet::Service>();
 int usenet_generation_=0;
 StreamResultCache stream_result_cache_;
 std::vector<std::string> rows;std::string title;std::function<void(int)> picked;
 std::function<void(const std::string&)> entered;bool secret=false;int stops=0,reloads=0;
 void open_dropdown(const std::string& t,const std::vector<std::string>& r,int,std::function<void(int)> f){title=t;rows=r;picked=f;}
 void choose(int n){auto f=picked;f(n);}
 void ask_text(const std::function<void(const std::string&)>& f,const std::string& t="",bool s=false){entered=f;title=t;secret=s;}
 void type(const std::string& text){auto f=entered;entered=nullptr;f(text);}
 void say(const std::string&,double=4,bool=false){}
 void watch_stop(bool){watching=false;++stops;usenet_->stop();}
 void detail_preparation_cancel(){}void next_preparation_cancel(){}void refresh_settings(){}
 void detail_reload_streams(){++reloads;}
 template<class T>void bg(std::function<T()> work,std::function<void(T&)> done,bool=false){auto r=work();done(r);}
 void usenet_load();
 bool usenet_save(const usenet::Settings&);
 void usenet_menu();void usenet_provider_menu(size_t);void usenet_indexer_menu(size_t);
};
}
