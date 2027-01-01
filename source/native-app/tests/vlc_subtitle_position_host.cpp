#include "vlc_subtitle_position_boundary.h"
#include <cassert>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <iostream>
namespace {position_object player{},input{},outputs[2]{};bool active=true,fail=false;size_t count=2;}
extern "C" int var_Type(void* p,const char* key){assert(std::strcmp(key,"sub-margin")==0);return static_cast<position_object*>(p)->known;}
extern "C" int var_Create(void* p,const char*,int type){assert(type==(VLC_VAR_INTEGER|VLC_VAR_DOINHERIT));auto& o=*static_cast<position_object*>(p);o.known=1;++o.creates;return 0;}
extern "C" int var_SetInteger(void* p,const char* key,int64_t margin){assert(std::strcmp(key,"sub-margin")==0);static_cast<position_object*>(p)->margin=int(margin);return 0;}
extern "C" input_thread_t* libvlc_get_input_thread(libvlc_media_player_t* p){assert(p==&player);return active?&input:nullptr;}
extern "C" void vlc_object_release(void* p){++static_cast<position_object*>(p)->releases;}
extern "C" int input_Control(input_thread_t* p,int query,...){
 assert(p==&input&&query==INPUT_GET_VOUTS);if(fail)return -1;
 va_list args;va_start(args,query);auto list=va_arg(args,vout_thread_t***);auto n=va_arg(args,size_t*);va_end(args);
 *n=count;*list=count?static_cast<vout_thread_t**>(std::malloc(count*sizeof(vout_thread_t*))):nullptr;
 for(size_t i=0;i<count;++i)(*list)[i]=&outputs[i];return 0;
}
int main(){
 assert(nuvio_vlc_set_subtitle_margin(nullptr,0)==-1);
 assert(nuvio_vlc_set_subtitle_margin(&player,217)==-1);
 active=false;assert(nuvio_vlc_set_subtitle_margin(&player,-86)==-1&&player.margin==-86);
 active=true;assert(nuvio_vlc_set_subtitle_margin(&player,-86)==0);
 assert(player.creates==1&&input.creates==1&&input.releases==1);
 for(const auto& o:outputs)assert(o.margin==-86&&o.releases==1);
 assert(nuvio_vlc_set_subtitle_margin(&player,108)==0);
 for(const auto& o:outputs)assert(o.margin==108&&o.releases==2);
 assert(player.creates==1&&input.creates==1);
 fail=true;assert(nuvio_vlc_set_subtitle_margin(&player,0)==-1&&input.releases==3);
 fail=false;count=0;assert(nuvio_vlc_set_subtitle_margin(&player,0)==-1&&input.releases==4);
 std::cout<<"VLC subtitle margin: missing input, live vouts, replacement inheritance, bounded values and held-reference cleanup passed\n";
}
