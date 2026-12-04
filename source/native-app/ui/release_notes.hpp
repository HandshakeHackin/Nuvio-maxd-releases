#pragma once
#include <array>
#include <string>
#include <string_view>
namespace sx {
inline bool should_show_release_notes(std::string_view seen, std::string_view current) {
    return !current.empty() && seen != current;
}
inline constexpr std::array<const char*,4> release_note_items = {
    "Pick for Me: let Max'd choose a movie from Discover, your library or an addon list.",
    "Narrow picks by genre, era and US age rating. Skip known watched movies and reroll a choice.",
    "Movie filters stay separate for each profile. Picks open the normal title and source menu.",
    "Keeps the Game panel, optional video downloads and FFmpeg 9.1 playback updates.",
};
}
