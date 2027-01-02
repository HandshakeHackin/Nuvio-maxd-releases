// Read only the app's own, linker-verified x86-64 PLT entry after Sysmodule
// load. GLOB_DAT addresses are eagerly bound and can stay null for optional
// modules. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cstring>
namespace native_import {
inline void *target(const void *entry) {
  if (!entry)
    return nullptr;
  auto *code = static_cast<const unsigned char *>(entry);
  const auto origin = reinterpret_cast<uintptr_t>(entry);
  // LLVM may use an IBT entry. Never decode an arbitrary instruction sequence.
  if (code[0] == 0xf3 && code[1] == 0x0f && code[2] == 0x1e && code[3] == 0xfa)
    code += 4;
  if (code[0] != 0xff || code[1] != 0x25)
    return nullptr;
  int32_t displacement = 0;
  std::memcpy(&displacement, code + 2, sizeof displacement);
  if (displacement < -(128 << 20) || displacement > (128 << 20))
    return nullptr;
  const auto base = reinterpret_cast<uintptr_t>(code) + 6;
  if (displacement < 0 && base < uintptr_t(-int64_t(displacement)))
    return nullptr;
  const auto slot = displacement < 0 ? base - uintptr_t(-int64_t(displacement))
                                     : base + uintptr_t(displacement);
  if (slot % alignof(uintptr_t))
    return nullptr;
  const auto address = *reinterpret_cast<const volatile uintptr_t *>(slot);
  // A lazy/unbound entry can point back into the PLT. Do not invoke it.
  if (address < 65536 || (address >= origin && address < origin + 32))
    return nullptr;
  return reinterpret_cast<void *>(address);
}
template <class Function> inline Function function(const void *entry) {
  void *address = target(entry);
  Function f = nullptr;
  static_assert(sizeof f == sizeof address);
  std::memcpy(&f, &address, sizeof f);
  return f;
}
} // namespace native_import
