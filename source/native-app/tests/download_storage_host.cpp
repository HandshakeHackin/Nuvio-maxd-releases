// Exercise console capacity replies, identity semantics and failed queries.
#include "download_storage.hpp"
#include <cassert>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <algorithm>
#include <string>
#include <vector>
#include <unistd.h>
namespace {int mode=0;unsigned identity=1001;std::vector<std::string> diagnostics;}
extern "C" int nuvio_background_log(const char* line){diagnostics.emplace_back(line);return 1;}
extern "C" unsigned int geteuid() noexcept {return identity;}
extern "C" int _fstatfs(int fd,void* output) {
 assert(fd>=0);
 if(mode==1){errno=EPERM;return -1;}
 if(mode==8)return 0; // Unsupported/stub reply must not look like a full disk.
 const uint32_t version=mode==9?0:0x20030518;
 memcpy(output,&version,4);
 const auto put=[&](size_t at,uint64_t n){memcpy(static_cast<unsigned char*>(output)+at,&n,8);};
 put(8,mode==10?1:0);
 put(16,mode==2?0:4096);
 put(32,mode==4?UINT64_MAX:100000000);
 put(40,mode==4?UINT64_MAX/2:mode==7?0:90000000);
 put(48,mode==3?uint64_t(-1):mode==4?UINT64_MAX/2:mode==5||mode==7?0:mode==6?95000000:250000);
 return 0;
}
int main(){
 using sx::downloads::storage_free_bytes;
 assert(storage_free_bytes(".")==uint64_t(250000)*4096);
 for(int next:{1,2,4,6,8,9}){mode=next;assert(!storage_free_bytes("."));}
 mode=3;assert(storage_free_bytes(".")==0);
 mode=5;assert(storage_free_bytes(".")==0); // Respect non-root reserved blocks.
 identity=0;assert(storage_free_bytes(".")==uint64_t(90000000)*4096);
 mode=3;assert(storage_free_bytes(".")==uint64_t(90000000)*4096);
 mode=7;assert(storage_free_bytes(".")==0); // A genuinely full volume stays full.
 mode=10;assert(storage_free_bytes(".")==0); // Read-only is never writable capacity.
 mode=0;identity=1001;assert(!storage_free_bytes("/missing-nuvio-download-directory"));
 assert(!diagnostics.empty());
 assert(std::any_of(diagnostics.begin(),diagnostics.end(),[](const auto& line){return line.find("stage=privileged_blocks")!=line.npos;}));
 for(const auto& line:diagnostics){assert(line.find("/missing-nuvio")==line.npos);assert(line.find(char(10))==line.npos);}
 std::cout<<"Console storage: native imports, non-root/root block accounting, >340GB capacity, true zero, unavailable/invalid/read-only replies and overflow passed\n";
}
