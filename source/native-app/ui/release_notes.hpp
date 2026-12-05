#pragma once
#include <array>
#include <string>
#include <string_view>
namespace sx {
inline bool should_show_release_notes(std::string_view seen, std::string_view current) {
    return !current.empty() && seen != current;
}
inline constexpr std::array<const char*,4> release_note_items = {
    "Search with your remote: press Up from the top of a page, then OK on the Search field.",
    "Change controller shortcuts in Settings > Controls > Controller button mapping.",
    "Controller mappings stay with each profile. Select, Back, dialogs and keyboards keep standard controls.",
    "Keeps Pick for Me, the Game panel, optional downloads and recent playback updates.",
};
}
