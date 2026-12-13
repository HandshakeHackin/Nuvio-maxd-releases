# Live TV reliability — 1.0.1.11 test build

- **Connection health:** open Settings → Live TV → Connection health to check
  metadata endpoints or save a report without private source details.
- **Smart channel recovery:** optionally try up to three matching backup channels
  when playback fails or stalls. The old connection closes before another opens.
- **Pause and rewind live TV:** optionally keep a 128 or 256 MiB RAM buffer with
  Native or EVO. Press Cross to pause, Left/Right to seek and L3 to return to live.
  The buffer holds up to ten minutes, depending on bitrate, and clears on stop.

Both playback features start **Off** and are saved per profile. Rewind is not
available with VLC or multiview; turn it off before changing audio tracks.
These additions need PS5 testing. [Details and test checklist](source/native-app/LIVE_RELIABILITY.md).

# Subtitle download test — 1.0.1.10

This build tries a fix for OpenSubtitles downloads timing out during playback.
Subtitle downloads now use the console's DNS lookup on the existing background
worker, including redirected downloads. HTTPS verification, retry and size limits
remain in place. It also includes the earlier caption fix from 1.0.1.9.

Please retest OpenSubtitles while the same affected source is playing in Native
and EVO. This is an unconfirmed test; see [test details](source/native-app/TESTING-ISSUE25-SUBTITLE-DNS.md).

# Earlier caption update — 1.0.1.9

This build tries another fix for #25: subtitles disappearing after busy signs or
on-screen text in Native and EVO. It keeps upcoming dialogue while older subtitle
events expire, within the existing memory limits. Select the same affected stream
and retest both engines, including a seek back through the scene.

This is an unconfirmed test. The separate OpenSubtitles timeout is still being
investigated. See [test details](source/native-app/TESTING-ISSUE25-READAHEAD.md).

<p align="center">
  <img src="sce_sys/icon0.png" alt="Nuvio Max'd app icon" width="176" height="176">
</p>

<h1 align="center">Nuvio Max'd</h1>

Development build **1.0.1.8** adds easier remote navigation and controller button mapping,
alongside **Pick for Me**, the live Game panel and optional video downloads.

**Using a Media Remote?** Press **Up** from the top of a page to highlight Search,
then press **OK**. Press **Down** or **Back** to return. With top navigation, press
Up from the tabs.

**Want different controller shortcuts?** Open **Settings → Controls → Controller
button mapping**. Choose a button and its action. Each profile saves its own
choices, and **Reset controller mappings** restores the defaults. Select, Back,
navigation, dialogs and keyboards keep their normal controls.

**Can’t decide what to watch?** Open **Pick for Me**, choose Discover, your movie
library or an addon list, and press **Pick a movie**. Set a genre, era or maximum
US age rating if you like. Known watched titles are skipped by default. Choose
**Pick again** for another suggestion, or **View movie** to use your normal addons.

See [what changed and what is deferred](UPDATES.md).

- **Game panel:** open a supported game's details, or press **R3 / Game** while
  watching a channel opened from Sports Hub. Browse events, stats, line-ups,
  top players and the official table. Hide Scores also applies here.
- **Offline videos:** enable **Video downloads** in Settings. On a movie or
  episode's source list, press **Options → Download video** and confirm the file
  size. Open **Downloads** to watch, cancel or delete saved videos and set your
  storage limit. Keep Max'd open until the download finishes.

Downloads use this PS5's saved storage and stay separate for each profile.
Complete direct files and cached debrid file links are supported. Live channels
and streaming playlists stay online. USB downloads are deferred.

**Experimental update: 1.0.1.4** refreshes playback, subtitle, text/image and
provider dependencies while keeping your existing setup.
[Download the test ZIP](https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/download/v1.0.1.4-native-experimental/PPSA99288.zip)
or read the [release notes](https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/tag/v1.0.1.4-native-experimental).
The stable 1.0.1.0 download remains available below.

<p align="center"><strong>Your Nuvio library, live TV and watch progress — on PS5.</strong></p>

<p align="center">
  <a href="https://prosperostore.net/app/PPSA99288/">Homebrew Store</a> ·
  <a href="https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/tag/v1.0.1.0-native">Downloads and release notes</a> ·
  <a href="https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues">Report a problem</a>
