// Fake only the platform API boundary; exercise the actual storage adapter.
#include "download_app_storage.hpp"
#include <cassert>
#include <cerrno>
#include <cstdlib>
#include <cstring>
using namespace sx::downloads;
extern "C" int sceKernelGetModuleList(int* out,size_t cap,size_t* count) {assert(cap>=1);out[0]=42;*count=1;return 0;}
extern "C" int sceKernelLoadStartModule(const char*,size_t,const void*,unsigned,const void*,int*) {return -2;}
namespace {
int query(const AppContentMount* mount,uint64_t* out) {
 assert(std::strcmp(mount->path,"/download0")==0);
 const char* mode=std::getenv("NUVIO_TEST_APP_SPACE");
 if(mode && std::strcmp(mode,"unknown")==0)return int(0x80d90004u);
 if(mode && std::strcmp(mode,"untouched")==0)return 0;
 *out=mode && std::strcmp(mode,"zero")==0?0:16ull*1024*1024;return 0;
}
}
extern "C" int sceKernelDlsym(int module,const char* name,void** out) {
 assert(module==42);*out=nullptr;
 if(std::strcmp(name,"sceAppContentDownloadDataGetAvailableSpaceKb")==0) {
  auto fn=&query;static_assert(sizeof fn==sizeof *out);std::memcpy(out,&fn,sizeof fn);return 0;
 }
 return -2;
}
#ifndef NUVIO_TEST_STAT_PROVIDED
extern "C" int _fstatfs(int,void*) {errno=EPERM;return -1;}
#endif
