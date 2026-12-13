#define NUVIO_TEST_REAL_NETWORK 1
#define main lifecycle_test_main
#include "player_lifecycle_host.cpp"
#undef main
extern "C" int console_curl_nonblocking(int){return 0;}
extern "C" int console_curl_resolve_ipv4(const char*,char*,size_t,int){return -1;}
int main(int argc,char** argv) try {
 require(argc==2||argc==3,"live HTTP fixture missing");http_init("");
 Player p;Player::Options o;o.url=std::string(argv[1])+(argc==3?argv[2]:"/live.ts");o.live_tv=true;o.timeshift_bytes=128u<<20;
 p.open(o);run_until(p,[&]{return p.timeshift_active()&&!p.buffering()&&p.position()>4;},30);
 require(p.live_window().ready,"keyframe history available");
 p.set_paused(true);const auto paused=p.position();const auto before=p.live_window().last;
 run_until(p,[&]{return p.live_window().last>before+3;},10);
 require(p.paused()&&std::abs(p.position()-paused)<.1,"pause holds the playback clock while capture advances");
 const int serial=p.picture_serial();p.seek(paused-2);
 run_until(p,[&]{return !p.buffering()&&p.picture_serial()!=serial;},10);
 require(p.paused()&&p.position()<=paused-1.8&&p.position()>=paused-2.1,"paused rewind preserves requested timestamp");
 p.set_paused(false);const auto rewind=p.position();run_until(p,[&]{return p.position()>rewind+.4;});
 p.go_live();run_until(p,[&]{return !p.buffering()&&p.live_window().last-p.position()<3.5;},10);
 require(!p.paused(),"go live resumes");
 const auto start=now_seconds();p.close();require(now_seconds()-start<3,"stop cancels active live capture promptly");
 require(!p.timeshift_active()&&!p.live_window().ready,"close erases history");
 std::cout<<"Production live player: one upstream, pause capture, paused rewind, resume, go live and bounded cancellation passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
