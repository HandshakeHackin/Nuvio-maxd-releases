// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <optional>
#include <string>
namespace sx::downloads {
std::optional<uint64_t> storage_free_bytes(const std::string &directory);
}
