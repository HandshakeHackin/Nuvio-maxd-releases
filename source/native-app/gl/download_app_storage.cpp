// Public ABI references and scope are recorded in TESTING-ISSUE37-APP-STORAGE.md.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "download_app_storage.hpp"
#include "download_diagnostics.hpp"
#include "../native/checked_plt_import.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <mutex>
#include <unistd.h>
#ifdef PLATFORM_PS5_NATIVE
extern "C" int sceSysmoduleLoadModule(uint16_t);
extern "C" int sceSysmoduleIsLoaded(uint16_t);
extern "C" int sceAppContentDownloadDataGetAvailableSpaceKb(const sx::downloads::AppContentMount*,uint64_t*);
extern "C" int sceAppContentInitialize(const sx::downloads::AppContentInit*,sx::downloads::AppContentBoot*);
#endif
namespace sx::downloads {
namespace {
constexpr uint32_t not_initialized=0x80d90001u;
// Public AppContent module identifier, shared by the PS5 Sysmodule bindings.
constexpr uint16_t app_content_module=0x00b4;
#ifdef PLATFORM_PS5_NATIVE
void native_imports(AppContentApi& api) {
 // Taking &sceAppContent... creates GLOB_DAT, which the reported title leaves
 // null even after a successful module load. Use loader-managed jump slots.
 const void* query_plt=nullptr;const void* init_plt=nullptr;
 __asm__ volatile("leaq sceAppContentDownloadDataGetAvailableSpaceKb@PLT(%%rip), %0" : "=r"(query_plt));
 __asm__ volatile("leaq sceAppContentInitialize@PLT(%%rip), %0" : "=r"(init_plt));
 api.query=native_import::function<AppContentQuery>(query_plt);
 api.initialize=native_import::function<AppContentInitialize>(init_plt);
}
#endif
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
bool AppStorageAdapter::scan_modules(int& result) {
 if(!ops_.modules){result=-1;return false;}
 std::array<int,128> modules{};std::size_t count=0;
 result=ops_.modules(modules.data(),modules.size(),&count);
 if(result!=0)return false;
 for(std::size_t n=0;n<std::min(count,modules.size());++n)
  if(resolve_handle(modules[n]))return true;
 return false;
}
void AppStorageAdapter::resolve() {
 if(resolved_)return;
 resolved_=true;resolution_=failure(Step::app_module,0,ENOSYS);
 if(ops_.imports) {
  if(!ops_.system_load){resolution_=failure(Step::app_sysmodule,0,ENOSYS);return;}
  const int loaded=ops_.system_load(app_content_module);
  // A duplicate/racing load is usable only when the platform confirms readiness.
  if(loaded!=0 && (!ops_.system_is_loaded || ops_.system_is_loaded(app_content_module)!=0)) {
   resolution_=failure(Step::app_sysmodule,loaded);return;
  }
  AppContentApi api{};ops_.imports(api);
  if(!api.query){resolution_=failure(ops_.plt_imports?Step::app_plt:Step::app_import,0,ENOSYS);return;}
  query_=api.query;init_=api.initialize;return;
 }
 // Legacy resolver retained for historical regression fixtures. Native titles
 // use the checked import path above and never enumerate/resolve module symbols.
 if(!ops_.symbol)return;
 int scan_result=0;
 if(scan_modules(scan_result))return;
 // A successful Sysmodule call returns a status, not a kernel module handle.
 // Rescan even on a nonzero result: another consumer may have loaded it.
 int system_result=0;
 const bool system_attempted=ops_.system_load!=nullptr;
 if(system_attempted) {
  system_result=ops_.system_load(app_content_module);
  if(scan_modules(scan_result))return;
 }
 // Retain the single previous path as an optional compatibility fallback.
 // No caller-supplied paths, unbounded directory search or global dlopen shim.
 if(ops_.load) {
  int started=0;
  const int module=ops_.load("/system/common/lib/libSceAppContent.sprx",0,nullptr,0,nullptr,&started);
  if(module>=0 && started>=0) {
   if(resolve_handle(module))return;
   resolution_.step=Step::app_symbol;return;
  }
  resolution_=failure(Step::app_module,module<0?module:started);
 }
 if(system_attempted) {
  if(system_result!=0)resolution_=failure(Step::app_sysmodule,system_result);
  else if(scan_result!=0)resolution_=failure(Step::app_modules,scan_result);
  else resolution_=failure(Step::app_symbol,0,ENOSYS);
 }
}
StorageInfo AppStorageAdapter::query() {
 resolve();if(!query_)return failed(resolution_);
 const AppContentMount mount{"/download0"};
 uint64_t kib=UINT64_MAX;
 int rc=query_(&mount,&kib);
 if(static_cast<uint32_t>(rc)==not_initialized && !init_attempted_) {
  init_attempted_=true;
  if(!init_)return failed(failure(ops_.imports?(ops_.plt_imports?Step::app_plt:Step::app_import):Step::app_symbol,rc,ENOSYS));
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
 static AppStorageAdapter adapter({nullptr,nullptr,nullptr,sceSysmoduleLoadModule,native_imports,sceSysmoduleIsLoaded,true});
#else
 static AppStorageAdapter adapter({});
#endif
 static std::mutex mutex;std::lock_guard<std::mutex> lock(mutex);
 return adapter.query();
}
}
