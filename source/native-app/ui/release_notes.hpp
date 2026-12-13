#pragma once
#include <array>
#include <string>
#include <string_view>
namespace sx {
inline bool should_show_release_notes(std::string_view seen, std::string_view current) {
    return !current.empty() && seen != current;
}
inline constexpr std::array<const char*,4> release_note_items = {
    "Connection health: check saved endpoints and save a report without private source details.",
    "Optional Smart channel recovery tries up to three matching backups from loaded channels.",
    "Optional live TV pause/rewind uses bounded RAM in Native/EVO; L3 returns to live.",
    "Keeps the recent subtitle fixes, Pick for Me, Game panel and optional downloads.",
};
}
