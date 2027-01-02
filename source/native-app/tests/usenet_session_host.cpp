// SPDX-License-Identifier: GPL-3.0-or-later
#include "usenet_session_boundary.hpp"
#include <unistd.h>
#include <sys/stat.h>
#include <filesystem>
int main(){
 char directory[]="/tmp/nuvio-usenet-menu-XXXXXX";assert(mkdtemp(directory));
 sx::Session s;s.profile_dir_=directory;
 s.usenet_menu();s.choose(1);assert(!s.secret);s.type("news.example.test");
 assert(s.usenet_settings_.providers.size()==1);
 s.choose(4);assert(s.secret);s.type("fixture-user");
 s.choose(5);assert(s.secret);s.type("fixture-password");
 assert(s.usenet_settings_.providers[0].password=="fixture-password");
 s.choose(2);s.type("564");assert(s.usenet_settings_.providers[0].password.empty());
 s.choose(5);s.type("second-secret");s.choose(1);s.type("other.example.test");
 assert(s.usenet_settings_.providers[0].password.empty());
 s.usenet_menu();s.choose(2);s.type("https://indexer.example.test");
 s.choose(3);assert(s.secret);s.type("fixture-key");
 s.choose(2);s.type("/api/v2");assert(s.usenet_settings_.indexers[0].key.empty());
 s.choose(3);s.type("second-key");s.choose(1);s.type("https://other.example.test");
 assert(s.usenet_settings_.indexers[0].key.empty());
 s.usenet_menu();s.choose(0);assert(!s.usenet_settings_.accepted);s.choose(0);assert(!s.usenet_settings_.enabled);
 s.usenet_menu();s.choose(0);s.choose(1);assert(s.usenet_settings_.accepted&&s.usenet_settings_.enabled);
 s.usenet_provider_menu(0);s.choose(5);const auto stale=s.entered;
 ++s.usenet_generation_;s.usenet_settings_={};s.usenet_->configure({});
 stale("must-not-save");assert(s.usenet_settings_.providers.empty());
 auto persisted=usenet::load(std::string(directory)+"/usenet.json");assert(persisted.providers.size()==1);
 struct stat st{};assert(!stat((std::string(directory)+"/usenet.json").c_str(),&st)&&(st.st_mode&0777)==0600);
 s.usenet_load();assert(s.usenet_settings_.providers.size()==1);
 auto other=std::string(directory)+"/another-profile";std::filesystem::create_directory(other);
 s.profile_dir_=other;s.usenet_load();assert(s.usenet_settings_.providers.empty()&&s.usenet_settings_.indexers.empty()&&!s.usenet_->ready());
 s.profile_dir_=directory;s.usenet_load();assert(s.usenet_settings_.providers.size()==1&&s.usenet_settings_.indexers.size()==1);
 s.profile_ready_=false;assert(!s.usenet_save(persisted));
 std::filesystem::remove_all(directory);
}
