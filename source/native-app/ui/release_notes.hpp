#pragma once
#include <array>
#include <string>
#include <string_view>
namespace sx {
inline bool should_show_release_notes(std::string_view seen, std::string_view current) {
    return !current.empty() && seen != current;
}
inline constexpr std::array<const char*,4> release_note_items = {
    "Search keyboard: choose Latin ABC order and customize shortcuts for each profile.",
    "SIMKL: restore resume, Next Up and library posters.",
    "Trailers: prefer compatible video files and offer an official YouTube phone link.",
    "Includes download queues, interruption recovery and saved offline subtitles.",
};
}
