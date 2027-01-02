// Real production NNTP, XML/yEnc and seekable stream against local fixtures.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "../gl/stream_json.hpp"
#include "../src/usenet.h"
#include "../src/usenet_data.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <sys/stat.h>
#include <thread>
int main(int argc, char **argv) {
  if (argc < 3)
    return 2;
  http_init(argc > 3 ? argv[3] : "");
  auto settings = usenet::load(argv[1]);
  assert(usenet::configured(settings));
  assert(usenet::save(std::string(argv[1]) + ".saved", settings));
  struct stat mode {};
  assert(!stat((std::string(argv[1]) + ".saved").c_str(), &mode));
  assert((mode.st_mode & 0777) == 0600);
  usenet::Service service;
  service.configure(settings);
  if (std::string(argv[2]) == "test-provider") {
    auto error = service.test(settings.providers.front());
    std::cout << (error.empty() ? "OK" : error) << std::endl;
    return 0;
  }
  Meta meta;
  meta.id = "tt1234567";
  meta.imdb_id = meta.id;
  meta.type = "movie";
  meta.name = "Fixture";
  auto found = service.search(meta, meta.id);
  if (found.streams.empty()) {
    std::cout << "ERROR " << found.error << std::endl;
    return 0;
  }
  auto stream = found.streams.front();
  assert(!stream.direct_http() && !stream.torrent() && stream.playable());
  auto persisted = stream_to_json(stream).dump();
  assert(persisted.find("http") == persisted.npos &&
         persisted.find("nzb") == persisted.npos);
  std::atomic<bool> cancelled{false};
  std::thread stopper;
  const auto began = std::chrono::steady_clock::now();
  const bool cancellation = std::string(argv[2]) == "cancel-open";
  if (cancellation)
    stopper = std::thread([&] {
      std::this_thread::sleep_for(std::chrono::milliseconds(200));
      cancelled = true;
      service.stop();
    });
  auto result = service.open(stream, -1, -1, &cancelled);
  if (stopper.joinable())
    stopper.join();
  if (cancellation)
    assert(std::chrono::steady_clock::now() - began < std::chrono::seconds(2));
  if (!result.error.empty()) {
    std::cout << "ERROR " << result.error << std::endl;
    return 0;
  }
  auto stale_stream = stream;
  stale_stream.nzb_url = "https://old-profile.invalid/private.nzb";
  std::atomic<bool> stale_cancel{true};
  const auto stale = service.open(stale_stream, -1, -1, &stale_cancel);
  assert(stale.url.empty() &&
         stale.error == usenet::message(usenet::Code::cancelled));
  // The existing capability must remain live; the HTTP fixture reads it next.
  std::cout << result.url << " " << result.bytes << std::endl;
  std::string command;
  std::getline(std::cin, command);
  if (command == "profile")
    service.configure({});
  else
    service.stop();
  assert(!service.ready() || command != "profile");
  std::cout << "STOPPED" << std::endl;
}
