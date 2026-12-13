// What the screens show: plain data, no graphics code. The console fills it
// from the user's addons; the preview tool fills it with invented samples.

#pragma once

#include <cstdint>
#include "../src/chapters.hpp"
#include "subtitle_style.hpp"
#include "../src/age_rating_types.hpp"
#include <string>
#include <vector>

namespace sx
{

struct Title
{
    std::string id;
    std::string type;      // "movie", "series": what the addons call it
    std::string name;
    std::string year;
    std::string runtime;   // "2h 08m"
    std::string genres;    // "Drama, Mystery"
    std::string imdb;      // "7.8", empty when unknown
    std::string synopsis;
    std::string badge;     // "S2 E5" on a series being watched
    std::string new_episode{}; // Confirmed aired update for a Library series
    float progress = -1.0f; // 0..1 when it can be resumed, negative when not
    bool watched = false;   // finished: a green check on its poster
    std::uint32_t poster = 0;   // GL texture, 0 until the artwork has arrived
    std::uint32_t backdrop = 0; // GL texture, 0 until the artwork has arrived
    std::string certification{}; // Published country + label; detail page only
};

struct Row
{
    std::string title; // "Continue Watching", "Popular - Movie"
    std::vector<Title> items;
    std::string key;   // which catalog it is, so a row keeps the cursor when others appear above it
    bool continue_watching=false;
};

struct BoardContent
{
    std::vector<Row> rows;
    std::string status; // what to say while there are no rows: "Loading your catalogs..."
};

// A drop-down choice at the top of Discover and Library: "Type  Movie".
struct Filter
{
    std::string label; // "Type", "Catalog", "Genre"
    std::string value; // "Movie", "Popular", "All genres"
};

struct DiscoverContent
{
    std::vector<Filter> filters;
    std::vector<Title> items;
    std::string status; // while there are no items: "Loading...", "Nothing here."
};

struct PickContent {std::vector<Filter> filters;Title movie;std::string status;bool busy=false,has_pick=false;};

struct LibraryContent
{
    std::string heading, notice;
    std::vector<Filter> filters;
    std::vector<Title> items;
    std::string count; // "128 titles"
    std::string status; // while there are no items
};

struct GuideProgramme { int64_t start=0,end=0; std::string title; };

struct Addon
{
    std::string name;
    std::string version;     // "v2.4.1"
    std::string types;       // "movie  series  tv"
    std::string description;
    std::vector<GuideProgramme> programmes;
    std::string programme_now, programme_next; // Live TV guide only
    std::string initial;     // shown when the addon has no logo
    std::uint32_t logo = 0;  // GL texture, 0 until it has arrived
    std::uint32_t colour = 0x7b5bf5; // the tile's colour while there is no logo
    bool local = false;      // runs on this console, not on a server
    std::string identity{};
    std::string source_label{}; // Combined Live TV views only.
};

struct AddonsContent
{
    std::string guide_heading{};
    bool guide_grid=false;
    int64_t guide_now=0;
    std::vector<Addon> items;
};

struct SettingRow
{
    enum class Kind
    {
        value,  // opens a list of choices
        toggle, // on or off
        action, // does something: sign out, reload
    };
    Kind kind = Kind::value;
    std::string label;
    std::string category; // empty means General
    std::string value; // shown on the right
    bool on = false;   // for toggles
    bool subtitle_preview = false;
    std::string help;  // what it does, shown beside the list
};

struct SettingsContent
{
    SubtitleStyle subtitle_style;
    int subtitle_size = 1;
    std::string account; // "alex@example.com"
    std::vector<SettingRow> rows;
};

struct Episode
{
    int number = 0;
    std::string title;
    std::string info;         // "Oct 4  ·  52m"
    std::string synopsis;
    bool watched = false;
    float progress = -1.0f;   // 0..1 when it can be resumed
    std::uint32_t thumb = 0;  // GL texture, 0 until it has arrived
};

// One way to watch: a file from an addon.
enum class StreamBadge
{
    web_dl, web_rip, bluray, remux, uhd, full_hd, hd,
    dolby_vision, hdr10_plus, hdr, sdr, hevc, avc, av1,
    atmos, truehd, dolby_plus, dolby, dts_hd, dts, channels_71, channels_51, stereo,
};

struct Stream
{
    std::string resolution; // "4K", "1080p", "720p", "SD"
    std::string name;       // the addon or release: "Stream Finder"
    std::string detail;     // the file name
    std::string tags;       // "HDR10  ·  Dolby Atmos"
    std::string size;       // "18.4 GB"
    std::string seeds;      // "142 seeds", empty for direct links
    std::string addon;      // provider filter and card heading
    std::string identity;   // keeps the selected source when another addon answers
    std::string language;
    std::string assessment;
    bool source_warning=false;
    bool prepared = false;
    std::vector<StreamBadge> badges;
};

struct DetailContent
{
    std::vector<age_ratings::Rating> certifications;
    struct PersonCard {std::string id,name,role,photo_url;std::uint32_t photo=0;bool crew=false;std::string character{};};
    std::vector<PersonCard> people;
    std::string people_status;
    bool people_loading=false;
    Title title;
    std::string directors;
    std::string cast;
    bool series = false;
    std::vector<std::string> seasons; // "Season 1", ...
    int season = 0;
    std::vector<Episode> episodes;
    std::vector<Stream> streams;
    std::string stream_heading; // "Streams", or the episode they are for
    // What the lists say while they are empty: "Loading streams...", "No streams found".
    std::string episodes_status;
    std::string streams_status;
    bool streams_loading = false;
    std::vector<std::string> stream_addons;
    std::string resume_label;
    // Asks the page to put its episode cursor on `episode_hint` when this changes.
    int episode_hint = 0;
    int hint_serial = 0;
    // Asks the page to show the streams of the episode that was just loaded, when this changes.
    int streams_serial = 0;
};

struct PlayerState
{
    std::string title;
    std::string subtitle;   // "S2 E5  ·  The Long Night"
    double position = 0.0;  // seconds
    double duration = 0.0;
    double buffered = 0.0;  // seconds, how far ahead is ready
    bool live_buffer=false;
    double live_start=0,live_edge=0;
    bool paused = false;
    std::string buffer_info;
    int buffering = -1;     // percent while stalled, negative when playing
    std::string net;        // "8.4 MB/s  ·  32 peers"
    std::string audio;      // "English  5.1"
    std::string subs;       // "Greek", "Off"
    std::uint32_t subtitle_texture=0;
    struct SubtitleRect { float x=0, y=0, w=0, h=0; } subtitle_rect;
    std::string line;       // the subtitle on screen
    bool controls = true;   // shown on a button press, hidden after a few seconds
    bool game_available=false;
    bool menu = false;      // the track menu
    std::vector<std::string> audio_tracks;
    std::vector<std::string> subtitle_tracks;
    int audio_active = 0;
    int subtitle_active = 0;
    std::vector<playback::Chapter> chapters;
    std::vector<std::string> chapter_labels;
    int chapter_active = -1;
    int menu_column = 0;
    int menu_row = 0;
    std::string stats;           // "H264 1920x800 (hardware) · 24 fps · buffered 12.0s · dropped 0 of 450"
    std::string quality;         // source versus render/output conversion
    std::vector<std::string> badges; // source picture/audio/release facts, not HDMI output claims
    SubtitleStyle subtitle_style;
    int sub_size = 1;            // small, medium, large, extra large, largest
    std::string audio_adjustments;
    std::string subtitle_delay;  // "+0.25 s"
    std::string skip_label, next_label, next_status;
    bool episode_focused = false, episode_dismissed = false;
    int episode_action = 0; // 0 skip, 1 next
};

// Starting a stream: what is being started, how far it has got, and what the
// torrent engine is doing.
struct LaunchState
{
    std::string title;
    std::string subtitle; // "S2 E5  Â·  The Long Night" for an episode
    std::string source;   // the addon: "Stream Finder"
    std::string quality;  // "4K  Â·  HDR10  Â·  21.3 GB"
    std::vector<std::string> stages; // "Finding sources", "Connecting to peers", ...
    int stage = 0;                   // the one in progress; earlier ones are done
    float progress = -1.0f;          // how full the buffer is, negative when not known yet
    bool torrent = true;
    std::string ready; // verified bytes ahead and decoded playable seconds
    std::string peers; // "32"
    std::string speed; // "8.4 MB/s"
    std::string done;  // "12%"
    std::string hash;  // the torrent's info hash
    std::uint32_t backdrop = 0;
    std::uint32_t poster = 0;
};
struct SearchContent
{
    std::string query;
    BoardContent results; // rows: "Movies", "Series"
};

// The five pages of the left rail, in Nuvio's order.
enum class Page
{
    board,
    discover,
    library,
    addons,
    settings,
    livetv,
    iptv,
    servers,
    torrents,
    sports,
    search,
    downloads,
    pick_for_me,
};

} // namespace sx
