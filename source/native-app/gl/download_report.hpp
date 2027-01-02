// Privacy-safe, bounded support data. Never includes a path, title, URL or account ID.
#pragma once
#include <cstdint>
#include <iterator>
#include <cstdio>
#include <string>
#include <string_view>
namespace sx::downloads {
enum class Step : uint8_t {
 none,app_path,app_module,app_symbol,app_init,app_query,app_output,
 storage_open,storage_query,storage_invalid,storage_readonly,storage_insufficient,
 index_read,index_write,file_open,file_write,file_flush,file_sync,file_close,
 file_rename,index_commit,file_incomplete,network,app_sysmodule,app_modules,app_import,app_plt
};
enum class CapacityMethod : uint8_t {none,app_content,native_stat,host_stat};
struct Diagnostic {
 Step step=Step::none;
 int32_t result=0;
 int error=0;
 CapacityMethod method=CapacityMethod::none;
 bool available_known=false;
 uint64_t available=0,required=0,policy=0;
};
inline constexpr const char* step_names[]={
 "none","app-path","app-module","app-symbol","app-init","app-query","app-output",
 "storage-open","storage-query","storage-invalid","storage-readonly","storage-insufficient",
 "index-read","index-write","file-open","file-write","file-flush","file-sync","file-close",
 "file-rename","index-commit","file-incomplete","network","app-sysmodule","app-modules","app-import","app-plt"
};
inline const char* step_name(Step step) {
 const auto n=unsigned(step);return n<std::size(step_names)?step_names[n]:"none";
}
inline Step report_step(std::string_view value) {
 for(unsigned n=0;n<std::size(step_names);++n)if(value==step_names[n])return Step(n);
 return Step::none;
}
inline const char* method_name(CapacityMethod method){
 switch(method){case CapacityMethod::app_content:return "app-content";case CapacityMethod::native_stat:return "fstatfs";case CapacityMethod::host_stat:return "statvfs";default:return "none";}
}
inline CapacityMethod report_method(std::string_view s){
 return s=="app-content"?CapacityMethod::app_content:s=="fstatfs"?CapacityMethod::native_stat:s=="statvfs"?CapacityMethod::host_stat:CapacityMethod::none;
}
inline std::string diagnostic_code(const Diagnostic& d) {
 char code[16];std::snprintf(code,sizeof code,"%08X",static_cast<unsigned>(d.result));
 return std::string("DLS1/")+step_name(d.step)+"/"+code+"/e"+std::to_string(d.error>=0&&d.error<=4095?d.error:0);
}
inline std::string diagnostic_text(const Diagnostic& d,std::string_view version={}) {
 const auto safe_version=!version.empty()&&version.size()<=32&&version.find_first_not_of("0123456789.")==version.npos?std::string(version):"development";
 std::string out="Nuvio Max'd "+safe_version+"\n"+diagnostic_code(d)+"\nmethod="+method_name(d.method);
 out+="\navailable_bytes="+(d.available_known?std::to_string(d.available):"unknown");
 out+="\nrequired_bytes="+std::to_string(d.required);
 out+="\npolicy_limit_bytes="+std::to_string(d.policy);
 out+="\nreserve_bytes=268435456";
 return out;
}
}
