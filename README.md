<p align="center">
  <img src="sce_sys/icon0.png" alt="Nuvio Max'd app icon" width="176" height="176">
</p>

<h1 align="center">Nuvio Max'd</h1>

<p align="center"><strong>Your library, live TV and watch progress — on PS5.</strong></p>

<p align="center">
  <a href="https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/tag/v1.0.1.11-native-experimental">Downloads and release notes</a> ·
  <a href="https://prosperostore.net/app/PPSA99288/">Homebrew Store</a> ·
  <a href="https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues">Report a problem</a>
</p>

**Current version: 1.0.1.11 — official release**, with Connection Health,
Smart Channel Recovery and live TV pause/rewind. It also includes Pick for Me,
live game details, video downloads, controller mappings and the latest subtitle fixes.

Nuvio Max'd runs directly on a jailbroken PS5. Sign in with your phone or use
Guest mode, then browse your library, addons, TV playlists and media servers.
No companion PC app is required.

## Test build: 1.0.1.14

The **1.0.1.14 test build** adds:

- **Keyboard choices:** Latin ABC order and separate keyboard shortcuts in Settings → Controls → Search keyboard.
- **SIMKL fixes:** resume records, Next Up and library posters.
- **Trailer fallback:** compatible video files on PS5, with an official YouTube phone QR when native playback is unavailable.

It also includes download queues, interrupted-download recovery, saved offline
subtitles and offline startup from the previous candidates.
[Download setup and limits](source/native-app/OFFLINE_DOWNLOADS.md) ·
[Keyboard settings](source/native-app/KEYBOARD_SETTINGS.md).

