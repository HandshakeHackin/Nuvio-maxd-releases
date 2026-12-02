// Exercise the actual console adapter using libkernel-shaped replies.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "download_storage.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
namespace {
int mode = 0;
}
extern "C" int _fstatfs(int fd, void *output) {
  assert(fd >= 0);
  if (mode == 1)
    return -1;
  const auto put = [&](size_t offset, uint64_t n) {
    std::memcpy(static_cast<unsigned char *>(output) + offset, &n, 8);
  };
  put(16, mode == 2 ? 0 : 4096);
  put(32, mode == 4 ? UINT64_MAX : 1000000);
  put(40, 500000);
  put(48, mode == 3 ? uint64_t(-1) : mode == 4 ? UINT64_MAX / 2 : 250000);
  return 0;
}
int main() {
  assert(sx::downloads::storage_free_bytes(".") == uint64_t(250000) * 4096);
  for (mode = 1; mode <= 4; ++mode)
    assert(!sx::downloads::storage_free_bytes("."));
  mode = 0;
  assert(
      !sx::downloads::storage_free_bytes("/missing-nuvio-download-directory"));
  std::cout << "Console download storage: imported libkernel ABI, failed "
               "open/query, invalid capacity and overflow checks passed\n";
}
