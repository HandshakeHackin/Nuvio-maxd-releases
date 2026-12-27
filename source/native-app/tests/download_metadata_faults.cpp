// Test-only model of an unavailable pathname metadata API.
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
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
