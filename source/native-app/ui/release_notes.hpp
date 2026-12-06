#pragma once
#include <array>
#include <string>
#include <string_view>
namespace sx {
inline bool should_show_release_notes(std::string_view seen, std::string_view current) {
    return !current.empty() && seen != current;
}
inline constexpr std::array<const char*,4> release_note_items = {
    "Possible fix for disappearing subtitles after dense signs or on-screen text in Native and EVO.",
    "Change controller shortcuts in Settings > Controls > Controller button mapping.",
    "Subtitle buffering keeps upcoming dialogue within the existing memory limits.",
    "Keeps Pick for Me, the Game panel, optional downloads and recent playback updates.",
};
}