</p>

**Included provider test support:** standalone PS5 ports for 20 German providers, including KellerKino. Add [Bnyro’s repository](https://raw.githubusercontent.com/Bnyro/GermanProviders/master/repo.json), select its card in Addons, and enable the providers you want. Seven entries currently have no PS5 port and are labelled unavailable. Failed sources stay visible with retry/remove options. Android `.cs3` plugins are not executed. Issues #25 and #29 remain open; this dependency update is not a confirmed fix for either.

**Latest release: 1.0.1.0** — free live TV, a unified guide, selectable channel-list refresh, multilingual search and a choice of menu layout.

Nuvio Max'd runs directly on a jailbroken PS5. Sign in with your phone or use
Guest mode, then browse your library, addons, TV playlists and media servers.
No companion PC app is required.

## What's new

- **Free live TV:** choose one or more countries after accepting the disclaimer.
- **One TV guide:** personal IPTV sources and enabled free channels together.
- **Automatic channel updates:** choose Off, 1, 3, 6, 12 or 24 hours in Settings → Live TV. Refresh waits during playback.
- **Easier search:** multilingual controller keyboard, title suggestions and an optional top menu with Search.
- **Fixes:** SIMKL phone sign-in and Thai subtitles, alongside the existing playback and account improvements.

## Library, profiles and discovery

- **New search controls:** type with the multilingual controller keyboard, use L1/R1 to change languages, or open the PS5 keyboard with Options. Title suggestions come from your configured searchable catalogues.
- **Optional top menu:** turn on Settings → App & Updates → Top navigation for a dedicated Search tab. All enabled sections stay available. [Quick guide](source/native-app/SEARCH_NAVIGATION.md).

- **Profiles and sync:** up to six profiles, PIN entry, and library/watch progress synced across Nuvio devices.
- **Title actions:** add/remove titles and mark movies or episodes watched. Season/show changes ask for confirmation.
- **Trakt, SIMKL and MDBList:** separate library and watch-progress choices. SIMKL library browsing is read-only.
- **People and trailers:** browse cast/crew biographies and credits, discover related titles and watch supported trailers.
- **Search and sources:** library search, new-episode badges, stream details and saved source preferences.

## Live TV and your own media

- **Thai subtitle compatibility:** adds a bundled fallback for untagged Thai captions and decoding for Thai Windows-874/TIS-620 files. [Test details](source/native-app/TESTING-ISSUE27.md).
- **Unified TV guide:** browse personal IPTV sources and enabled free channels together. Each channel keeps its own guide, favorites and playback details. Open Settings → Live TV → Unified TV guide. [Details](source/native-app/UNIFIED_TV_GUIDE.md).
- **Optional free live TV:** turn it on in Settings → Live TV, read the disclaimer and select the countries you want. Their channels appear together in one list. No IPTV subscription is needed. Channels are supplied by third parties, so availability and quality vary. Personal playlists stay separate. [Details](source/native-app/FREE_LIVE_TV.md).
- **Channel list auto-refresh:** a six-hour default, saved per profile. Runs while Max’d is open and keeps the last working list on failure. [Details](source/native-app/PLAYLIST_REFRESH.md).
- **Live TV:** M3U/M3U8 playlists, Xtream Codes and Stalker/Ministra portals, with groups, search and favorites.
- **USB import:** copy playlists into the selected profile. USB access may need the bundled helper and a compatible payload loader.
- **TV guide:** Now/Next information from your provider or XMLTV.
- **IPTV Library:** browse provider movies/series, search saved catalogs and resume locally.
- **Optional Sports Hub:** follow leagues/teams, hide score spoilers and find possible matching TV channels.
- **Experimental multiview:** four SDR channels at once, with one selected for sound. Requires four provider connections.
- **Media servers:** connect Plex, Jellyfin or Emby.
- **Addons and providers:** Nuvio manifests, supported JavaScript providers, and cached-file access through TorBox/Premiumize.
- **Experimental torrents and Web Drop:** send magnet links or torrent files from a paired phone/PC browser. Enable torrent mode first; it is off by default.

Addons, personal playlists and media access come from your own sources and accounts.
The optional free TV list comes from public third-party sources.
Availability depends on the provider.

## Playback

- **Three player choices:** Native is the default, with optional **EVO Player 0.13.7** and **VLC 3.0.24** engines.
- **Audio and subtitles:** track/language selection, stereo or surround audio, volume/sync controls and subtitle styling.
- **Episode controls:** IntroDB/AniSkip timings, Skip Intro/Recap/Credits and optional next-episode autoplay with an adjustable countdown.
- **Chapters and seeking:** embedded chapter selection and custom seek intervals.
- **Picture settings:** compatible 4K playback, experimental HDR10, HDR-to-SDR conversion and optional 120 Hz output.
- **TVDB episode ordering:** choose supported alternate series orders using your own TVDB API access, while preserving watch-history identity.

Optional engines, HDR and 120 Hz depend on your console, display and media.
Full Dolby Vision and HDR10+ are not supported. See the
[playback limits](https://github.com/HandshakeHackin/Nuvio-maxd-releases/blob/v1.0.1.0-native/source/native-app/PLAYBACK_QUALITY.md)
for format details.

## Languages, controls and backups

- **Eight menu languages:** English, German, Spanish, French, Arabic, Simplified Chinese, Japanese and Korean. Change **Settings → App & Updates → Language**, then restart. Advanced help may use English.
- **Controls:** DualSense, supported Media Remote/HDMI-CEC buttons and app-local remote remapping. System-intercepted buttons cannot be reassigned.
- **Appearance:** settings search, reduced motion, higher contrast, interface sounds and controller lighting. Console light sync is optional on supported systems.
- **Encrypted backups:** save profile settings and imported USB playlists, up to 16 MiB. Account sessions, watched history and resume are excluded.
- **Google Drive:** optional manual backup sync with conflict review. Requires your own compatible Google app registration; none is bundled.

## Download and install

You need a jailbroken PS5 and a compatible
[ShadowMount+](https://github.com/drakmor/ShadowMountPlus) setup. Follow the
loader's instructions for your firmware.

| Download | Install |
| --- | --- |
| [**Homebrew Store**](https://prosperostore.net/app/PPSA99288/) | Find **Nuvio Max'd** and install the listed build. |
| [**ZIP folder**](https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/download/v1.0.1.0-native/PPSA99288.zip) | Extract `PPSA99288/` into a folder scanned by ShadowMount+, such as `/data/homebrew/`. The app should be at `/data/homebrew/PPSA99288/eboot.bin`, without an extra folder level. |
| [**FFPFSC image**](https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/download/v1.0.1.0-native/NuvioMaxd-1.0.1.0-native.ffpfsc) | Put the image in a homebrew location scanned by ShadowMount+. |

Use one installation format at a time. Close Max'd before updating and keep your
app data. GitHub downloads include matching source and checksums.

This release shows one dismissible **Unverified build** notice because the
original offline signing key was unavailable. It does not block normal use.

After launch:

1. Scan the sign-in QR code and choose a profile, or continue as Guest.
2. Set up your addons, TV sources or media-server connection.
3. Choose something to watch. Adjust playback and language settings as needed.

## Help and credits

[Report a problem](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues)
with your app version, PS5 firmware, install format, playback engine and what
happened. Remove passwords, tokens and private stream URLs from shared logs.

Nuvio Max'd is an unofficial client and is not affiliated with Nuvio, Stremio or
Sony. It builds on [Nuvio protocols](https://github.com/NuvioMedia/NuvioTVSmart),
[Sp9nky's native Stremio port](https://github.com/Sp9nky/unofficial-stremio-ps5-port)
and [BlackBearReloaded's Prospero UI](https://github.com/blackbearreloaded/ps5-homebrew-ui),
with credited EVO/VLC and media libraries.

[Matching source and build guide](https://github.com/HandshakeHackin/Nuvio-maxd-releases/tree/v1.0.1.0-native/source/native-app) ·
[Third-party notices](https://github.com/HandshakeHackin/Nuvio-maxd-releases/blob/v1.0.1.0-native/source/native-app/THIRD_PARTY.md) ·
[GPL-3.0 license](LICENSE) ·
[Optional support on Ko-fi](https://ko-fi.com/handshakehackin)
