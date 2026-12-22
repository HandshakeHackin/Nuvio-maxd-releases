// Real pinned libcurl/TLS. Deny actual resolver pthread creation while curl is
// performing; the production console route must work without creating one.
#include "http.h"
#include "../native/console_curl.h"
#include <curl/curl.h>
#include <atomic>
#include <chrono>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <map>
#include <mutex>
#include <pthread.h>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

static std::string mode;
static std::atomic<bool> cancelled{false},finished{false};
static std::atomic<int> denied_threads{0},lookups{0},transfers{0};
static std::atomic<int> media_active{0},media_passed{0};
static thread_local bool deny_resolver_thread=false;
static std::mutex calls_mutex;
static std::map<std::string,int> names;
static void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}

extern "C" int console_curl_nonblocking(int){return 0;}
extern "C" int console_curl_resolve_ipv4(const char* name,char* address,size_t size,int budget) {
    require(size>=16 && budget>0 && budget<=5000,"native lookup budget/buffer invalid");
    ++lookups;
    int count;
    {std::lock_guard<std::mutex> lock(calls_mutex);count=++names[name];}
    if(mode=="dns-failure" || (mode=="dns-retry" && count==1))return -1;
    if(mode=="cancel-dns") {cancelled=true;return -1;}
    std::strcpy(address,mode=="connect-retry" && count==1?"127.0.0.2":"127.0.0.1");
    return 0;
}
extern "C" int __real_pthread_create(pthread_t*,const pthread_attr_t*,void*(*)(void*),void*);
extern "C" int __wrap_pthread_create(pthread_t* thread,const pthread_attr_t* attrs,void*(*entry)(void*),void* data) {
    if(deny_resolver_thread) {
        if(++denied_threads==1)std::cerr<<"TEST: curl resolver pthread creation denied\n";
        return EAGAIN;
    }
    return __real_pthread_create(thread,attrs,entry,data);
}
extern "C" CURLcode __real_curl_easy_perform(CURL*);
extern "C" CURLcode __wrap_curl_easy_perform(CURL* handle) {
    ++transfers;deny_resolver_thread=true;
    const auto result=__real_curl_easy_perform(handle);
    deny_resolver_thread=false;return result;
}

static void media_download(const std::string& url,const char* ca) {
    CURLU* parsed=curl_url();
    curl_url_set(parsed,CURLUPART_URL,url.c_str(),0);
    curl_url_set(parsed,CURLUPART_PATH,"/media",0);
    curl_url_set(parsed,CURLUPART_QUERY,nullptr,0);
    char *target=nullptr,*host=nullptr,*port=nullptr;
    curl_url_get(parsed,CURLUPART_URL,&target,0);
    curl_url_get(parsed,CURLUPART_HOST,&host,0);
    curl_url_get(parsed,CURLUPART_PORT,&port,CURLU_DEFAULT_PORT);
    std::string entry=std::string(host)+":"+port+":127.0.0.1";
    curl_slist* resolved=curl_slist_append(nullptr,entry.c_str());
    CURL* handle=curl_easy_init();
    size_t bytes=0;bool active=false;
    curl_easy_setopt(handle,CURLOPT_URL,target);
    curl_easy_setopt(handle,CURLOPT_CAINFO,ca);
    curl_easy_setopt(handle,CURLOPT_RESOLVE,resolved);
    curl_easy_setopt(handle,CURLOPT_RANGE,"0-1638399");
    curl_easy_setopt(handle,CURLOPT_TIMEOUT_MS,6000L);
    curl_easy_setopt(handle,CURLOPT_NOSIGNAL,1L);
    curl_easy_setopt(handle,CURLOPT_HEADERDATA,&active);
    curl_easy_setopt(handle,CURLOPT_HEADERFUNCTION,+[](char* p,size_t a,size_t b,void* context)->size_t {
        auto& seen=*static_cast<bool*>(context);const size_t n=a*b;
        if(!seen && std::string(p,n).find(" 206 ")!=std::string::npos){seen=true;++media_active;}
        return n;
    });
    curl_easy_setopt(handle,CURLOPT_WRITEDATA,&bytes);
    curl_easy_setopt(handle,CURLOPT_WRITEFUNCTION,+[](char*,size_t a,size_t b,void* context)->size_t {
        *static_cast<size_t*>(context)+=a*b;return a*b;
    });
    const auto result=curl_easy_perform(handle);
    if(active)--media_active;
    if(result==CURLE_OK && bytes==1638400)++media_passed;
    curl_easy_cleanup(handle);curl_slist_free_all(resolved);
    curl_free(target);curl_free(host);curl_free(port);curl_url_cleanup(parsed);
}

