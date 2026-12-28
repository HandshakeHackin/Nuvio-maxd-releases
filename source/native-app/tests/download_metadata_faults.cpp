// Test-only model of an unavailable pathname metadata API.
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
extern "C" int __real_lstat(const char*,struct stat*);
extern "C" int __real_fstat(int,struct stat*);
extern "C" int __wrap_lstat(const char* path,struct stat* value) {
  if(std::getenv("NUVIO_TEST_BLOCK_LSTAT") && std::strstr(path,"/video-downloads")) {
    errno=ENOSYS;return -1;
  }
  return __real_lstat(path,value);
}
extern "C" int __wrap_fstat(int fd,struct stat* value) {
  if(std::getenv("NUVIO_TEST_FAIL_DOWNLOAD_FSTAT")) {
    char name[64],target[4096];
    snprintf(name,sizeof name,"/proc/self/fd/%d",fd);
    const auto n=readlink(name,target,sizeof(target)-1);
    if(n>0){target[n]=0;if(std::strstr(target,"/video-downloads")){errno=EACCES;return -1;}}
  }
  return __real_fstat(fd,value);
}

extern "C" int __real_statvfs(const char*,struct statvfs*);
extern "C" unsigned int __real_geteuid();
extern "C" unsigned int __wrap_geteuid() {
 const char* value=std::getenv("NUVIO_TEST_STORAGE_UID");
 return value?unsigned(std::strtoul(value,nullptr,10)):__real_geteuid();
}
extern "C" int __wrap_statvfs(const char* path,struct statvfs* value) {
 const char* mode=std::getenv("NUVIO_TEST_STORAGE_MODE");
 if(!mode||!std::strstr(path,"/video-downloads"))return __real_statvfs(path,value);
 if(!std::strcmp(mode,"unknown")){errno=EPERM;return -1;}
 *value={};value->f_bsize=value->f_frsize=4096;
 value->f_blocks=100000000;value->f_bfree=90000000;value->f_bavail=90000000;
 if(!std::strcmp(mode,"full"))value->f_bfree=value->f_bavail=0;
 if(!std::strcmp(mode,"reserved"))value->f_bavail=0;
 return 0;
}
