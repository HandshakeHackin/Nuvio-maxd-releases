// Scoped read-only AppContent adapter; native imports are obtained only after module load.
#pragma once
#include "download_report.hpp"
#include <cstddef>
#include <optional>
#include <string>
namespace sx::downloads {
struct StorageInfo {std::optional<uint64_t> available;Diagnostic diagnostic;};
struct AppContentMount {char path[16];};
struct AppContentInit {unsigned char reserved[32];};
struct AppContentBoot {unsigned char reserved[4];uint32_t attributes;unsigned char rest[32];};
static_assert(sizeof(AppContentMount)==16&&sizeof(AppContentInit)==32&&sizeof(AppContentBoot)==40);
using AppContentQuery=int(*)(const AppContentMount*,uint64_t*);
using AppContentInitialize=int(*)(const AppContentInit*,AppContentBoot*);
struct AppContentApi {AppContentQuery query=nullptr;AppContentInitialize initialize=nullptr;};
struct AppContentOps {
 int (*modules)(int*,std::size_t,std::size_t*)=nullptr;
 int (*load)(const char*,std::size_t,const void*,unsigned,const void*,int*)=nullptr;
 int (*symbol)(int,const char*,void**)=nullptr;
 int (*system_load)(uint16_t)=nullptr;
 void (*imports)(AppContentApi&)=nullptr;
 int (*system_is_loaded)(uint16_t)=nullptr;
 bool plt_imports=false;
};
class AppStorageAdapter {
public:
 explicit AppStorageAdapter(AppContentOps ops):ops_(ops){}
 StorageInfo query();
private:
 using Query=AppContentQuery;
 using Init=AppContentInitialize;
 AppContentOps ops_;
 Query query_=nullptr;
 Init init_=nullptr;
 bool resolved_=false,init_attempted_=false;
 Diagnostic resolution_;
 bool resolve_handle(int);
 bool scan_modules(int&);
 void resolve();
};
bool app_storage_path(const std::string&);
StorageInfo app_storage_info(const std::string&);
}
