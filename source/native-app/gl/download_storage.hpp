// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "download_app_storage.hpp"
#include <cstdint>
#include <optional>
#include <string>
namespace sx::downloads {
StorageInfo storage_info(const std::string &directory);
std::optional<uint64_t> storage_free_bytes(const std::string &directory);
}
