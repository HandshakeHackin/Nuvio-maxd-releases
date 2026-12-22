#include "live_timeshift.h"
#include "live_recovery.hpp"
#include "connection_health.h"
extern "C" {
#include <libavcodec/packet.h>
}
#include <curl/curl.h>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <chrono>
void require(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}
int main(int argc,char** argv) try {
 AVPacket* in=av_packet_alloc();AVPacket* out=av_packet_alloc();
 require(av_new_packet(in,1024)==0,"packet allocation");memset(in->data,42,1024);
 in->stream_index=2;in->flags=AV_PKT_FLAG_KEY;in->pts=22;in->dts=20;in->duration=2;
 auto* side=av_packet_new_side_data(in,AV_PKT_DATA_STRINGS_METADATA,8);require(side,"side data allocation");memset(side,17,8);
 LiveTimeshift history(12000,600,8);
 for(int n=0;n<20;++n)require(history.append(in,{double(n),double(n),true}),"bounded append");
 const auto w=history.snapshot();require(w.ready&&w.bytes<=12000&&w.packets<=8&&w.first>=12,"byte/packet bounds");
 require(history.read(out)==LiveTimeshift::Read::expired,"evicted paused cursor reported");
 double t=-100;require(history.seek(t)&&t==w.first,"expired timestamp clamps to oldest keyframe");
 require(history.read(out)==LiveTimeshift::Read::packet&&out->data[0]==42&&out->pts==22&&out->dts==20&&out->stream_index==2&&out->duration==2,"payload and timing roundtrip");
 require(out->side_data_elems==1&&out->side_data[0].data[0]==17,"codec side data roundtrip");av_packet_unref(out);
 t=1000;require(history.seek(t)&&t==w.last-1,"go live clamps to retained edge");
 require(history.append(in,{1,1,true}),"discontinuity append");require(history.read(out)==LiveTimeshift::Read::expired,"timestamp discontinuity resets decoder cursor");
 t=1;require(history.seek(t)&&history.read(out)==LiveTimeshift::Read::packet,"seek after discontinuity");av_packet_unref(out);
 LiveTimeshift timed(1u<<20,2);for(int n=0;n<10;++n)require(timed.append(in,{double(n),double(n),true}),"time bounded append");require(timed.snapshot().last-timed.snapshot().first<=2,"duration cap");
 LiveTimeshift keys(1u<<20);
 for(int n=0;n<8;++n){in->flags=n%3==0?AV_PKT_FLAG_KEY:0;in->pts=n;require(keys.append(in,{double(n),double(n),true}),"GOP append");}
 t=4.2;require(keys.seek(t)&&keys.read(out)==LiveTimeshift::Read::packet&&out->pts==3,"rewind starts at preceding keyframe");av_packet_unref(out);
 require(keys.append(in,{3600,3600,false}),"future subtitle append");require(keys.snapshot().last==7,"future subtitle does not move live edge or evict video history");
 LiveTimeshift delayed;in->flags=AV_PKT_FLAG_KEY;
 require(delayed.append(in,{0,-0.1,true}),"initial reordered video keyframe");in->flags=0;
 require(delayed.append(in,{0.2,0.1,true})&&delayed.snapshot().ready&&delayed.snapshot().first==0,"negative initial DTS must not discard the first keyframe");
 std::atomic<bool> cancel{false};std::atomic<int> captured{0};LiveTimeshift worker;
 worker.start([&](AVPacket* p,LiveTimeshift::Stamp& s){std::this_thread::sleep_for(std::chrono::milliseconds(2));av_packet_ref(p,in);s={double(captured),double(captured),true};++captured;return 0;},&cancel);
 for(int n=0;n<200&&captured<4;++n)std::this_thread::sleep_for(std::chrono::milliseconds(2));
 require(captured>=4,"capture progresses independently of paused reader");cancel=true;worker.join();require(worker.snapshot().ended,"capture cancellation joins");
 av_packet_free(&in);av_packet_free(&out);
 json state={{"smart_recovery",true},{"sources",json::array()}};
 std::vector<live_tv::Channel> channels;
 for(int n=0;n<8;++n){live_tv::Channel c;c.id=std::to_string(n);c.name=n==0?"News HD":"News SD";c.url="https://example.invalid/"+std::to_string(n);c.headers={"Authorization: private"};c.guide_country="us";channels.push_back(c);}
 auto choices=live_recovery::candidates(state,"one",channels,channels[0]);require(choices.size()==3&&choices[0].headers==channels[1].headers,"bounded recovery preserves exact headers");
 state["smart_recovery"]=false;require(live_recovery::candidates(state,"one",channels,channels[0]).empty(),"recovery opt-in");state["smart_recovery"]=true;
 const bool hidden=true;require(live_channel_prefs::set(state,"one",live_channel_prefs::key("one",channels[1]),nullptr,&hidden),"hidden setting");
 channels[2].guide_country="gb";channels[3].name="News +1";channels[4].epg_id="different";channels[0].epg_id="news";channels[5].url=channels[0].url;
 choices=live_recovery::candidates(state,"one",channels,channels[0]);require(choices.size()==2&&choices[0].id=="6"&&choices[1].id=="7","hidden, country, guide ID, timeshift variant and duplicate excluded");
 require(live_recovery::buffer_mb(json{{"timeshift_mb",999999}})==0&&!live_recovery::valid(json{{"timeshift_mb",999999}}),"invalid budget rejected");
 const std::vector<long> statuses{200,302,401,404,405,503};
 const std::vector<connection_health::Status> expected{connection_health::Status::reachable,connection_health::Status::redirect,connection_health::Status::authentication,connection_health::Status::missing,connection_health::Status::unsupported,connection_health::Status::server};
 std::vector<connection_health::Endpoint> endpoints;for(unsigned n=0;n<30;++n)endpoints.push_back({connection_health::Kind::tv,n+1,"https://private.invalid/token-secret.m3u"});
 unsigned calls=0;
 auto results=connection_health::check(endpoints,nullptr,[&](const auto& q,const auto*) {require(q.method=="HEAD"&&q.limit<=1024&&q.timeout_ms<=5000,"probe bounded and metadata-only");feature_http::Response r;r.status=statuses[calls++%statuses.size()];r.body="credential-secret";return r;});
 require(results.size()==24&&calls==24,"check count cap");for(size_t n=0;n<expected.size();++n)require(results[n].status==expected[n],"status classification");
 auto report=connection_health::report(results);require(report.find("secret")==std::string::npos&&report.find("private.invalid")==std::string::npos,"report excludes endpoint/payload");
 cancel=true;calls=0;results=connection_health::check(endpoints,&cancel,[&](const auto&,const auto*){++calls;return feature_http::Response{};});require(calls==0&&results[0].status==connection_health::Status::cancelled,"cancel skips transport");
 for(auto code:{CURLE_COULDNT_RESOLVE_HOST,CURLE_OPERATION_TIMEDOUT,CURLE_PEER_FAILED_VERIFICATION}) {
  results=connection_health::check({endpoints[0]},nullptr,[&](const auto&,const auto*){feature_http::Response r;r.transport_code=code;r.error="token-secret";return r;});
  require(results[0].status==(code==CURLE_COULDNT_RESOLVE_HOST?connection_health::Status::dns:code==CURLE_OPERATION_TIMEDOUT?connection_health::Status::timeout:connection_health::Status::tls),"DNS/TLS/timeout distinguished");
 }
 if(argc==2) {
  http_init("");std::vector<connection_health::Endpoint> real;
  for(size_t n=0;n<statuses.size();++n)real.push_back({connection_health::Kind::tv,unsigned(n+1),std::string(argv[1])+"/"+std::to_string(statuses[n])+"?private=secret"});
  results=connection_health::check(real,nullptr);for(size_t n=0;n<expected.size();++n)require(results[n].status==expected[n],"real HTTP check");
 }
 std::cout<<"Live reliability: packet retention, keyframes, pause capture, reset, cancellation, recovery policy, HTTP classifications and private report passed\n";
 return 0;
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
