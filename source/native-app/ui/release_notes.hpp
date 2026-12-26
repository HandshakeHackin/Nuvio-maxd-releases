#pragma once
#include <array>
#include <string>
#include <string_view>
namespace sx {
inline bool should_show_release_notes(std::string_view seen, std::string_view current) {
    return !current.empty() && seen != current;
}
inline constexpr std::array<const char*,4> release_note_items = {
    "Download queue: select sources for movies or episodes; files download one at a time.",
    "Interrupted downloads keep private partial files and resume when the source supports it.",
    "Save subtitle files from Downloads before going offline.",
    "After restarting, select a fresh source for queued or interrupted files.",
};
}
