// SPDX-License-Identifier: GPL-3.0-or-later
#include "download_storage.hpp"
#include "download_diagnostics.hpp"
#include <array>
#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#ifdef PLATFORM_PS5_NATIVE
// Imported libkernel wrappers; never use the SDK's raw statfs/fstatfs calls.
extern "C" int nuvio_imported_fstatfs(int,void*) __asm__("_fstatfs");
extern "C" unsigned int nuvio_imported_geteuid() __asm__("geteuid");
#else
#include <sys/statvfs.h>
#endif
namespace sx::downloads {
#ifdef PLATFORM_PS5_NATIVE
namespace {
struct Prefix {
 uint32_t version,type;
 uint64_t flags,block_size,io_size,blocks,free;
 int64_t available;
};
static_assert(sizeof(Prefix)==56);
void diagnostic(const char* stage,int code,int result,const Prefix& info) {
 // Numeric status only; never print paths, mount names, account IDs or URLs.
 download_log("[downloads] storage_query stage=%s errno=%d result=%d version=%u block_size=%llu blocks=%llu free_blocks=%llu available_blocks=%lld",
  stage,code,result,info.version,(unsigned long long)info.block_size,
  (unsigned long long)info.blocks,(unsigned long long)info.free,(long long)info.available);
}
}
#endif
std::optional<uint64_t> storage_free_bytes(const std::string &directory) {
#ifdef PLATFORM_PS5_NATIVE
 const int fd=open(directory.c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK);
 if(fd<0){diagnostic("open",errno, -1,{});return std::nullopt;}
 alignas(16) std::array<unsigned char,4096> raw{};
 errno=0;
 const int result=nuvio_imported_fstatfs(fd,raw.data());
 int code=errno;
 if((static_cast<unsigned>(result)&0xffff0000u)==0x80020000u)
  code=static_cast<unsigned>(result)&0xffffu;
 close(fd);
 Prefix info{};std::memcpy(&info,raw.data(),sizeof info);
 if(result!=0){diagnostic("query",code?code:EIO,result,info);return std::nullopt;}
 const auto size=info.block_size;
 if(info.version!=0x20030518u || !info.blocks || size<512 || size>(1u<<20) ||
    (size&(size-1)) || info.free>info.blocks ||
    (info.available>=0 && uint64_t(info.available)>info.free)) {
  diagnostic("capacity",EIO,result,info);return std::nullopt;
 }
 if(info.flags&1u){diagnostic("readonly",EROFS,result,info);return uint64_t(0);}
 // f_bavail excludes privileged/reserved blocks. Native homebrew can run as
 // uid 0; use f_bfree for that actual identity, never assume elevated access.
 const bool privileged=nuvio_imported_geteuid()==0;
 const auto count=privileged?info.free:uint64_t(info.available>0?info.available:0);
 if(privileged && info.available<=0 && info.free) {
  static std::atomic<bool> logged{false};
  if(!logged.exchange(true))diagnostic("privileged_blocks",0,result,info);
 }
#else
 struct statvfs info{};
 if(statvfs(directory.c_str(),&info)!=0 || !info.f_frsize) {
  download_log("[downloads] storage_query stage=query errno=%d",errno?errno:EIO);
  return std::nullopt;
 }
 if(info.f_flag&ST_RDONLY)return uint64_t(0);
 const auto size=uint64_t(info.f_frsize);
 const auto count=uint64_t(geteuid()==0?info.f_bfree:info.f_bavail);
#endif
 if(count>UINT64_MAX/size) {
  download_log("[downloads] storage_query stage=overflow errno=%d",EOVERFLOW);
  return std::nullopt;
 }
 return count*size;
}
}
