#pragma once
#include <array>
#include <string>
#include <string_view>
namespace sx {
inline bool should_show_release_notes(std::string_view seen, std::string_view current) {
    return !current.empty() && seen != current;
}
inline constexpr std::array<const char*,4> release_note_items = {
    "Movie and episode downloads: Settings > Downloads > Video downloads.",
    "Play saved movies and episodes from the last unlocked profile on this PS5.",
    "Offline downloads only. Connect and select a profile to use online features.",
    "PIN-protected profiles require an internet connection.",

};
}
