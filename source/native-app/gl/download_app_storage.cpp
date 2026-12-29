// Public ABI references and scope are recorded in TESTING-ISSUE37-APP-STORAGE.md.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "download_app_storage.hpp"
#include "download_diagnostics.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <mutex>
#include <unistd.h>
#ifdef PLATFORM_PS5_NATIVE
extern "C" int sceKernelGetModuleList(int*,std::size_t,std::size_t*);
extern "C" int sceKernelLoadStartModule(const char*,std::size_t,const void*,unsigned,const void*,int*);
extern "C" int sceKernelDlsym(int,const char*,void**);
#endif
namespace sx::downloads {
namespace {
constexpr uint32_t not_initialized=0x80d90001u;
Diagnostic failure(Step step,int32_t rc,int code=0) {
 Diagnostic d;d.step=step;d.result=rc;d.error=code;d.method=CapacityMethod::app_content;return d;
}
StorageInfo failed(Diagnostic d) {
 download_log("[downloads] app_storage stage=%s result=%d errno=%d",step_name(d.step),d.result,d.error);
 return {std::nullopt,d};
}
bool validate_path(const std::string& path,int& code) {
 if(path.empty()||path.size()>4096||path.find('\0')!=path.npos ||
    !(path=="/download0"||path.starts_with("/download0/"))){code=EINVAL;return false;}
 std::size_t at=1;unsigned depth=0;
 while(at<=path.size()) {
  const auto slash=path.find('/',at),end=slash==path.npos?path.size():slash;
  const auto part=path.substr(at,end-at);
  if(part.empty()||part=="."||part==".."||++depth>32){code=EINVAL;return false;}
  const int fd=open(path.substr(0,end).c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK);
  if(fd<0){code=errno?errno:EIO;return false;}
  close(fd);
  if(slash==path.npos)break;
  at=slash+1;
 }
 return true;
}
}
bool AppStorageAdapter::resolve_handle(int module) {
 if(!ops_.symbol)return false;
 void* symbol=nullptr;
 int rc=ops_.symbol(module,"sceAppContentDownloadDataGetAvailableSpaceKb",&symbol);
 if(rc!=0||!symbol){symbol=nullptr;rc=ops_.symbol(module,"Gl6w5i0JokY",&symbol);}
 if(rc!=0||!symbol){resolution_=failure(Step::app_symbol,rc,ENOSYS);return false;}
 static_assert(sizeof(query_)==sizeof(symbol));
 std::memcpy(&query_,&symbol,sizeof symbol);
 symbol=nullptr;
 rc=ops_.symbol(module,"sceAppContentInitialize",&symbol);
 if(rc!=0||!symbol){symbol=nullptr;rc=ops_.symbol(module,"R9lA82OraNs",&symbol);}
 if(rc==0&&symbol)std::memcpy(&init_,&symbol,sizeof symbol);
 return true;
}
void AppStorageAdapter::resolve() {
 if(resolved_)return;
 resolved_=true;resolution_=failure(Step::app_module,0,ENOSYS);
 if(!ops_.symbol)return;
 if(ops_.modules) {
  std::array<int,128> modules{};std::size_t count=0;
  if(ops_.modules(modules.data(),modules.size(),&count)==0)
   for(std::size_t n=0;n<std::min(count,modules.size());++n)if(resolve_handle(modules[n]))return;
 }
 if(!ops_.load)return;
 int started=0;
 const int module=ops_.load("/system/common/lib/libSceAppContent.sprx",0,nullptr,0,nullptr,&started);
 if(module<0||started<0){resolution_=failure(Step::app_module,module<0?module:started);return;}
 if(!resolve_handle(module))resolution_.step=Step::app_symbol;
}
StorageInfo AppStorageAdapter::query() {
 resolve();if(!query_)return failed(resolution_);
 const AppContentMount mount{"/download0"};
 uint64_t kib=UINT64_MAX;
 int rc=query_(&mount,&kib);
 if(static_cast<uint32_t>(rc)==not_initialized && !init_attempted_) {
  init_attempted_=true;
  if(!init_)return failed(failure(Step::app_symbol,rc,ENOSYS));
  const AppContentInit init{};AppContentBoot boot{};
  const int initialized=init_(&init,&boot);
  if(initialized!=0)return failed(failure(Step::app_init,initialized));
  kib=UINT64_MAX;rc=query_(&mount,&kib);
 }
 if(rc!=0)return failed(failure(Step::app_query,rc));
 if(kib==UINT64_MAX||kib>UINT64_MAX/1024)return failed(failure(Step::app_output,rc,EOVERFLOW));
 Diagnostic d;d.method=CapacityMethod::app_content;d.available_known=true;d.available=kib*1024;
 return {d.available,d};
}
bool app_storage_path(const std::string& path) {
 return path=="/download0"||path.starts_with("/download0/");
}
StorageInfo app_storage_info(const std::string& directory) {
 int code=0;if(!validate_path(directory,code))return failed(failure(Step::app_path,-1,code));
#ifdef PLATFORM_PS5_NATIVE
 static AppStorageAdapter adapter({sceKernelGetModuleList,sceKernelLoadStartModule,sceKernelDlsym});
#else
 static AppStorageAdapter adapter({});
#endif
 static std::mutex mutex;std::lock_guard<std::mutex> lock(mutex);
 return adapter.query();
}
}
