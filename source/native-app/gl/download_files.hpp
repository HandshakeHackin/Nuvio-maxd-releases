// Descriptor-based metadata for private saved downloads.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <string>
namespace sx::downloads::files {
enum class Kind { missing, regular, directory, other, error };
struct Info {
  Kind kind=Kind::error;
  uint64_t bytes=0;
  int code=0;
};
int open_readonly(const std::string&);
Info descriptor(int);
Info inspect(const std::string&);
bool private_directory(const std::string&);
}
