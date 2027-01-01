// Fake only the platform API boundary; exercise the actual storage adapter.
#include "download_app_storage.hpp"
#include <cassert>
#include <cerrno>
#include <cstdlib>
#include <cstring>
using namespace sx::downloads;
namespace {bool app_system_loaded=false;}
extern "C" int sceKernelGetModuleList(int* out,size_t cap,size_t* count) {
 assert(!std::getenv("NUVIO_TEST_APP_IMPORTS_ONLY"));
 assert(cap>=1);const bool system=std::getenv("NUVIO_TEST_APP_LOADER_SYSTEM")!=nullptr;
 out[0]=!system||app_system_loaded?42:7;*count=1;return 0;
}
extern "C" int sceSysmoduleLoadModule(uint16_t id) {assert(id==0x00b4);app_system_loaded=true;return 0;}
extern "C" int sceSysmoduleIsLoaded(uint16_t id) {assert(id==0x00b4);return app_system_loaded?0:-1;}
extern "C" int sceKernelLoadStartModule(const char*,size_t,const void*,unsigned,const void*,int*) {
 assert(!std::getenv("NUVIO_TEST_APP_IMPORTS_ONLY"));return int(0x80020002u);
}
namespace {
int query(const AppContentMount* mount,uint64_t* out) {
 assert(std::strcmp(mount->path,"/download0")==0);
 const char* mode=std::getenv("NUVIO_TEST_APP_SPACE");
 if(mode && std::strcmp(mode,"unknown")==0)return int(0x80d90004u);
 if(mode && std::strcmp(mode,"untouched")==0)return 0;
 *out=mode && std::strcmp(mode,"zero")==0?0:mode && std::strcmp(mode,"512mib")==0?512ull*1024:16ull*1024*1024;return 0;
}
}
extern "C" int sceKernelDlsym(int module,const char* name,void** out) {
 assert(!std::getenv("NUVIO_TEST_APP_IMPORTS_ONLY"));
 assert(module==42||module==7);*out=nullptr;if(module==7)return -2;
 if(std::strcmp(name,"sceAppContentDownloadDataGetAvailableSpaceKb")==0) {
  auto fn=&query;static_assert(sizeof fn==sizeof *out);std::memcpy(out,&fn,sizeof fn);return 0;
 }
 return -2;
}
extern "C" int sceAppContentDownloadDataGetAvailableSpaceKb(const AppContentMount* mount,uint64_t* out) {
 assert(app_system_loaded);return query(mount,out);
}
extern "C" int sceAppContentInitialize(const AppContentInit* init,AppContentBoot* boot) {
 assert(app_system_loaded && init && boot);return 0;
}
#ifndef NUVIO_TEST_STAT_PROVIDED
extern "C" int _fstatfs(int,void*) {errno=EPERM;return -1;}
#endif
