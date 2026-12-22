// SPDX-License-Identifier: GPL-3.0-or-later
#include "download_storage.hpp"
#include <array>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#ifdef PLATFORM_PS5_NATIVE
// Bind libkernel's imported implementation explicitly. The SDK's statfs/
// fstatfs wrappers instead call __syscall, which is unavailable in this app;
// statvfs has headers but no implementation in the pinned SDK.
extern "C" int nuvio_imported_fstatfs(int, void *) __asm__("_fstatfs");
#else
#include <sys/statvfs.h>
#endif
namespace sx::downloads {
std::optional<uint64_t> storage_free_bytes(const std::string &directory) {
#ifdef PLATFORM_PS5_NATIVE
  const int fd = open(directory.c_str(), O_RDONLY);
  if (fd < 0)
    return std::nullopt;
  // The common FreeBSD statfs prefix is stable on the console. Leave room for
  // libkernel's full structure without depending on the SDK's trailing layout.
  alignas(16) std::array<unsigned char, 4096> bytes{};
  const int result = nuvio_imported_fstatfs(fd, bytes.data());
  close(fd);
  if (result != 0)
    return std::nullopt;
  struct Prefix {
    uint32_t version, type;
    uint64_t flags, block_size, io_size, blocks, free;
    int64_t available;
  };
  static_assert(sizeof(Prefix) == 56);
  Prefix info{};
  std::memcpy(&info, bytes.data(), sizeof(info));
  const auto size = info.block_size;
  if (size < 512 || size > (1u << 20) || (size & (size - 1)) ||
      info.free > info.blocks || info.available < 0 ||
      uint64_t(info.available) > info.blocks)
    return std::nullopt;
  const auto count = uint64_t(info.available);
#else
  struct statvfs info{};
  if (statvfs(directory.c_str(), &info) != 0 || !info.f_frsize)
    return std::nullopt;
  const auto size = uint64_t(info.f_frsize), count = uint64_t(info.f_bavail);
#endif
  if (count > UINT64_MAX / size)
    return std::nullopt;
  return count * size;
}
} // namespace sx::downloads
