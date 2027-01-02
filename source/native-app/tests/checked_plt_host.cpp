// SPDX-License-Identifier: GPL-3.0-or-later
#include "../native/checked_plt_import.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
int main() {
  alignas(16) std::array<unsigned char, 128> bytes{};
  auto *entry = bytes.data();
  auto *slot = reinterpret_cast<uintptr_t *>(entry + 64);
  auto encode = [&](bool ibt) {
    bytes.fill(0);
    auto *p = entry;
    if (ibt) {
      const unsigned char prefix[] = {0xf3, 0x0f, 0x1e, 0xfa};
      std::memcpy(p, prefix, 4);
      p += 4;
    }
    p[0] = 0xff;
    p[1] = 0x25;
    int32_t d = int32_t(reinterpret_cast<uintptr_t>(slot) -
                        reinterpret_cast<uintptr_t>(p + 6));
    std::memcpy(p + 2, &d, 4);
  };
  assert(!native_import::target(nullptr));
  assert(!native_import::target(entry));
  for (bool ibt : {false, true}) {
    encode(ibt);
    assert(!native_import::target(entry));
    *slot = reinterpret_cast<uintptr_t>(entry) + (ibt ? 10 : 6);
    assert(!native_import::target(entry));
    *slot = 32;
    assert(!native_import::target(entry));
    *slot = uintptr_t(0x12345678);
    assert(native_import::target(entry) ==
           reinterpret_cast<void *>(uintptr_t(0x12345678)));
  }
  encode(false);
  entry[0] = 0x90;
  assert(!native_import::target(entry));
  encode(false);
  int32_t bad = 129 << 20;
  std::memcpy(entry + 2, &bad, 4);
  assert(!native_import::target(entry));
  encode(false);
  int32_t unaligned = 59;
  std::memcpy(entry + 2, &unaligned, 4);
  assert(!native_import::target(entry));
}
