// Public API ABI, loader, error and capacity semantics (no console required).
#include "download_app_storage.hpp"
#include <algorithm>
#include <cassert>
#include <cerrno>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <vector>
using namespace sx::downloads;
namespace {
int mode=0,loads=0,queries=0,inits=0,symbols=0,system_calls=0,scans=0,import_reads=0,loaded_checks=0;bool initialized=false,system_loaded=false;
std::vector<std::string> logs;
int query(const AppContentMount* mount,uint64_t* out) {
 ++queries;assert(std::strcmp(mount->path,"/download0")==0);assert(*out==UINT64_MAX);
 if((mode==4||mode==5||mode==6||mode==7||mode==26||mode==27||mode==28)&&!initialized)return int(0x80d90001u);
 if(mode==8||mode==31)return int(0x80d90002u);
 if(mode==9||mode==29)return 0;
 *out=mode==10||mode==33?UINT64_MAX/1024+1:mode==11||mode==30?0:12ull*1024*1024;
 return 0;
}
int init(const AppContentInit* a,AppContentBoot* b) {
 ++inits;
 for(auto c:a->reserved)assert(c==0);
 for(size_t n=0;n<sizeof *b;++n)assert(reinterpret_cast<unsigned char*>(b)[n]==0);
 if(mode==5||mode==28)return -33;
 if(mode!=7)initialized=true;
 return 0;
}
int modules(int* list,size_t cap,size_t* count) {
 assert(cap==128);++scans;
 if(mode>=13) {
  std::fill(list,list+cap,7);*count=mode==19?256:1;
  if(system_loaded)list[mode==19?127:0]=42;
  if(mode==16 && system_loaded)return -71;
  if(mode==18)return -72;
  return 0;
 }
 list[0]=42;*count=1;
 return mode==1||mode==2?-1:0;
}
int load(const char* path,size_t args,const void* arg,unsigned flags,const void* opt,int* start) {
 ++loads;assert(std::strcmp(path,"/system/common/lib/libSceAppContent.sprx")==0);
 assert(!args&&!arg&&!flags&&!opt);*start=0;
 if(mode>=13)return mode==18||mode==21?42:int(0x80020002u);
 return mode==2?-22:42;
}
int symbol(int module,const char* name,void** out) {
 ++symbols;assert(module==42||module==7);*out=nullptr;
 if(mode==22)return 0; // Native-style lookup can report success with no address.
 if(module==7 || mode==17)return -55;
 if(mode==3)return -44;
 if(std::strcmp(name,mode==12?"Gl6w5i0JokY":"sceAppContentDownloadDataGetAvailableSpaceKb")==0) {
  auto fn=&query;std::memcpy(out,&fn,sizeof fn);return 0;
 }
 if(mode!=6 && std::strcmp(name,mode==12?"R9lA82OraNs":"sceAppContentInitialize")==0) {
  auto fn=&init;std::memcpy(out,&fn,sizeof fn);return 0;
 }
 return -45;
}
int system_load(uint16_t id) {
 assert(id==0x00b4);++system_calls;
 if(mode>=22){system_loaded=mode!=23;return mode==23||mode==24||mode==35?int(0x805a1001u):0;}
 system_loaded=mode!=15 && mode!=21;
 return mode==14||mode==15||mode==21?int(0x805a1001u):0;
}
int system_is_loaded(uint16_t id) {
 assert(id==0x00b4);++loaded_checks;return system_loaded?0:-11;
}
void imports(AppContentApi& api) {
 ++import_reads;assert(system_loaded);
 if(mode!=25)api.query=&query;
 if(mode!=27)api.initialize=&init;
}
void reset() {
 loads=queries=inits=symbols=system_calls=scans=import_reads=loaded_checks=0;
 initialized=system_loaded=false;
}
void direct_case(bool legacy=false) {
 reset();
 AppContentOps ops{modules,load,symbol,system_load,imports,system_is_loaded};
 if(mode==32)ops.system_load=nullptr;
 if(mode==35)ops.system_is_loaded=nullptr;
 AppStorageAdapter adapter(ops);
 const auto result=adapter.query();
 if(legacy) {
  assert(!result.available && result.diagnostic.step==Step::app_symbol);
  assert(result.diagnostic.result==0 && result.diagnostic.error==ENOSYS);
  assert(import_reads==0 && symbols>0 && system_calls==1);
  std::cout<<"Reproduced unchanged 1.0.1.18 app-symbol/00000000/ENOSYS (e78 on PS5) with runtime lookup unavailable\n";
  return;
 }
 const bool success=mode==22||mode==24||mode==26||mode==30;
 assert(bool(result.available)==success);
 if(success)assert(*result.available==(mode==30?0:12ull*1024*1024*1024));
 else {
  const auto step=mode==23||mode==32||mode==35?Step::app_sysmodule:
   mode==25||mode==27?Step::app_import:mode==28?Step::app_init:
   mode==29||mode==33?Step::app_output:Step::app_query;
  assert(result.diagnostic.step==step);
 }
 assert(scans==0 && symbols==0 && loads==0); // No runtime lookup or fallback.
 assert(import_reads==(mode==23||mode==32||mode==35?0:1));
 assert(loaded_checks==(mode==23||mode==24?1:0));
 assert(system_calls==(mode==32?0:1));
 if(mode==26)assert(inits==1 && queries==2);
 if(mode==27||mode==31)assert(inits==0 && queries==1);
 if(mode==28)assert(inits==1 && queries==1);
 const int calls=system_calls,reads=import_reads,checks=loaded_checks,init_calls=inits;
 adapter.query();
 assert(system_calls==calls && import_reads==reads && loaded_checks==checks && inits==init_calls);
}
void loader_case(bool legacy=false) {
 loads=queries=inits=symbols=system_calls=scans=0;initialized=system_loaded=false;
 AppStorageAdapter adapter({modules,load,symbol,system_load});
 const auto result=adapter.query();
 if(legacy) {
  assert(!result.available && result.diagnostic.step==Step::app_module);
  assert(uint32_t(result.diagnostic.result)==0x80020002u && system_calls==0);
  std::cout<<"Reproduced reporter DLS1/app-module/80020002/e0 with unchanged 1.0.1.17 loader\n";
  return;
 }
 const bool success=mode==13||mode==14||mode==18||mode==19||mode==21;
 assert(bool(result.available)==success);
 if(success)assert(*result.available==12ull*1024*1024*1024);
 else {
  const auto step=mode==15?Step::app_sysmodule:mode==16?Step::app_modules:Step::app_symbol;
  assert(result.diagnostic.step==step);
 }
 const auto resolved_symbols=symbols;adapter.query();
 assert(symbols==resolved_symbols && system_calls==1 && scans<=2 && loads<=1);
 if(mode==13||mode==14||mode==19)assert(loads==0);
}
}
extern "C" int nuvio_background_log(const char* line){logs.emplace_back(line);return 1;}
int main() {
 if(std::getenv("NUVIO_TEST_EXPECT_APP_SYMBOL_LEGACY")){mode=22;direct_case(true);return 0;}
 if(std::getenv("NUVIO_TEST_EXPECT_APP_LOADER_LEGACY")){mode=13;loader_case(true);return 0;}
 for(mode=0;mode<=12;++mode) {
  loads=queries=inits=symbols=0;initialized=false;
  AppStorageAdapter adapter({modules,load,symbol});
  const auto a=adapter.query();
  if(mode==0||mode==1||mode==4||mode==11||mode==12) {
   assert(a.available && *a.available==(mode==11?0:12ull*1024*1024*1024));
   assert(a.diagnostic.method==CapacityMethod::app_content);
   assert(a.diagnostic.available_known);
  }else{
   assert(!a.available);
   const auto expected=mode==2?Step::app_module:mode==3||mode==6?Step::app_symbol:
    mode==5?Step::app_init:mode==9||mode==10?Step::app_output:Step::app_query;
   assert(a.diagnostic.step==expected);
  }
  const auto before=symbols;adapter.query();assert(symbols==before && loads<=1 && inits<=1);
  if(mode==8)assert(inits==0); // Parameter errors are not initialization requests.
  if(mode==7)assert(queries==3 && inits==1); // One initialization/retry, then stop.
 }
 for(mode=13;mode<=21;++mode)if(mode!=20)loader_case();
 for(mode=22;mode<=35;++mode)if(mode!=34)direct_case();
 AppStorageAdapter missing({});assert(!missing.query().available);
 assert(app_storage_path("/download0/nuvio")&&!app_storage_path("/download00/nuvio"));
 for(const auto& path:{"/download00/nuvio","/download0/../other","/download0//nuvio"})assert(!app_storage_info(path).available);
 Diagnostic d;d.step=Step::app_query;d.result=int32_t(0x80d90004u);d.error=13;
 const auto report=diagnostic_text(d,"1.0.1.19");
 assert(report.find("DLS1/app-query/80D90004/e13")!=report.npos);
 assert(report.find("available_bytes=unknown")!=report.npos);
 for(const auto& line:logs){assert(line.find("/download")==line.npos);assert(line.find("://")==line.npos);}
 std::cout<<"Native imports: unavailable runtime lookup, success/null addresses, loader failure, already-loaded service, lazy initialization, missing init, sentinel/overflow, zero, parameter errors and bounded caching passed\n";
 std::cout<<"System loader: fixed-path ENOENT recovery, status vs handle, race, unavailable/missing exports, rescan failure, oversized module list and bounded compatibility fallback passed\n";
 std::cout<<"AppContent: KiB conversion, true zero, missing module/export, initialization, parameter errors, untouched/overflow output, bounded resolution and private diagnostics passed\n";
}