int main(int argc,char** argv) try {
    require(argc==4,"mode, URL and test CA required");mode=argv[1];http_init(argv[3]);
    std::vector<std::thread> media;
    if(mode=="busy-playback") {
        for(int n=0;n<6;++n)media.emplace_back([&]{media_download(argv[2],argv[3]);});
        for(int n=0;n<300 && media_active<6;++n)std::this_thread::sleep_for(std::chrono::milliseconds(10));
        if(media_active!=6) {for(auto& thread:media)thread.join();require(false,"six playback transfers did not overlap");}
    }
    if(mode=="pre-cancel")cancelled=true;
    // The old path must fail promptly rather than spend a minute trying to
    // start a resolver worker. New direct-DNS requests finish before this guard.
    const auto cancel_after=mode=="cancel-transfer"?200:1500;
    std::thread timer([&] {
        for(int ms=0;ms<cancel_after && !finished;ms+=10)std::this_thread::sleep_for(std::chrono::milliseconds(10));
        if(!finished)cancelled=true;
    });
    const auto start=std::chrono::steady_clock::now();
    auto result=http_get_subtitle(argv[2],&cancelled);
    finished=true;timer.join();
    const double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    for(auto& thread:media)thread.join();
    if(mode=="pre-cancel" || mode=="cancel-dns" || mode=="cancel-transfer") {
        require(result.error=="cancelled" && elapsed<3,"native subtitle cancellation failed");
        require(transfers==(mode=="cancel-transfer"?1:0),"cancelled DNS started a transfer");
    } else if(mode=="dns-failure") {
        require(!result.ok() && lookups==2 && transfers==0,"native DNS failure retry bound changed");
    } else if(mode=="bad-ca" || mode=="bad-host") {
        require(!result.ok() && transfers==1 && lookups==1,"TLS verification was bypassed or retried");
    } else if(mode=="http-error") {
        require(!result.ok() && result.status==503 && transfers==1,"HTTP error retried as DNS failure");
    } else if(mode=="unsafe-redirect") {
        require(!result.ok() && transfers==1 && lookups==1,"unsafe subtitle redirect followed");
    } else if(mode=="redirect-limit") {
        require(!result.ok() && transfers==9 && lookups==1,"redirect limit or per-request DNS cache changed");
    } else if(mode=="oversized") {
        require(!result.ok() && result.error=="Subtitle file is too large" && result.body.size()<=8u*1024*1024,"native decompression limit failed");
        require(transfers==1,"oversized native subtitle retried");
    } else {
        require(result.ok() && result.body=="1\n00:00:01,000 --> 00:00:03,000\nCaption\n","native subtitle download failed with resolver threads unavailable");
        require(!cancelled,"native subtitle exhausted guard deadline");
        if(mode=="busy-playback")require(lookups==1 && transfers==7 && media_passed==6,"subtitle request disrupted parallel playback transfers");
        else if(mode=="cross-host" || mode=="auth-redirect")require(lookups==2 && transfers==2,"redirect host was not resolved on the console route");
        else if(mode=="dns-retry")require(lookups==2 && transfers==1,"fresh native DNS retry failed");
        else if(mode=="connect-retry")require(lookups==2 && transfers==2,"connect retry did not refresh DNS");
        else if(mode=="relative")require(lookups==1 && transfers==2,"relative redirect did not reuse this request's DNS answer");
        else require(lookups==1 && transfers==1,"unexpected native request count");
    }
    require(denied_threads==0,"subtitle download still attempted to create a curl resolver worker");
    require(result.error.find("private")==std::string::npos,"native failure exposed a private URL");
    std::cout<<"Native subtitle DNS: "<<mode<<" passed (lookups="<<lookups<<", transfers="<<transfers<<")\n";
    return 0;
} catch(const std::exception& error) {std::cerr<<"FAIL: "<<error.what()<<" (native lookups="<<lookups<<", transfers="<<transfers<<", resolver pthreads denied="<<denied_threads<<")\n";return 1;}
