// Official SIMKL shapes: paused media omits runtime, image IDs are relative.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "tracking.h"
#include "watch_sync.h"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <sys/stat.h>
namespace {
struct SimklResumeFake {
 int details=0;bool fail_details=false;json paused,library;
 SimklResumeFake(){
  paused=json::array({
   {{"id",1},{"progress",25},{"paused_at","2026-12-20T10:00:00Z"},{"type","movie"},{"movie",{{"title","Paused film"},{"ids",{{"simkl",101},{"imdb","tt100"}}}}}},
   {{"id",2},{"progress",50},{"paused_at","2026-12-20T10:01:00Z"},{"type","episode"},{"show",{{"title","Paused show"},{"ids",{{"simkl",202},{"imdb","tt200"}}}}},{"episode",{{"season",1},{"number",2}}}},
   {{"id",3},{"progress",25},{"paused_at","2026-12-20T10:02:00Z"},{"type","movie"},{"anime",{{"title","Anime film"},{"anime_type","movie"},{"ids",{{"simkl",303},{"imdb","tt300"}}}}}},
   {{"id",4},{"progress",50},{"runtime",24},{"paused_at","2026-12-20T10:03:00Z"},{"type","episode"},{"anime",{{"anime_type","tv"},{"ids",{{"simkl",606},{"imdb","tt606"}}}}},{"episode",{{"season",1},{"number",55},{"tvdb_season",2},{"tvdb_number",4}}}},
   {{"id",5},{"progress",50},{"runtime",24},{"type","episode"},{"anime",{{"anime_type","tv"},{"ids",{{"simkl",666},{"imdb","tt666"}}}}},{"episode",{{"season",1},{"number",55}}}},
   {{"id",6},{"progress",999},{"movie",{{"ids",{{"simkl",777},{"imdb","tt777"}}}}}}
  });
  library={{"movies",json::array({
   {{"movie",{{"title","Library film"},{"runtime",110},{"poster","70/badc0ffee"},{"ids",{{"simkl",999},{"imdb","tt999"}}}}}},
   {{"movie",{{"title","Invalid image"},{"poster","../escape"},{"ids",{{"simkl",998},{"imdb","tt998"}}}}}}
  })},{"shows",json::array({
   {{"status","watching"},{"last_watched_at","2026-12-19T12:00:00Z"},{"next_to_watch","S01E03"},{"watched_episodes_count",1},{"show",{{"runtime",42},{"poster","20/abcdef1234"},{"ids",{{"simkl",202},{"imdb","tt200"}}}}}},
   {{"status","watching"},{"last_watched_at","2026-12-19T11:00:00Z"},{"next_to_watch","S02E01"},{"watched_episodes_count",3},{"total_episodes_count",12},{"not_aired_episodes_count",1},{"show",{{"title","Next show"},{"runtime",45},{"poster","40/abcdef4567"},{"ids",{{"simkl",404},{"imdb","tt400"}}}}}},
   {{"status","watching"},{"last_watched_at","2026-12-19T10:00:00Z"},{"next_to_watch","S01E11"},{"watched_episodes_count",10},{"total_episodes_count",11},{"not_aired_episodes_count",1},{"show",{{"ids",{{"simkl",505},{"imdb","tt500"}}}}}}
  })},{"anime",json::array()}};
 }
 HttpResponse operator()(const std::string& url,const std::string* body,const std::vector<std::string>&){
  assert(!body);json out;
  if(url.find("/sync/activities")!=std::string::npos)out={{"all","2026-12-20T11:00:00Z"},{"movies",{{"playback","2026-12-20T11:00:00Z"}}}};
  else if(url.find("/sync/playback")!=std::string::npos)out=paused;
  else if(url.find("/sync/all-items")!=std::string::npos)out=library;
  else {
   ++details;if(fail_details)return {503,"private response body must not escape","","",0};
   const auto at=url.rfind('/'),end=url.find('?',at);const auto id=std::stoll(url.substr(at+1,end-at-1));
   const std::string imdb=id==101?"tt100":id==303?"tt300":"tt"+std::to_string(id);
   out={{"title","Public details"},{"runtime",id==101?120:id==303?100:90},{"poster","10/abcdef123456"},{"ids",{{"simkl",id},{"imdb",imdb}}}};
  }
  return {200,out.dump(),"","",0};
 }
};
void setup_simkl(const std::string& dir){
 std::filesystem::create_directories(dir);
 json state={{"version",1},{"library","simkl"},{"progress","simkl"},{"accounts",{{"simkl",{{"verified",true},{"client_id","fixture"},{"access_token","simkl_at_fixture"},{"refresh_token","simkl_rt_fixture"},{"expires_at",double(now_epoch_ms())/1000+86400}}}}}};
 assert(save_json(dir+"/tracking.json",state));
}
const json& by_id(const json& rows,const std::string& id){for(const auto& row:rows)if(jstr(row,"content_id")==id)return row;assert(false);return rows;}
}
void simkl_resume_cases(const std::string& root){
 using tracking::Store;const auto dir=root+"/simkl-resume";setup_simkl(dir);SimklResumeFake fake;
 const auto transport=[&](const auto& u,const auto* b,const auto& h){return fake(u,b,h);};
 Store store(dir,transport);json items,rows;std::string error;
 assert(store.library(items,error));
 bool image=false,invalid=false;for(const auto& item:items){if(jstr(item,"_id")=="tt999")image=jstr(item,"poster")=="https://simkl.in/posters/70/badc0ffee_m.jpg";if(jstr(item,"_id")=="tt998")invalid=jstr(item,"poster").empty();}
 assert(image&&invalid);
 assert(store.progress(rows,error)&&rows.size()==5&&fake.details==2);
 assert(by_id(rows,"tt100")["duration"]==7200000&&by_id(rows,"tt100")["position"]==1800000);
 assert(by_id(rows,"tt200")["video_id"]=="tt200:1:2"&&by_id(rows,"tt200")["position"]==1260000);
 assert(by_id(rows,"tt300")["content_type"]=="movie"&&by_id(rows,"tt300")["video_id"]=="tt300");
 assert(by_id(rows,"tt606")["video_id"]=="tt606:2:4");
 assert(by_id(rows,"tt400")["next_video_id"]=="tt400:2:1"&&by_id(rows,"tt400")["duration"]==0);
 for(const auto& row:rows)assert(jstr(row,"content_id")!="tt500"&&jstr(row,"content_id")!="tt666"&&jstr(row,"content_id")!="tt777");
 json state;assert(load_json(dir+"/tracking.json",state));const auto cache=jobj(state,"simkl_playback_metadata").dump();
 assert(cache.find("simkl_at_")==std::string::npos&&cache.find("Authorization")==std::string::npos);
 fake.details=0;Store again(dir,transport);assert(again.progress(rows,error)&&fake.details==0);
 json merged=json::array();apply_watch_progress(merged,rows);
 bool next=false;for(const auto& item:merged)if(jstr(item,"_id")=="tt400"){next=true;assert(item["state"]["nuvioUpNext"]=="tt400:2:1"&&item["state"]["nuvioCompleted"]==false&&item["state"]["timeOffset"]==0);}
 assert(next);apply_watch_progress(merged,json::array());for(const auto& item:merged)assert(!jobj(item,"state").contains("nuvioUpNext"));
 // Real local duration can retain resume when the public detail service fails.
 state.erase("simkl_playback_metadata");assert(save_json(dir+"/tracking.json",state));
 assert(save_json(dir+"/progress-simkl.json",{{"items",{{"tt100",{{"video_id","tt100"},{"duration",7200}}},{"tt300",{{"video_id","tt300"},{"duration",6000}}}}}}));
 fake.fail_details=true;fake.details=0;Store offline_metadata(dir,transport);assert(offline_metadata.progress(rows,error)&&rows.size()==5&&fake.details==0);
 // No invented duration or partial snapshot when all metadata is unavailable.
 const auto unavailable=root+"/simkl-unavailable";setup_simkl(unavailable);SimklResumeFake failed;failed.library=nullptr;failed.paused=json::array({fake.paused[0]});failed.fail_details=true;
 Store missing(unavailable,[&](const auto& u,const auto* b,const auto& h){return failed(u,b,h);});
 rows=json::array({{{"sentinel",true}}});assert(!missing.progress(rows,error)&&rows[0].contains("sentinel")&&error.find("metadata")!=std::string::npos&&error.find("private")==std::string::npos);
 // Bound enrichment and cache it across independent Store instances.
 const auto bounded=root+"/simkl-bounded";setup_simkl(bounded);SimklResumeFake many;many.library=nullptr;many.paused=json::array();
 for(int i=0;i<12;++i)many.paused.push_back({{"id",i+20},{"progress",25},{"paused_at","2026-12-20T10:00:00Z"},{"movie",{{"ids",{{"simkl",10000+i},{"imdb","tt"+std::to_string(10000+i)}}}}}});
 const auto batch=[&](const auto& u,const auto* b,const auto& h){return many(u,b,h);};
 Store first(bounded,batch);assert(first.progress(rows,error)&&many.details==8&&rows.size()==8);
 many.details=0;Store second(bounded,batch);assert(second.progress(rows,error)&&many.details==4&&rows.size()==12);
 setup_simkl(root+"/simkl-other-profile");many.details=0;Store other(root+"/simkl-other-profile",batch);assert(other.progress(rows,error)&&many.details==8);
 std::atomic<bool> cancelled{true};many.details=0;Store stopped(bounded,batch,&cancelled);assert(!stopped.progress(rows,error)&&many.details==0);
 struct stat st{};assert(stat((dir+"/tracking.json").c_str(),&st)==0&&(st.st_mode&0777)==0600);
 std::cout<<"SIMKL resume: official missing-runtime shapes, safe poster IDs, cached bounded details, Next Up without duplicate/future episodes, anime mapping, metadata outages and profile isolation passed\n";
}
