## 1.0.1.16 test candidate — keyboard cursor and download space

- Add a blinking Search caret, visible spaces and long-query scrolling, with Arabic/Hebrew placement and a steady Reduced motion cursor.
- Possible #37 follow-up fix: use the correct free-block count for the process identity and distinguish unavailable capacity from a full disk.
- Retain the reporter-confirmed library-read fix, existing saved videos, quotas and the free-space reserve.
- Add native storage, download and multilingual caret regressions. Dependencies are unchanged; console testing is pending.

## 1.0.1.15 test candidate — download library

- Possible fix for #37: read saved-download metadata through opened files and the PS5's imported libkernel descriptor API.
- Keep existing videos, queues, recovery data and offline subtitles. Reject corrupt indexes and symlinks without resetting the library.
- Add private stage/errno diagnostics and real file/HTTP regression coverage.
- No dependency changes. PS5 confirmation remains pending.

## 1.0.1.14 source candidate — issue fixes

- Search keyboard (#36): optional Latin ABC order and separate Square/L1/R1/L2/R2 shortcuts, saved per profile. Reset and failed-save rollback are included.
- SIMKL (#34): keep valid paused records without an inline runtime, normalize poster IDs, and import known TV Next Up without duplicating paused shows.
- Trailers (#33): select a compatible video file by default when available. Unsupported YouTube playback offers an official phone QR, another trailer, or Cancel.
- Includes the previous download queue, recovery and offline-subtitle work. Dependencies are unchanged.

Native PS5 packaging and console testing remain pending. Issue #35 awaits the reporter's crash details; this candidate does not claim to fix it.

# 1.0.1.12 — offline movie and episode access

## 1.0.1.13 test candidate — download queue, recovery and saved subtitles

- Queue up to 20 selected movie/episode sources; download one file at a time.
- Pause/resume the queue and retain private partial files across interruptions.
- Retry connection failures up to three times. Resume only with compatible byte
  ranges, an unchanged strong validator and the same final source URL; restart
  or stop safely when the source changes.
- Save up to four validated subtitle files per completed video and play them
  offline through the normal subtitle picker.
- Keep per-profile files, quotas, cancellation, atomic completion and offline
  startup/PIN behavior. No source URLs or request headers are persisted.
- After an app restart, select fresh sources for queued or interrupted files.
- Test candidate: physical PS5 behavior remains unconfirmed. Dependencies unchanged.


Movie and individual-episode downloads already use private PS5 storage. This
candidate adds access after restarting without an account-service connection:
**Play saved downloads** opens completed files from the last selected unlocked
profile, with local resume. It does not unlock an account profile or send cloud
history changes. PIN-protected profiles still require online PIN verification.

Enable **Settings → Downloads → Video downloads**, select a movie or episode's
source, then **Options → Download video**. Keep Max'd open until finished.
[Offline download guide](source/native-app/OFFLINE_DOWNLOADS.md).

Existing private atomic files, storage limits, cancellation, deletion, direct-file
validation and profile separation are retained. Dependency versions are unchanged.
This candidate needs physical PS5 testing. The published official release remains
1.0.1.11 until a new release is explicitly published.

# Nuvio Max'd 1.0.1.11

- Connection Health checks and shareable reports without private source details.
- Optional Smart Channel Recovery tries up to three matching backups.
- Optional live TV pause/rewind with Native or EVO, using 128/256 MiB of RAM for up to ten minutes depending on bitrate.
- Pick for Me movie discovery, live game details in Sports Hub and optional offline downloads of supported direct videos.
- Per-profile controller shortcut mapping and easier Media Remote Search access.
- Subtitle fixes for dense signs/dialogue and OpenSubtitles download timeouts.
- Includes the refreshed dependency stack, free live TV with multi-country selection, unified guide and selectable playlist refresh.

Recovery and rewind default to Off in Settings → Live TV. Rewind is unavailable
with VLC/multiview and must be disabled before changing audio tracks. Downloads
require the app to remain open and do not support live/HLS/DASH video.

This release passed native compilation, host/CI regressions and
ZIP/native-image/source verification. The new live TV features still need PS5
testing. The issue #25 tester confirmed the caption fix; the OpenSubtitles
timeout change has host regression coverage but no separate tester confirmation.
The expected dismissible Unverified build notice remains.

Install PPSA99288.zip as an app folder, or use NuvioMaxd-1.0.1.11-native.ffpfsc.
Close the app first and retain saved data. Matching source, SHA-256 checksums
and verification details are attached. Source commit:
d5cc7f0ade4c720fc650b7d180561643c31004b8. Content version: 07.001.011.

# 1.0.1.0 — free live TV and a unified guide

- Optional free live TV with a disclaimer and multiple-country selection.
- One guide for personal IPTV and enabled free channels.
- Per-profile automatic channel refresh: Off, 1, 3, 6, 12 or 24 hours, default six. Playback and menus defer refresh; failures retain the previous list and guide.
- Multilingual search keyboard, configured-catalogue suggestions and optional top navigation.
- SIMKL device sign-in, Thai subtitles, start-page selection and saved TV group/channel controls.
- Issue #25's proposed embedded-caption and subtitle-download changes are included; confirmation remains outstanding.
- The dismissible Unverified build notice remains because the original offline signing key was unavailable.

# 1.0.0.19 — detail actions and controller hints

Library membership sync and movie/season/series watched controls from title details (#22); discoverable episode marking; controller glyphs on cast and person pages (#21). Bounded private offline queues, bulk confirmation and profile/service guards. See source/native-app/TITLE_ACTIONS.md.

# 1.0.0.18 — menu languages

Add Spanish, French, Arabic, Simplified Chinese, Japanese and Korean menus, a registry-driven language picker, 425-message core coverage, English fallback, accent/Arabic/CJK menu search and catalog/font/persistence regressions. Keep audio/subtitle and profile/source settings independent.

# 1.0.0.17

- Add saved English/German menus, bundled translations, German-aware settings search and language-independent dialog identities.
- Add TMDB cast/crew photos, person biographies and movie/TV credit browsing through configured addons, with bounded loading, cancellation and back navigation.
- Preserve the reporter-confirmed 1.0.0.16 USB reader behavior and profile-local playlist copies.

## 1.0.0.16 experimental

Unconfirmed USB access candidate: an explicit, bounded reader helper uses the existing local payload loader while Max'd remains sandboxed. Strict playlist validation, private atomic profile copies and diagnostics remain. Physical-console confirmation is pending.

## 1.0.0.15 experimental

Unconfirmed issue #20 USB detection candidate: enumerate mounts despite metadata failure, use known entry-type hints, add private per-mount diagnostics and cancellable scanning. Import security checks and profile-local atomic copies are retained. PS5 confirmation pending.

# Nuvio Max'd 1.0.0.10 experimental — remote remapping attempt

## Remote buttons
- Add Settings > Controls > Remote buttons (experimental) with Test remote buttons and press-to-assign mapping.
- Assign detected Media Remote or TV/HDMI-CEC buttons to Search, Options, Select/Back, navigation, play/pause, playback or seeking. Search uses the same app action as Triangle on the controller.
- Save up to 16 mappings. Change or remove individual mappings, or reset all app remote mappings. Controller controls stay unchanged as a way back.
- Ignore assignment presses, held buttons when switching modes, idle/release sentinels and inputs intercepted by system overlays. A 15-second timeout explains when no button reaches the app.

## This is only an attempt
This is not a confirmed fix for issue #16. PlayStation itself, or your TV, may handle Mute, volume, microphone, PS/Home and branded app buttons before Nuvio receives them. If the app never receives a button press, a setting inside Nuvio cannot remap it. This build does not change controls on the PlayStation home screen or in other apps.

## Testing and installation
Install PPSA99288.zip as an app folder, or use the FFPFSC image. Keep saved user data and the previous installer. Content version: 07.000.010.

Use Test remote buttons first, then assign Search to a detected button and test from Home. Please report the firmware, remote type, physical button, button name/number shown and what happened. Close/reopen to check persistence. Automated host and package checks do not establish PS5 hardware compatibility.

Existing media-server, torrent/Web Drop, HDR and playback features are retained. See TESTING.txt for the full checklist.


# Nuvio Max'd 1.0.0.9 experimental

## Torrent streaming
- Enable Settings > Addons > Peer-to-peer torrents to reveal the torrent hub. Open magnets, info hashes, USB/app .torrent files and direct .torrent URLs; choose a file and resume recent streams separately for each profile.
- Improve read/seek buffering, container header/tail retention and numerical DHT bootstrap. Use a configurable 1, 2, 4 or 6 GiB rolling cache and two tracker workers.
- Pair a phone or PC using the Web Drop QR screen on the same trusted LAN. The temporary listener uses port 8088, expires after ten minutes and requires console confirmation before opening a received torrent. Closing the QR, changing profiles or disabling torrents stops it.

## HDR and existing features
- Add Auto HDR-to-SDR fallback after successful SDR output restoration. The fallback affects only the current playback session; existing saved HDR choices retain their behavior. Require native HDR10 and Convert HDR to SDR remain available.
- Preserve Plex, Jellyfin, Emby, issue #14 authenticated artwork/connection persistence, IPTV and previous subtitle/playback fixes.
- Fix torrent worker shutdown and reject malformed metadata lengths before arithmetic or allocation. Adapted from chewlord76/nuvio-torrent-edition with attribution included.

# Nuvio Max'd 1.0.0.8 experimental

- Fix authenticated Media Servers artwork and verify saved connections after writing. Connections and private caches stay separate for each profile.
- Include the issue #14 password-keyboard fix with masked Basic Latin input. The reporter confirmed that keyboard fix on firmware 7.00; connection persistence after a real console restart still needs confirmation.
- Add experimental Plex, Jellyfin and Emby browsing, search, playback and server watch progress under Settings → Account & Services → Media servers.
- Include dependency maintenance, Native/EVO HEVC base-layer filtering, PCM Night Mode, guide clock correction, chapter controls and optional subtitle auto-sync.

Replace the existing PPSA99288 app folder with the ZIP contents, or replace the old FFPFSC image. Keep user data to preserve profiles and saved connections. Use one install format at a time.

This is an experimental prerelease. Host and package verification do not establish PS5 firmware compatibility, real server persistence, HDR output or live service interoperability. Test on console and retain the previous installer for rollback. Do not include account tokens or playable URLs in bug reports.

# Max’d 1.0.0.5

- **Search your Library:** Press Triangle/Options or choose Search to find titles already loaded from the active profile’s selected Library source. Search works alongside type and sorting filters. Clear Search or Circle restores the list.
- **Live TV Now/Next:** Channel cards show current and upcoming programmes when the provider supplies guide data. Supports Xtream short EPG, XMLTV links in M3U playlists and an optional XMLTV URL. Live TV → Options includes guide URL, refresh and on/off controls.
- **New-episode badges:** Series in your Library can show labels such as “New: S2 E3” when synchronized watched history and dated episode metadata identify an aired, unwatched update. Future, unknown, special and in-progress episodes are excluded.
- **Larger external subtitles:** Playback and preview share their size scale, with Extra large (150%) and Largest (200%) options. Existing preferences are retained. [Reporter confirmed #12](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/12#issuecomment-6560822122).
- **Missing Library covers fixed:** Library titles request their own missing metadata instead of depending on Board browsing. [Reporter confirmed #13](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/13#issuecomment-6560101332).

Search and guide/episode caches stay within the active profile/source. Guide requests run in the background; XMLTV documents are bounded and reused across channel pages. Missing guide data leaves channels playable. Episode metadata requests are bounded and do not change watched marks or Library membership.

Library search covers loaded titles; normal Library synchronization continues independently. Guides require matching provider channel IDs and programme data. Episode badges require reliable history and release dates; date-only releases wait until the UTC day has ended. Authored ASS and bitmap subtitles retain their existing behavior.

Automated provider/session, navigation and rendering regressions and PS5 compile/link/import checks passed. The two reported fixes are console-confirmed; the new features still need physical-console/provider acceptance. Existing optional player, HDR and four-screen limitations remain.

Title ID: **PPSA99288**. Package contentVersion: **06.000.005**. Close the app before updating and preserve saved user data. Homebrew Store availability follows catalog approval and deployment.

---

# Max’d 1.0.0.4 — subtitle and Library artwork test

Targeted prerelease for [#12 — subtitle sizing](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/12) and [#13 — missing Trakt Library covers](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/13). Both fixes are included in the same package. **1.0.0.3 remains the current stable release.** Please report test results in the corresponding issue; console confirmation is pending.

- Fixed plain text subtitle playback using smaller sizes than the settings preview. Small, Medium and Large now share one size definition across preview, plain text overlay and libass.
- Added Extra large (150%) and Largest (200%) subtitle sizes, relative to Medium. Existing preferences are preserved; authored ASS and bitmap subtitles retain their existing behavior.
- Fixed missing Library covers depending on metadata previously loaded by the Board. Nearby Library titles now request their own missing artwork through compatible metadata addons.
- Limited metadata work to four requests in flight, retained existing posters and kept stale profile results isolated. An addon response without a poster allows the next compatible metadata addon to be tried.
- Adjusted the larger settings preview so it fits without covering its help text.

Regression tests fail on the unpatched source and pass with these fixes. Real libass pixel tests, subtitle/bitmap/language checks, Library metadata and profile tests, settings/Continue Watching/artwork regressions and PS5 compile/link/import checks passed. Physical-console reporter acceptance remains pending.

See **TESTING.txt** in the downloads for installation steps and issue-specific checks. Close the app before updating and preserve saved user data. Package contentVersion: **06.000.004**; title ID: **PPSA99288**.

---

# Max’d 1.0.0.3

## IPTV Library

- Added A–Z navigation for movie and series catalogs, with common accented letters grouped under their base letter and numbers/other scripts under #.
- Added search across saved movie and series catalogs from the active profile’s imported providers. Results identify the provider and content type; playback and episode lookup use the selected provider.
- Kept search offline-capable, bounded and cancellable, with duplicate removal and protection against stale replies after switching profiles or providers.
- Kept long provider badges inside their poster cards. IPTV titles and resume progress remain separate from addon catalogs and tracker history.

## Playback

- Added embedded chapter navigation and timeline markers for supported Native, EVO and VLC files. Open Options/Up, select the Chapters column, then press Cross to jump. The column appears only when at least two valid chapters exist.
- Improved recovery of the selected audio/subtitle track, pause state, audio sync and PCM gain after playback reopens. Explicit subtitles Off and downloaded external cues are preserved where supported.
- Added a bounded HEVC SPS/VUI fallback for missing colour metadata, while preserving explicit container tags. This does not add Dolby Vision output or change whether the console accepts HDR10 output.
- Limited artwork queues, decoded-image staging and cache metadata to reduce memory pressure during browsing and release resources on shutdown.

- Prevented VLC from retrying failed or canceled Nuvio-owned requests through an unauthenticated HTTP handler. Private stream headers and cancellation remain authoritative.

## Maintenance

- Updated libass to 0.17.5, curl to 8.23.0, OpenSSL to 3.5.9 and nlohmann/json to 3.12.0.
- Adjusted startup ordering to preload VideoDec2 before graphics initialization; decoder queries remain deferred until playback.
- Added checksum-verified dependency builds and refreshed VLC’s dependency links so older libraries cannot silently remain in the build.
- Updated the in-app changelog for this release. Existing automatic update reminders remain available under Settings → App updates.

Saved IPTV search covers catalogs already cached for the active profile; it does not download every provider catalog or search the Live TV guide. Open other categories or All categories to save more titles. Episodes keep their normal season order.

Host regressions and PS5 compile/link/import checks passed. Physical-console playback, old-firmware startup, HDMI/HDR and receiver behavior still need testing. Existing optional/experimental player, HDR and four-screen features retain their limitations.

Package revision: **06.000.003**. Title ID: **PPSA99288**. Close the app before updating and preserve saved user data. Homebrew Store availability follows catalog approval and deployment.

---

# Max’d 1.0.0.2 — IPTV Library and playback updates

- **IPTV Library:** browse your Xtream provider’s movies and shows in a separate sidebar tab. The tab appears only when the active profile has a service offering VOD. Recognized Xtream get.php playlist links can supply the account too; ordinary M3U playlists do not automatically provide a VOD library. Includes provider/category filters, category search, seasons and episodes.
- **Saved catalogs and resume:** keep cached IPTV catalogs during provider outages and resume IPTV titles separately for each profile.
- **Clearer provider errors:** separate guidance for possible provider outages, unavailable titles, rejected access and connection limits. Decoder failures are not labeled as provider outages.
- **Playback updates:** EVO 0.13.0, optimized GPU YUV uploads and Native 10-bit VP9 hardware selection with software fallback when the console refuses it.
- **Xtream categories:** list a live channel in every category assigned by its provider, while keeping one channel identity.
- **Addon/profile polish:** bounded, best-effort addon manifest refresh, search text cleared on profile changes, and improved text layout.
- **Build maintenance:** payload SDK 0.45 with the verified media-library set. Existing HDMI-CEC support and VLC compatibility safeguards are retained.

This follows the import and playback requests in [issue #10](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/10). Large live imports, experimental four-screen TV, PCM boost and audio/subtitle sync from 1.0.0.1 remain included.

## Testing

This is a public test release. Sixteen host verification groups passed, including GPU rendering, EVO decode/seek, VP9 Profile 2 software decode, simulated hardware setup, IPTV discovery/cache/isolation, Xtream imports, tracker contracts, navigation, updater and playback lifecycle. PS5 linking/import checks and deep image/ZIP/source verification passed. These checks do not establish physical-console GPU performance, HDR acceptance or decoder compatibility.

Please try this version and report results in issue #10. See [TESTING.txt](TESTING.txt). For an existing IPTV account, use Live TV’s sources/filters menu → **Check IPTV Library availability** if needed. A live-only provider keeps the VOD tab hidden. VOD network catalogs support up to 100,000 entries / 128 MiB; cache writes have smaller storage bounds. Choose a smaller category for oversized catalogs. Generic M3U VOD inference, DRM, EPG and recording are not added.

For four-screen TV, start with SD channels and a provider allowing four simultaneous connections. VLC’s standalone upscalers/equalizer UI are not embedded; ShadowMount+ remains a separate console update. Native HDR still requires console/output compatibility. Please include the version, player, steps and sanitized playback logs if a problem remains; omit stream URLs, usernames, passwords and tokens.

Package revision: **06.000.002**. Title ID: **PPSA99288**. Close the app before updating and preserve saved user data. Store availability follows catalog approval and deployment.

---

# Max’d 1.0.0.1 — Live TV imports, multiscreen and audio controls

- Fixed large Live TV imports reported in [issue #10](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/10). Channel lists now support up to 100,000 channels and 128 MiB. Xtream channels are parsed individually to reduce temporary memory use; authentication and category metadata retain smaller limits. Xtream VOD/series libraries are not imported.
- Added experimental four-screen Live TV. Open Live TV’s sources/filters menu → Four-screen TV, then choose four different channels from the current page/filter. D-pad focuses a tile, Cross listens to it, Square replaces it, Triangle opens it full-screen, and Circle exits.
- Added PCM volume/boost from 50–300%, with 100% as default. Boost can distort loud peaks; compressed bitstream audio is never amplified.
- Added audio sync from −2 to +2 seconds and subtitle sync from −10 to +10 seconds. Positive audio delay makes sound later relative to the picture; positive subtitle delay shows captions later. Defaults persist in Settings → Audio/Subtitles.
- Added playback menu controls: Left/Right selects Audio/Subtitles; L2/R2 adjusts sync in 50 ms steps; L1/R1 changes Audio volume; Triangle resets the selected column. Active bitstream playback needs PCM before live boost adjustments.

## Four-screen testing limits

Your provider must allow four simultaneous connections. Start with SD channels. The grid uses independent software previews up to 640×360, one audio output, and bounded queues; sources must be SDR and no larger than 1920×1088. Four HD feeds may exceed console performance. 4K/HDR sources are rejected in the grid; normal full-screen playback retains Native, EVO and VLC options.

Host playback, gain, sync, import and grid-control tests passed. The PS5 build and installer checks passed, including matching image/ZIP contents and source hashes. Four live streams, console GPU/CPU performance and Bluetooth sync still need physical-console confirmation. This is a public test release; please report results in issue #10 with sanitized playback logs if problems remain. Keep a known-working installer for rollback.

Package revision: 06.000.001; title ID: PPSA99288. Preserve existing app user data when updating. Homebrew Store availability follows catalog approval and deployment.

---

# Max’d 1.0.0

- Added playback badges for resolution, HDR/SDR, source audio channels, codecs and release types such as WEB-DL, Blu-ray and DVD-Rip.
- Added Live TV with M3U and Xtream Codes, channel search, groups, favorites and recent channels.
- Added anime intro/credits timings through AniSkip and optional Anime-Skip.
- Added settings search and a Watch trailer action on movie/show details.
- Recent sources appear faster while fresh results load in the background.
- Fixed audio-track changes losing playback position or pause state.
- Fixed seeking back after playback ends getting stuck buffering; added clearer queue/seek diagnostics.
- Improved audio/video cleanup and optional VLC seek, HEVC recovery and HLS shutdown.
- Includes Trakt phone pairing, provider, profile, history and updater improvements.

The affected tester confirmed the audio/source fixes in [issue #8](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/8#issuecomment-6294939778). Provider compatibility work relates to [issue #3](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/3); tracker and updater work relates to [#2](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/2) and [#7](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/7). Anime timings adapt [community PR #6](https://github.com/HandshakeHackin/Nuvio-maxd-releases/pull/6).

Live TV requires your own playlist/server. Anime-Skip is optional and requires a client ID; AniSkip does not. Some trailers are unavailable when their host requires unsupported playback methods. Native is the default player; VLC remains optional. HDR output depends on the console/display path.

Version 1.0.0. The legacy tag suffix is retained so older in-app updaters can discover this release. Host and package checks passed; console acceptance of the combined new features remains pending. Homebrew Store availability follows catalog approval and deployment.


---

# Nuvio Max'd 0.5.34 — playback recovery, profile PINs and watch history

## Changes since public 0.5.32

- Bundled Hebrew font fallbacks for menus, title details and subtitles. The 0.5.33 test reporter confirmed Hebrew text and Torrentio content display correctly.
- Fixed relative HLS segment addresses after redirects and added clearer errors when a source returns a web page. Hidden torrent results now have an explanation without automatically enabling peer-to-peer.
- Added a masked, controller-operated numeric keypad for profile PINs, avoiding the PS5 system keyboard's suggestion/history path. Server-side PIN verification remains in place.
- Fixed Native HLS audio choices across unrelated video variants and stopped reading inactive audio playlists. This is a candidate fix for the buffering report in [#7](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/7#issuecomment-6253227197), not confirmation for every live-stream/provider stall.
- Removed the 50-title Continue Watching cutoff and corrected imports for percentage progress with a known duration, mixed seconds/milliseconds and short videos. Addresses [missing titles feedback](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/7#issuecomment-6253252186); exact-account confirmation is pending.
- Preserved cached Continue Watching during tracker outages and kept episodes marked completed after rewinding within the same playback.
- Added stalled torrent recovery with retry backoff while retaining downloaded pieces.
- Updated optional VLC's PS5 decoder integration to upstream 0.4.5 fixes, including repeated playback, interlaced timing and VP9 handling. Improved live buffering/cancellation, bounded large-picture memory, coded/visible picture handling and a one-time software retry when buffered video produces no picture.
- Fixed VLC callback lock ordering during seeks and an audio-output-open failure deadlock; added the newer decoder’s picture-metadata import.
- Added independent RGB/BGR HDR color checks. Existing HDR pixel-format selection remains; this is not a new universal HDR fix.

## Test this version

Install **0.5.34**, then use **Native** first to retest the same stream that stalled. Also compare Continue Watching using the same profile and watch-progress source as mobile, and try the profile PIN keypad. Optional VLC is under **Settings → Video → Playback engine**; changes apply to the next stream. VLC remains experimental and requires PS5 testing.

If an old updater crashes, manually replace the installation while preserving saved app data. Use `PPSA99288.zip` for folder/store installs or `NuvioMaxd-0.5.34-native.ffpfsc` for compatible image installs. Existing 0.5.33 test downloads remain unchanged. Homebrew Store availability depends on catalog merge/deployment; verify its displayed version before installing.

Host tests exercise real FFmpeg/HTTP HLS rendition selection, playback, audio switching, seeking, EOF/replay, redirects and cancellation. All 80 account/profile tests and the production Continue Watching history checks pass. Native PS5 build, package verification and release CI results are recorded in the attached validation report. These checks do not replace testing on a physical PS5. Native remains default; EVO and VLC are optional. Tracker application credential requirements remain unchanged.

Please reply in the relevant [issue](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/7) with version 0.5.34 and your results. If a stall persists, attach a fresh sanitized playback log after reproducing it; keep passwords, PINs, tokens and signed stream URLs out of reports. Additional provider-coverage differences tracked in [#3](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/3) are not all resolved by these changes.

---

# Nuvio Max'd 0.5.32 — MAX'D icon and updater shutdown fix

## Changed

- New MAX'D family app icon: angular M/play mark, prominent MAX'D lettering and smaller NUVIO label, using Nuvio teal, white and pink/purple. The PS5 app, GitHub page and tagged store icon use matching artwork.
- Guarded a missing episode-task cancellation flag during shutdown. Closing the app before starting an episode task could crash before the updater's exit handoff, causing its helper to cancel installation. This is a candidate fix for the updater portion of [issue #7](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/7), pending confirmation on the affected PS5.

## Important installation guidance

If Install and close crashes in your current version, install 0.5.32 manually from GitHub, or through Homebrew Store once its listing shows 0.5.32. Keep your saved app data. A newly downloaded image cannot repair the updater code still running in an older installation. The automatic image installer requires a compatible FFPFSC install, payload loader and ShadowMount+ API; folder installs use store/manual replacement.

The fresh-launch shutdown regression reproduced a segmentation fault before the fix and passes afterward. All 28 updater transaction tests pass. Full CI and native package verification evidence are included in native-validation.json. These checks do not prove PS5 helper/mount/exit behavior; affected-console confirmation is still needed.

## Existing features and open reports

The 0.5.31 provider-download and multiple-profile Continue Watching fixes are retained. Reporters confirmed those improvements; [#4](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/4) is closed. [#3](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/3) remains open for the remaining difference in provider/source coverage compared with desktop. No additional provider-coverage change is included in 0.5.32.

Hebrew characters displaying as question marks, also reported in [#7](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/7), remain under investigation and are not fixed in this release. Tracker setup limits and experimental HDR/EVO/VLC behavior remain as documented; Native is the default player.

See the [testing guide](https://github.com/HandshakeHackin/Nuvio-maxd-releases/blob/builds/v0.5.32/native-app/TESTING-0.5.32.md). Please reply in the relevant issue if the problem persists, with the version and sanitized logs. Do not post passwords, account tokens, PINs or stream URLs.

---

# Nuvio Max'd 0.5.31 — Continue Watching, trackers and playback fixes

## Fixed

- Continue Watching keeps valid entries when a profile's sync response contains an unreadable record. Readable entries remain cached; incomplete responses cannot infer deletions or replace cloud history. Candidate fix for [issue #4](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/4#issuecomment-6249838477).
- Provider script downloads use the PS5's direct nonblocking socket setter, avoiding a curl path that can report Unsupported protocol (curl 1) before any HTTP response. Candidate fix for the attached log in [issue #3](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/3#issuecomment-6249405789); affected-console confirmation is still needed.
- Fixed a race during recovery from a failed compressed-audio output port to PCM.

## Added

- Trakt, SIMKL and MDBList connection options under Settings → Account & Services → Tracking accounts ([request #2](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/2)).
- Separate Library Source and Watch Progress settings. Defaults remain Nuvio Library / Nuvio Sync; only connected services become selectable, and connecting one does not change your selections.
- Per-profile tracker connections, source choices, resume caches and offline retry, with temporary Nuvio fallback when a selected service is unavailable. Trakt/MDBList libraries use watchlists; SIMKL uses its tracked library. Custom external lists are not included.

## Playback changes

- Prefer BGR HDR10 and change displayed buffers in place, retaining RGB fallback for rejected formats. Removed the unregister/re-register fallback.
- Improve low-frame-rate scheduling for Native/EVO when Prefer 120 Hz is accepted, resetting on pause, buffering, seeks and output changes. VLC does not use this scheduler.
- Protect video textures with GPU fences before overwrite/teardown while retaining owned decoder-frame copies.

The playback work adapts [ProsperoTube](https://github.com/blackbearreloaded/ProsperoTube), with source/license notices retained. These are experimental improvements, not a confirmed solution to every HDR rejection, judder or audio issue. Native remains the default; EVO and VLC remain optional.

## Setup and testing

Trakt/SIMKL phone pairing currently requires registered application credentials configured in their menus; shared app registrations are not bundled. MDBList connects with a personal API key. See [tracking setup](https://github.com/HandshakeHackin/Nuvio-maxd-releases/blob/builds/v0.5.31/native-app/TRACKING-0.5.31.md) for connection/import options and limits. Never share keys or tokens in issue reports.

76 account/HTTPS/profile/sync tests pass, including the reproduced partial-snapshot failure. An approved real Nuvio account's profile-scoped resume reads matched its cloud data; it contained no unreadable records and did not reproduce the reporter's failure. Read-only account checks do not establish PS5 UI, PIN, cross-device write or playback acceptance.

Targeted provider, HDR/pacing/GPU, software-GL rendering, EVO and audio-recovery checks passed during development; full release CI evidence is included in native-validation.json. The native build resolves all 412 imports, and all 146 packaged files match extraction and ZIP verification. PS5/reporter retesting remains necessary. Please reply to the linked issue if the problem persists, with version and sanitized logs.

Keep existing app data when updating. The release includes the install ZIP, FFPFSC image, matching source archive, checksums and testing notes. The Homebrew Store catalog update is submitted separately; availability follows maintainer merge/deployment.
