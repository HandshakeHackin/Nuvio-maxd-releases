// Run the production settings loader through the real PS5 descriptor adapter.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/usenet.h"
#include <cassert>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sys/stat.h>
#include <unistd.h>
static int unsupported_calls=0,descriptor_calls=0;
extern "C" int __real_fstat(int,struct stat*);
extern "C" int __wrap_fstat(int,struct stat*){++unsupported_calls;errno=EPERM;return -1;}
extern "C" int __wrap_lstat(const char*,struct stat*){++unsupported_calls;errno=EPERM;return -1;}
extern "C" int _fstat(int fd,void* output) {
 ++descriptor_calls;struct stat st{};if(__real_fstat(fd,&st))return -1;
 std::memset(output,0,512);const uint16_t mode=uint16_t(st.st_mode);const int64_t size=st.st_size;
 std::memcpy(static_cast<unsigned char*>(output)+8,&mode,sizeof mode);
 std::memcpy(static_cast<unsigned char*>(output)+72,&size,sizeof size);return 0;
}
int main(){
 char root[]="/tmp/nuvio-usenet-settings-XXXXXX";assert(mkdtemp(root));
 const auto path=std::string(root)+"/usenet.json";
 usenet::Settings original;original.enabled=original.accepted=true;
 usenet::Provider provider;provider.host="news.example.test";provider.user="fixture";provider.password="fixture-secret";original.providers.push_back(provider);
 usenet::Indexer indexer;indexer.url="https://indexer.example.test";indexer.key="fixture-key";original.indexers.push_back(indexer);
 assert(usenet::save(path,original));auto loaded=usenet::load(path);
 assert(usenet::configured(loaded)&&loaded.providers[0].password=="fixture-secret"&&loaded.indexers[0].key=="fixture-key");
 assert(descriptor_calls>0&&unsupported_calls==0);
 const auto link=std::string(root)+"/other-profile.json";assert(!symlink(path.c_str(),link.c_str()));
 assert(usenet::load(link).providers.empty());
 assert(usenet::load(root).providers.empty());
 {std::ofstream f(path);f<<std::string(65537,'x');}
 assert(usenet::load(path).providers.empty());
 {std::ofstream f(path);f<<"invalid JSON";}
 assert(usenet::load(path).providers.empty());
 assert(unsupported_calls==0);
 std::filesystem::remove_all(root);
}
