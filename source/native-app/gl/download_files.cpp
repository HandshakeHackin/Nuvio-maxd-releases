// Use libkernel's real descriptor API, not an SDK syscall or compatibility stub.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "download_files.hpp"
#include <array>
#include <cerrno>
#include <cstddef>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef PLATFORM_PS5_NATIVE
extern "C" int nuvio_download_fstat(int,void*) __asm__("_fstat");
#if defined(__FreeBSD__)
static_assert(offsetof(struct stat,st_mode)==8 && offsetof(struct stat,st_size)==72);
#endif
#endif
namespace sx::downloads::files {
namespace {
Info failed(int code){return {Kind::error,0,code?code:EIO};}
Info metadata(unsigned mode,int64_t size){
  const auto type=S_ISREG(mode)?Kind::regular:S_ISDIR(mode)?Kind::directory:Kind::other;
  if(!(mode&S_IFMT))return failed(ENOTSUP);
  if(size<0)return failed(EIO);
  return {type,uint64_t(size),0};
}
}
int open_readonly(const std::string& path){
  return open(path.c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
}
Info descriptor(int fd){
  if(fd<0)return failed(EBADF);
#ifdef PLATFORM_PS5_NATIVE
  // PS5's FreeBSD stat prefix: mode at byte 8, signed file size at byte 72.
  // Leave room for the imported implementation's complete structure.
  alignas(16) std::array<unsigned char,512> raw{};
  errno=0;
  if(nuvio_download_fstat(fd,raw.data())!=0)return failed(errno);
  uint16_t mode=0;int64_t size=0;
  std::memcpy(&mode,raw.data()+8,sizeof mode);
  std::memcpy(&size,raw.data()+72,sizeof size);
  return metadata(mode,size);
#else
  struct stat value{};
  if(fstat(fd,&value)!=0)return failed(errno);
  return metadata(value.st_mode,value.st_size);
#endif
}
Info inspect(const std::string& path){
  const int fd=open_readonly(path);
  if(fd<0)return errno==ENOENT?Info{Kind::missing,0,ENOENT}:failed(errno);
  const auto info=descriptor(fd);
  close(fd);
  return info;
}
bool private_directory(const std::string& path){
  int fd=open(path.c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK);
  if(fd<0&&errno==ENOENT){
    if(mkdir(path.c_str(),0700)!=0&&errno!=EEXIST)return false;
    fd=open(path.c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_NONBLOCK);
  }
  if(fd<0)return false;
  const auto info=descriptor(fd);
  const bool ok=info.kind==Kind::directory && fchmod(fd,0700)==0;
  close(fd);
  return ok;
}
}
