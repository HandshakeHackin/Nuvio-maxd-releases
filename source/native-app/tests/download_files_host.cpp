// Exercise real files and the PS5 imported descriptor ABI without pathname metadata.
#include "download_files.hpp"
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string>
#ifdef PLATFORM_PS5_NATIVE
static int faults=0,calls=0;
extern "C" int _fstat(int fd,void* raw) {
  ++calls;
  if(faults==1){errno=EACCES;return -1;}
  if(faults==2)return 0; // A loader stub that leaves the buffer untouched.
  struct stat value{};
  if(fstat(fd,&value)!=0)return -1;
  const uint16_t mode=value.st_mode;const int64_t size=faults==3?-1:value.st_size;
  memcpy(static_cast<char*>(raw)+8,&mode,sizeof mode);
  memcpy(static_cast<char*>(raw)+72,&size,sizeof size);
  return 0;
}
#endif
int main(){
  namespace files=sx::downloads::files;
  char temp[]="/tmp/nuvio-download-files-XXXXXX";
  const char* root=mkdtemp(temp);assert(root);
  const std::string dir=std::string(root)+"/private",file=dir+"/video",link=dir+"/link",fifo=dir+"/fifo";
  assert(files::inspect(dir).kind==files::Kind::missing);
  assert(files::private_directory(dir));
  struct stat st{};assert(stat(dir.c_str(),&st)==0 && (st.st_mode&0777)==0700);
  int fd=open(file.c_str(),O_CREAT|O_WRONLY|O_EXCL,0600);assert(fd>=0);
  assert(write(fd,"video",5)==5);assert(close(fd)==0);
  auto info=files::inspect(file);assert(info.kind==files::Kind::regular&&info.bytes==5);
  assert(files::descriptor(-1).kind==files::Kind::error);
  assert(files::descriptor(-1).code==EBADF);
  assert(symlink(file.c_str(),link.c_str())==0);
  assert(files::inspect(link).kind==files::Kind::error);
  assert(!files::private_directory(link));
  assert(mkfifo(fifo.c_str(),0600)==0);
  assert(files::inspect(fifo).kind==files::Kind::other);
  assert(files::inspect(dir).kind==files::Kind::directory);
#ifdef PLATFORM_PS5_NATIVE
  faults=1;info=files::inspect(file);assert(info.kind==files::Kind::error&&info.code==EACCES);
  faults=2;info=files::inspect(file);assert(info.kind==files::Kind::error&&info.code==ENOTSUP);
  faults=3;assert(files::inspect(file).kind==files::Kind::error);
  faults=0;assert(calls>=7);
#endif
  assert(unlink(link.c_str())==0);assert(unlink(fifo.c_str())==0);assert(unlink(file.c_str())==0);
  assert(rmdir(dir.c_str())==0);assert(rmdir(root)==0);
  puts("Download descriptor metadata, types, symlinks, private modes and failure checks passed.");
}
