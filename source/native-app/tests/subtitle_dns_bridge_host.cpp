#include "../native/console_curl.h"
#include <arpa/inet.h>
#include <atomic>
#include <cstring>
#include <iostream>
#include <map>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

static std::mutex lock;
static std::map<int,std::string> pools,resolvers;
static std::set<std::string> used_names;
static std::atomic<int> ids{10},mode{0},pool_calls{0},pool_frees{0},resolver_frees{0},queries{0};
static thread_local bool caller=false;
static void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
// The SDK names these standard functions with a leading double underscore.
extern "C" int __inet_pton(int family,const char* text,void* address){return inet_pton(family,text,address);}
extern "C" const char* __inet_ntop(int family,const void* address,char* text,socklen_t size){return inet_ntop(family,address,text,size);}
extern "C" int sceNetPoolCreate(const char* name,int bytes,int flags) {
    require(caller && bytes==16*1024 && flags==0,"native DNS allocated from another thread or changed pool bounds");
    ++pool_calls;if(mode==1)return -1;
    std::lock_guard<std::mutex> held(lock);require(used_names.insert(name).second,"concurrent native DNS reused a pool name");
    int id=ids++;pools[id]=name;return id;
}
extern "C" int sceNetPoolDestroy(int id) {
    std::lock_guard<std::mutex> held(lock);require(pools.erase(id)==1,"native DNS double-freed or leaked a pool");++pool_frees;return 0;
}
extern "C" int sceNetResolverCreate(const char* name,int pool,int flags) {
    require(caller && flags==0,"native resolver allocated on another thread");
    if(mode==2)return -1;
    std::lock_guard<std::mutex> held(lock);require(pools.at(pool)==name,"native resolver attached to the wrong pool");
    int id=ids++;resolvers[id]=name;return id;
}
extern "C" int sceNetResolverDestroy(int id) {
    std::lock_guard<std::mutex> held(lock);require(resolvers.erase(id)==1,"native DNS double-freed a resolver");++resolver_frees;return 0;
}
extern "C" int sceNetResolverStartNtoa(int id,const char*,struct in_addr* out,int timeout,int retries,int flags) {
    require(caller && timeout>0 && timeout<=2500000 && retries==1 && flags==0,"native DNS query lost its bounded caller-thread execution");
    {std::lock_guard<std::mutex> held(lock);require(resolvers.count(id)==1,"native DNS used an invalid resolver");}
    ++queries;if(mode==3)return -1;
    require(inet_pton(AF_INET,"203.0.113.7",out)==1,"fixture address failed");return 0;
}
int main() try {
    caller=true;char address[16]{};
    require(console_curl_resolve_ipv4("127.0.0.1",address,sizeof(address),5000)==0 && std::string(address)=="127.0.0.1" && pool_calls==0,"numeric address unexpectedly needed DNS");
    require(console_curl_resolve_ipv4("subtitles.invalid",address,sizeof(address),5000)==0 && std::string(address)=="203.0.113.7","native DNS answer not returned");
    require(pool_frees==1 && resolver_frees==1,"successful native DNS leaked resources");
    for(int failure=1;failure<=3;++failure) {
        mode=failure;int p=pool_frees,r=resolver_frees;
        require(console_curl_resolve_ipv4("subtitles.invalid",address,sizeof(address),5000)!=0 && address[0]=='\0',"native DNS failure returned a stale address");
        require(pool_frees==p+(failure>1) && resolver_frees==r+(failure>2),"native DNS failure leaked resources");
    }
    mode=0;int calls=pool_calls;
    const std::string long_name(254,'x');
    require(console_curl_resolve_ipv4(nullptr,address,16,1)!=0,"null name accepted");
    require(console_curl_resolve_ipv4("",address,16,1)!=0,"empty name accepted");
    require(console_curl_resolve_ipv4(long_name.c_str(),address,16,1)!=0,"oversized name accepted");
    require(console_curl_resolve_ipv4("x",nullptr,16,1)!=0,"null output accepted");
    require(console_curl_resolve_ipv4("x",address,15,1)!=0,"short output accepted");
    require(console_curl_resolve_ipv4("x",address,16,0)!=0,"zero deadline accepted");
    require(console_curl_resolve_ipv4("x",address,16,5001)!=0,"unbounded deadline accepted");
    require(pool_calls==calls,"invalid request allocated native resources");
    std::vector<std::thread> workers;
    for(int n=0;n<16;++n)workers.emplace_back([] {caller=true;char text[16];require(console_curl_resolve_ipv4("parallel.invalid",text,sizeof(text),1)==0,"parallel DNS failed");});
    for(auto& worker:workers)worker.join();
    require(pools.empty() && resolvers.empty() && queries==18,"native DNS resources/call counts inconsistent");
    std::cout<<"Native subtitle DNS bridge: caller thread, numeric addresses, 7 invalid requests, 3 allocation/query failures, cleanup, budgets and 16 concurrent unique pools passed\n";
    return 0;
} catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