[Download the test ZIP](https://raw.githubusercontent.com/HandshakeHackin/Nuvio-maxd-releases/refs/heads/builds/v1.0.1.14/test-builds/issues33-36-b1651dc/PPSA99288.zip). This is an unsigned, unconfirmed test build.
Official downloads remain **1.0.1.11**.

## What's new

- **Connection Health:** check your TV, guide and addon metadata connections in Settings → Live TV. Save a report without source names, private URLs or credentials.
- **Smart Channel Recovery:** optionally try up to three matching backup channels when a channel fails or stalls. The previous connection closes before another opens.
- **Pause and rewind live TV:** optionally keep a short history in RAM with Native or EVO. Cross pauses, Left/Right seeks and L3 returns to live.
- **Pick for Me:** let Max'd choose a movie from Discover, your library or an addon list. Filter by genre, era and age rating, skip known watched titles, or pick again.
- **Live game details:** events, stats, line-ups, top players and standings for supported Sports Hub competitions. Hide-scores settings still apply.
- **Video downloads:** optionally save supported direct video files for offline playback, with separate profile storage, a quota, cancellation and deletion.
- **Your controls:** change ten controller shortcuts in Settings → Controls. Button hints follow your choices. Media Remote users can press Up to focus Search, then OK.
- **Subtitle fixes:** retain dialogue alongside dense signs/forced captions and improve OpenSubtitles download timeouts. The caption fix was confirmed by the issue #25 tester.

Recovery and rewind start **Off** and are saved per profile. Rewind uses 128 or
256 MiB of RAM and holds up to ten minutes, depending on bitrate. History clears
when you stop, change channels/profiles or exit. VLC and multiview do not support
rewind; turn it off before changing audio tracks. These new live TV features
still need physical PS5 testing. [Details](source/native-app/LIVE_RELIABILITY.md).

## Live TV and your own media

- **Free live TV:** accept the disclaimer and choose one or more countries in Settings → Live TV. Channels come from independent third parties; availability and quality vary.
- **One TV guide:** personal IPTV and enabled free channels together, with Now/Next, XMLTV, groups, search and favorites.
- **Automatic channel updates:** choose Off, 1, 3, 6, 12 or 24 hours. The default is six hours while Max'd is open. Refresh waits during playback and keeps the last working list on failure.
- **Personal IPTV:** M3U/M3U8 playlists, Xtream Codes and Stalker/Ministra portals, plus provider movies/series and local resume.
- **USB playlist import:** private copies for the selected profile. USB access may need the bundled helper and a compatible payload loader.
- **Sports Hub:** follow leagues/teams, hide score spoilers and find possible matching TV channels.
- **Experimental multiview:** four SDR channels at once, with one selected for sound. Requires four provider connections.
- **Media servers:** Plex, Jellyfin and Emby.
- **Addons and providers:** Nuvio manifests, supported JavaScript providers, standalone German provider ports and cached-file access through TorBox/Premiumize. Android `.cs3` plugins do not run directly on PS5.
- **Experimental torrents and Web Drop:** send magnets or torrent files from a paired phone/PC browser. Torrent mode is off by default; an optional USB cache needs the helper.

Addons, personal playlists and media access use your own sources and accounts.
The optional free TV list uses public third-party sources. Max'd does not control
those channels; dead or buffering free channels should be reported to their provider.

Downloads support complete direct files and cached debrid links. Keep the app
open until they finish. Live streams, HLS/DASH and USB video downloads are not supported.

## Library and playback

- **Profiles and sync:** up to six profiles, PIN entry, library/watch progress, continue watching and separate Trakt, SIMKL and MDBList choices. SIMKL library browsing is read-only.
- **Discovery:** cast/crew pages, related titles, trailers, library actions, watched controls, new-episode badges and saved source preferences.
- **Search:** multilingual controller keyboard, title suggestions from configured catalogues and an optional top menu with Search.
- **Three players:** Native by default, with optional EVO Player 0.13.7 and VLC 3.0.24. The native media stack includes FFmpeg 9.1.
- **Audio and subtitles:** track/language selection, stereo/surround, volume/sync, subtitle styling and Thai/CJK fonts.
- **Episode controls:** Skip Intro/Recap/Credits, optional next-episode autoplay, embedded chapters and custom seek intervals.
- **Picture:** compatible 4K, experimental HDR10, HDR-to-SDR conversion and optional 120 Hz output. Support depends on your console, display, engine and media; full Dolby Vision/HDR10+ is not supported.
- **TVDB ordering:** supported alternate episode orders with your own TVDB API access.

[Playback details](source/native-app/PLAYBACK_QUALITY.md) ·
[Component versions and deferred updates](source/native-app/UPDATE_STATUS.json)

## Languages, controls and backups

- **Eight menu languages:** English, German, Spanish, French, Arabic, Simplified Chinese, Japanese and Korean. Change Settings → App & Updates → Language, then restart. Advanced help may use English.
- **Controls:** DualSense, supported Media Remote/HDMI-CEC buttons, controller shortcut mapping and separate app-local remote mapping. System-intercepted buttons cannot be reassigned.
- **Appearance:** settings search, reduced motion, higher contrast, interface sounds and controller lighting.
- **Backups:** encrypted profile settings/imported USB playlists, plus optional manual Google Drive sync using your own compatible Google app registration. Account sessions, watched history and resume are excluded.

## Download and install

You need a jailbroken PS5 and a compatible
[ShadowMount+](https://github.com/drakmor/ShadowMountPlus) setup. Follow your loader's
instructions for your firmware.

| Download | Install |
| --- | --- |
| [**ZIP folder**](https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/download/v1.0.1.11-native-experimental/PPSA99288.zip) | Extract `PPSA99288/` into a scanned folder, such as `/data/homebrew/`. The app should be at `/data/homebrew/PPSA99288/eboot.bin`, without an extra folder level. |
| [**FFPFSC image**](https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/download/v1.0.1.11-native-experimental/NuvioMaxd-1.0.1.11-native.ffpfsc) | Put the image in a homebrew location scanned by ShadowMount+. |
| [**Homebrew Store**](https://prosperostore.net/app/PPSA99288/) | Install **Nuvio Max'd 1.0.1.11**. The live listing and ZIP checksum have been verified. |

Close Max'd before updating, keep your app data and use one installation format
at a time. The release includes [checksums](https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/download/v1.0.1.11-native-experimental/SHA256SUMS) and
[matching source](https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/download/v1.0.1.11-native-experimental/NuvioMaxd-1.0.1.11-source.tar.gz).

This build shows one dismissible **Unverified build** notice because the original
offline signing key was unavailable. Normal use remains available.

After launch, sign in or choose Guest, select a profile and add your media sources.
Optional free TV, recovery, rewind and downloads can be enabled in Settings.

## Help and credits

[Report a problem](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues) with your app version, PS5 firmware,
install format, player and what happened. Remove passwords, tokens and private
stream URLs from shared logs.

Nuvio Max'd is an unofficial client and is not affiliated with Nuvio, Stremio or
Sony. It builds on [Nuvio protocols](https://github.com/NuvioMedia/NuvioTVSmart),
[Sp9nky's native Stremio port](https://github.com/Sp9nky/unofficial-stremio-ps5-port)
and [BlackBearReloaded's Prospero UI](https://github.com/blackbearreloaded/ps5-homebrew-ui),
with credited EVO/VLC and media libraries. The live game/download flows were
informed by [NuvioPlusIPTV](https://github.com/homelessbrian/NuvioPlusIPTV).

[Source and build guide](https://github.com/HandshakeHackin/Nuvio-maxd-releases/tree/v1.0.1.11-native-experimental/source/native-app) ·
[Third-party notices](https://github.com/HandshakeHackin/Nuvio-maxd-releases/blob/v1.0.1.11-native-experimental/source/native-app/THIRD_PARTY.md) ·
[GPL-3.0 license](LICENSE) ·
[Optional support on Ko-fi](https://ko-fi.com/handshakehackin)
