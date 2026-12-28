// Private app log when available; stderr for standalone host fixtures.
#pragma once
#include <cstdarg>
#include <cstdio>
extern "C" int nuvio_background_log(const char*) __attribute__((weak));
namespace sx::downloads {
inline void download_log(const char* format,...) __attribute__((format(printf,1,2)));
inline void download_log(const char* format,...) {
 char line[512];
 va_list args;va_start(args,format);vsnprintf(line,sizeof(line),format,args);va_end(args);
 if(nuvio_background_log&&nuvio_background_log(line))return;
 fprintf(stderr,"%s\n",line);
}
}
