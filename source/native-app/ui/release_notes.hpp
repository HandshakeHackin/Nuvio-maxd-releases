#pragma once
#include <array>
#include <string>
#include <string_view>
namespace sx {
inline bool should_show_release_notes(std::string_view seen, std::string_view current) {
    return !current.empty() && seen != current;
}
inline constexpr std::array<const char*,4> release_note_items = {
    "Live Game panel: events, stats, line-ups, top players and standings. Open Game details in Sports Hub or press R3 / Game while watching a channel opened there.",
    "Optional video downloads: enable them in Settings, then choose Download video from a movie or episode's source menu. Completed files play offline.",
    "Downloads stay separate for each profile. Check progress, cancel, delete or set a storage limit in Downloads.",
    "Keeps FFmpeg 9.1 and the recent playback/progress fixes, with corrected updater version checks.",
};
}
