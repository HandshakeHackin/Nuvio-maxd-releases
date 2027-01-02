# Keyboard caret and download capacity — 1.0.1.16 test candidate

Search now shows a blinking typing cursor, including after spaces, with long-query
scrolling and RTL placement. Reduced motion keeps it steady. This candidate also
corrects privileged free-space accounting and distinguishes unavailable readings
from a full disk. [Test checklist](TESTING-ISSUES36-37.md). Saved files and pinned
dependencies are retained. Console confirmation remains pending.

# Download library fix — 1.0.1.15 test candidate

Possible fix for issue #37's download-library read error. Saved files are retained;
download metadata uses opened files through the PS5's imported descriptor API.
[Short test checklist](TESTING-ISSUE37.md). Dependencies are unchanged.
Native packaging and console confirmation are tracked separately.

# Issue fixes — 1.0.1.14 source candidate

- [Search keyboard settings](KEYBOARD_SETTINGS.md): Latin ABC order and per-profile keyboard shortcuts.
- [SIMKL resume and posters](TESTING-ISSUE34.md): missing-runtime handling, TV Next Up and normalized images.
- [Trailer fallback](TESTING-ISSUE33.md): compatible video files and an official YouTube phone QR.

Includes download queues, recovery and offline subtitles from 1.0.1.13. Native
PS5 packaging and console verification remain pending. Dependencies are unchanged.

# Offline download startup — 1.0.1.12 candidate

Saved movies and individual episodes can now be opened after restarting without
a connection to the account service. The last selected unlocked profile can
open completed local media without becoming an authenticated online profile.
PIN profiles still require online verification.

[Offline download instructions and limits](OFFLINE_DOWNLOADS.md). No dependency
versions change. Host, native-package and physical-console verification are
reported separately with the delivered candidate.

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
These additions need PS5 testing. [Details and test checklist](LIVE_RELIABILITY.md).

# Subtitle download test — 1.0.1.10

This build tries a fix for OpenSubtitles downloads timing out during playback.
Subtitle downloads now use the console's DNS lookup on the existing background
worker, including redirected downloads. HTTPS verification, retry and size limits
remain in place. It also includes the earlier caption fix from 1.0.1.9.

Please retest OpenSubtitles while the same affected source is playing in Native
and EVO. This is an unconfirmed test; see [test details](TESTING-ISSUE25-SUBTITLE-DNS.md).

# Earlier caption update — 1.0.1.9

This build tries another fix for #25: subtitles disappearing after busy signs or
on-screen text in Native and EVO. It keeps upcoming dialogue while older subtitle
events expire, within the existing memory limits. Select the same affected stream
and retest both engines, including a seek back through the scene.

This is an unconfirmed test. The separate OpenSubtitles timeout is still being
investigated. See [test details](TESTING-ISSUE25-READAHEAD.md).

# Controller and Search updates — 1.0.1.8

Issue #30: use Up at the top of a browsing page to focus Search, then OK. Down or
Back restores the prior focus. Top-navigation users can press Up from the tabs.
Settings > Controls > Controller button mapping changes ten controller shortcuts
per profile. Logical actions retain their usual meaning on each screen. Native
button glyphs follow assignments. Select/Back/navigation and dialog/keyboard input
stay standard; remote mappings remain separate. Reset and failed-save rollback
are included. Physical console acceptance remains outstanding.

# Native Nuvio Max'd for PS5

## Dependency refresh — 1.0.1.4 candidate

The next candidate updates the playback, networking, text and image libraries,
including FFmpeg 9.0.3, HarfBuzz 15.2.0 and two additional libass fixes. It also
refreshes provider dependencies and build tools. Your existing setup and profile
settings continue to work. This is a maintenance build; it does not yet confirm
a fix for the remaining subtitle or German-provider reports.

## Standalone German provider ports — 1.0.1.3 test

Add `https://raw.githubusercontent.com/Bnyro/GermanProviders/master/repo.json`,
or reload Addons if it is already saved in your Nuvio account. Select the
repository card and enable the providers you want. Twenty bundled PS5 ports
include KellerKino, FilmPalast, Moflix, ARD and Arte. Seven repository entries
currently have no PS5 port and are marked unavailable. No extra device or
server is needed; Android `.cs3` files are not executed.

Sources that fail to load remain visible. Select one to retry or remove it.
An existing cached manifest is retained when refresh fails. Provider switches
and settings stay in the selected profile. The original authors, GPL license
and preferred source are included; see [third-party notices](THIRD_PARTY.md).
Console playback still needs testing.

## USB torrent cache and provider recovery — 1.0.1.2 test

Choose **Settings → Torrent settings → Cache location** for Internal SSD or
USB 0–7. USB caching needs the existing payload loader on port 9021. Stop
playback before changing the location. Unavailable USB storage uses bounded
RAM for the rolling buffer; settings and torrent metadata remain internal.

Missing provider scripts now trigger one refresh of the configured repository
and a retry of the same provider's current path. See the [test checklist and
limits](TESTING-ISSUES28-29.md). Both changes need tester confirmation.

## Automatic channel updates

Choose **Settings → Live TV → Channel list auto-refresh**: Off, 1, 3, 6, 12 or
24 hours. The default is six hours, saved per profile. Loaded free/personal lists
and the unified guide refresh while Max'd is open; playback and menus defer the
request. Failures keep the previous working list. See [details](PLAYLIST_REFRESH.md).

## Search and navigation (#19)

Search now has a multilingual controller keyboard and title suggestions from
configured searchable catalogues. Press L1/R1 to change the keyboard language
or Options for the PS5 keyboard. Enable **Settings → App & Updates → Top
navigation** for a dedicated Search tab. The choice is saved for each profile.
See the [quick guide and testing checklist](SEARCH_NAVIGATION.md).

## Thai subtitle compatibility (#27)

A bundled fallback supports for Thai text with missing or incorrect
language tags, including ASS files requesting unavailable fonts. Downloaded
Windows-874/TIS-620 files marked as Thai are decoded correctly. Original fonts,
styles and timing remain available. See [test details](TESTING-ISSUE27.md).

## Unified TV guide — 1.0.1.0

Open **Settings → Live TV → Unified TV guide** to browse your IPTV sources
and enabled free channels together. Channels show their source and keep their
own guide, favorites and playback details. Individual source views remain
available. See [details](UNIFIED_TV_GUIDE.md).

## Optional free live TV

Enable **Settings → Live TV → Free live TV**, accept the disclaimer, choose one or more
countries and open the free channels. No IPTV subscription or setup server is
needed. Personal playlists remain available. Free channels are supplied by
third parties; availability and quality vary. See [details and sources](FREE_LIVE_TV.md).

## Subtitle test fix (#25)

The **1.0.1.1 test** preserves active dialogue when dense ASS signs fill the
event limit, shares DNS addresses between downloads, and handles stream-worker
thread exhaustion. It follows the reporter's continued Native/Torbox failures;
console confirmation remains outstanding. See the
[follow-up and short test checklist](TESTING-ISSUE25-FOLLOWUP.md).

The earlier attempt keeps more embedded subtitle packets during multilingual
read-ahead bursts and gives subtitle downloads a longer connection window with
one retry. Downloads remain bounded and cancel when leaving the video.
See [test details](TESTING-ISSUE25.md). PS5 confirmation is still needed.

## Start page and TV controls

Choose a start page for each profile in Settings → App & Updates. Live TV now
remembers each source's last group. Press Options on a channel to rename it,
hide it or choose another copy; restore hidden channels in Sources & filters.
The new settings are translated and included in encrypted backups.
See [details and credits](LAUNCHER_FEATURES.md) and [test checklist](TESTING-1.0.0.28.md).

## Offline release checks

Signed package metadata and file hashes identify changes to release files,
including credits and license notices. Verification runs locally in a background
worker; a dismissible warning preserves normal playback and profile settings.
See **Settings → App & Updates → Build authenticity & credits** and
[implementation, signing and limits](BUILD_INTEGRITY.md).


## 1.0.0.26: age ratings

Movie and series details show published TMDB certifications beside their metadata.
Choose **Settings → Account & Services → Age-rating country**. The badge names
its country; US is the fallback and missing ratings stay hidden. The preference
is saved per profile. See [behavior and checks](AGE_RATINGS.md).

## Component versions

The app now builds with LLVM 23.1.6, PacBrew 0.41.1, FFmpeg 9.1 and
OpenSSL 4.1.0, with refreshed EVO, provider, compression, networking and text
dependencies. SDK 0.45 and OpenGL 1.0.2 remain pinned. Use the
[isolated build instructions](DEPENDENCY_REFRESH_BUILD.txt) and
[release checklist](TESTING-1.0.0.26.md).

The 1.0.1.5 candidate adds EVO decode-timestamp forwarding and type-aware
library/resume identities. [Update status](UPDATE_STATUS.json) records the
implemented work, existing reliability safeguards and deferred component updates.

## 1.0.0.19: detail actions and controller hints

Press **Options** on movie/series details to manage library membership, watched
marks or trailers. Bulk season/series changes ask for confirmation and use known
released episodes. Cast/person pages now show controller icons. See
[behavior, sync scope and checks](TITLE_ACTIONS.md).

## 1.0.0.18: more menu languages

Choose English, German, Spanish, French, Arabic, Simplified Chinese, Japanese or
Korean in Settings > App & Updates > Language, then restart Max'd. The six new
catalogs cover 425 core menu/control messages, with English fallback for remaining
help and status text. Arabic text is shaped/reordered; CJK fonts are bundled.
Audio/subtitle preferences and addon content remain independent. See
[coverage, contributing and checks](MENU_LANGUAGES.md).


## 1.0.0.17: interface language and people browsing

Choose **Settings → App & Updates → Language → Deutsch**, then restart the app
for German menus. English remains available and is the fallback. This is a local
app preference; audio/subtitle languages and addon metadata remain independent.

On a movie/series detail page press **R2** for the cast/crew photo row. Select a
person for biography, birth details and movie/TV credits. Select a credit to open
its title through the configured addons. Circle returns through the bounded
history. Missing metadata/photos use fallbacks. No extra payload is needed for
these two features. See [implementation and checks](PEOPLE_AND_LANGUAGES.md).


The interface uses BlackBearReloaded's `ps5-homebrew-ui` (Prospero UI), with
spring-driven carousels, artwork crossfades and translucent player panels. Series
have a selectable season row and a horizontal episode carousel with 640×360
thumbnails, descriptions and watch-progress indicators. Films show their poster
beside metadata and stream cards. These layouts follow the artwork-focused
approach in [Stremio-Plus](https://github.com/LoZazaMastro/Stremio-Plus).

This folder contains the Nuvio Max'd **native PS5 source**. The OpenGL
interface, addon requests and player run together in one process and are
packaged as a single FFPFSC image.

The v0.5.13 episode prompts show controller symbols: press D-pad Down to
select Skip Intro, Skip Recap, Skip Credits or Next Episode, then use the cross
button shown on the selected card to confirm.

For downloads, installation, debrid setup and Watch Progress settings, start
with the [main README](../README.md). This guide covers how the native app works,
how to build it and what the tests verify.

## Playback and accessibility settings

v0.5.17 adds subtitle styling with a live preview, custom D-pad and shoulder-button seek intervals, an adjustable next-episode countdown, reduced motion, higher contrast and private runtime/crash diagnostics. See [EXPERIENCE_UPDATES.md](EXPERIENCE_UPDATES.md) for settings, diagnostic files and verification limits.

## Experimental EVO video engine

The optional engine includes EVO Player **0.13.7**'s video decoder and
presentation core, pinned to commit `08bcab5de76cb7507ecc0bc3e1d4bca9bea13788`.
Choose **Settings → Playback engine → EVO Player 0.13.7 (experimental)**,
then open a stream. The saved choice applies to the next stream; Nuvio native
remains the default and can be selected again from the same menu.

Nuvio keeps stream selection, controls, audio, subtitles, progress sync and its
HDR/display output. This does not include EVO's standalone interface, audio
passthrough, interpolation or automatic refresh switching. Both video engines
use the PS5 hardware decoder service. Dolby Vision Profile 5 is rejected;
compatible HDR10 base layers are supported. See [integration details](third_party/evo/INTEGRATION.md).

For console testing, compare the same SDR and HDR10 streams on both engines.
Check camera pans, pause/resume, seeking, Skip Intro, audio/subtitle selection
and next episode. Try Prefer 120 Hz where supported. The log names the engine
and records shown fps, dropped frames and buffering. Host tests cover real SDR
and 10-bit HEVC decoding, B-frame draining, seek flushing, owned buffers and
24/120 presentation timing; console hardware and native HDR still need testing.

## Accounts, addons and Watch Progress

QR pairing saves the login in app storage and refreshes it when needed. Temporary
network failures preserve the session; a revoked refresh token requires signing
in again. Pairing and token expiry use server time so an incorrect console clock
doesn't immediately expire a valid code. Signing out clears the account caches.

Enabled standard addons and the saved library load from Nuvio's **primary
profile**. Cached addons remain available during a sync outage. Manifest,
catalog, metadata, search, stream and subtitle requests keep the addon's
configuration path and query parameters intact.

Watch Progress uses Nuvio Sync for **profile 1**, through
`sync_pull_watch_progress`, `sync_push_watch_progress` and
`sync_delete_watch_progress`. Movie and episode resume positions, duration and
completion are shared with other devices using the same account, primary
profile and Nuvio Sync progress source.

Progress is written every 30 seconds during playback, on pause and on stop.
Remote progress is checked at startup/sign-in, every minute while idle and
through Settings → Watch Progress. Offline updates are saved in an account-scoped
queue, with a two-minute retry backoff or a fresh attempt after restart.

Newer remote updates win conflicts. Pushes merge the profile snapshot to retain
other devices' entries; an empty or unreadable response never triggers an empty
replacement. Removing a title from Continue Watching uses the delete RPC.
Only portable progress fields are uploaded. Stream URLs, playback headers and
addon credentials aren't included. Guest progress stays local; secondary
profiles and Trakt/Simkl progress sources aren't supported yet.

## Connected Services

Settings → Connected Services connects TorBox and Premiumize and lets the app
resolve cached files requested by AIOStreams. TorBox supports phone QR pairing
and API keys. Premiumize supports API keys; its QR flow needs a registered app
client ID, so it isn't included in this build.

Import connections from Nuvio Sync reads provider credentials and the resolver
preference from profile 1. Import is explicit and read-only: connecting or
disconnecting locally doesn't change another device. Imported credentials are
cleared when signing out or changing accounts; manually entered connections
stay on the PS5. Credentials are stored separately in app data with mode 0600
and aren't included in logs, progress uploads or packaged images.

Resolution checks the provider cache before requesting a file. It preserves
the selected filename/episode and uses the original download link, including
Premiumize's `link` rather than its converted `stream_link`. Uncached files
aren't queued for download. Provider instructions survive local resume saves
and are resolved again when playback resumes. Provider keys and addon proxy
headers aren't forwarded to the resulting media URL.

Instant playback prepares the focused stream first, then other candidates in
the selected addon filter. The default is two candidates, with a setting for
Off or one to five. Ready cards reuse the prepared original-file link; selecting
an in-flight candidate joins its request. Links stay in memory for five minutes
and are cleared when connections change. Leaving the list cancels pending work.
One background resolution runs at a time, capped at six starts per minute and
thirty per hour. Manual playback bypasses the background budget. Resume and
matching next episodes use the same cache and resolver.

Cloud Library isn't implemented yet. Live provider access and PS5 interaction
still need console testing. See
[CONNECTED_SERVICES.md](CONNECTED_SERVICES.md) for the test checklist.

## Browsing and playback

Home catalogs follow Nuvio's `showInHome` and required-search rules. Other
required extras can use addon defaults. Loading or empty Home/Addons pages keep
the left menu accessible, and catalog errors are logged separately from empty
results. The reported blank AIOMetadata home page remains under investigation.

The stream picker has addon filters, dark rounded cards and size, language,
video and audio badges. L1/R1 switches addons, Up from the first stream opens
the filter row and Triangle refreshes results. Filtering keeps the original
playable stream index. Badges come from addon text and filenames; size can also
come from `behaviorHints.videoSize`. Custom image-badge rules aren't synced.

Direct HTTP/debrid links and their required headers go to the built-in player.
Raw torrents use the integrated engine only when **Peer-to-peer torrents** is
enabled in Settings; the default is off. A direct URL takes priority when an
addon also includes a torrent hash. Account and addon services need internet
access, but you don't need a separate local Nuvio server.

In v0.5.9, common decoded YUV formats keep their native dimensions. The app copies
decoded planes before the hardware buffers are reused, uploads them to the GPU
and converts them into a native-sized RGB10_A2 surface (8-bit RGBA for uncommon
software formats). The converted YUV picture retains 10-bit precision until
final composition. Compatible HDR10 pictures now use experimental 10-bit
BT.2020/PQ output; SDR scanout stays 8-bit. Display fitting preserves
cinema crops and sample aspect ratio. Low-aligned 10-bit hardware output and
high-aligned P010 are handled explicitly, including the logged 3840x1606 crop
that previously produced a green picture in the fallback path.

The hardware decoder releases idle codec workspaces when switching codecs.
H.264 and HEVC Main10 setup get a bounded depth-1 retry if the larger pipeline
fails, with failed allocations released first. The Main10 retry adapts EVO
Player's memory fallback within this app's player. The full EVO app isn't bundled.
Parallel downloads share a cooldown and failure budget; terminal failures cancel
workers, and DNS/resource failures have bounded retries.
Parallel DNS failures have a separate three-failure budget, preventing serial
failures from taking the longer retry path used for a temporarily busy server.

The default **Display output → Follow PS5** reads the full console resolution
before EGL opens and selects 1080p, 1440p or 2160p. The temporary VideoOut handle
is closed before EGL starts. Explicit overrides apply after reopening the app.
A failed probe or display request falls back to 1080p with an on-screen notice;
it never changes the decoded source dimensions. Render size and the console's
startup configuration are reported separately. Use the TV's signal information
to confirm the actual HDMI resolution.

The frame loop follows the display backend's accepted 60/120 Hz rate, limiting
extra submissions when swap returns early. This does not change the source
frame rate or add motion interpolation. Timing logs restart after pauses and
buffering so they measure active playback.

Settings → Display refresh defaults to **60 Hz**. **Prefer 120 Hz** requests the
SDK's supported high-refresh mode at the selected resolution. Close and reopen
the app to apply it. If the output cannot accept 120 Hz, the SDK keeps 60 Hz;
the playback details report the accepted rate, not the request. 24 fps can have
an even five-refresh cadence at 120 Hz, while 60 Hz alternates frame durations.
This option still needs console testing and does not add interpolated frames.

`player: presenting` logs the texture dimensions, bit depth and alignment.
`player: quality` and the player controls show picture/render dimensions, color
conversion, accepted refresh rate and stereo output. `display:` records startup
resolution selection.
Presentation errors stop playback with a message. Videos above 4096 pixels per
side are rejected.

Fresh settings default to **Auto (HDR or SDR fallback)**. Existing saved HDR choices remain unchanged. **Require native HDR10** retains strict output failure behavior; **Convert HDR to SDR** always tone-maps. Compatible
PQ/BT.2020 YUV pictures bypass SDR tone mapping. The final shader packs exact
RGB10A2 pixel words into the existing BGRA8 EGL attachment, and VideoOut reads
those words as 10-bit BT.2100 PQ. Blending, dithering and sRGB conversion are
disabled for that final pass. This uses the pinned OpenGL SDK without changing
its buffer registration or context ownership.

Controls use a separate premultiplied sRGB overlay, converted to BT.2020 and
composed in linear light at 100-nit white. Mode changes drain GPU work and the
flip queue before changing the registered buffer attributes in place. Refused
HDR or missing post-flip HDR confirmation triggers tone mapping in Auto mode only after SDR output restoration succeeds. The fallback lasts for that playback session and does not rewrite the saved HDR preference. Require native HDR10 stops playback on failure. If returning
to SDR is refused, the app keeps packing HDR pixels while it retries, so menu
pixels aren't interpreted in the wrong format.

The v0.5.12 SDR option replaces the old film-style curve and sample-specific
exposure gain with luminance-based extended Reinhard mapping. It uses a valid
MaxCLL or mastering peak, otherwise 1000 nits, and encodes the mapped display
light with the BT.1886 ideal-black response. BT.2020 colours are fitted into
BT.709 around neutral at the same mapped luminance, avoiding hard channel clips.
This only affects explicitly converted HDR pictures; SDR sources and native PQ
output bypass the tone map. Colour and motion improvements need PS5 validation.

Native HDR is not yet console-verified. Source mastering-display/content-light
metadata are not forwarded. Dynamic HDR10+ metadata, HLG and complete Dolby
Vision processing aren't implemented; Dolby Vision profile 5 has no compatible
HDR10 base and is rejected in native HDR mode. Audio is decoded to stereo,
including Atmos-labeled sources. DRM, arbitrary JavaScript plugins and
external-player-only links aren't supported.

The v0.5.12 test build addresses an HDR output rejection seen on firmware 11.00
with v0.5.11: VideoOut returned `0x80290003` (invalid pixel format) for the BGR
HDR10 request. The candidate uses ProsperoLight's hardware-tested RGB HDR10
format and matching red-in-low-bits packing. GPU checks cover all 1,024 channel
values and cropped 4K one-pixel detail. This preserves PQ, 10-bit precision and
the configured render resolution; acceptance on Nuvio Max'd still needs a
console test. Output errors now include the failure stage and return code.

The v0.5.13 console test still rejected that RGB format on firmware 11.00.
The v0.5.14 package corrects the missing main application attribute: it now uses
`0x62000000`, with `attribute2=0` and `attribute3=0x40040`, following ProsperoLight 01.000.095 for older-firmware compatibility. [ProsperoLight's porting documentation](https://github.com/blackbearreloaded/ProsperoLight/blob/a6e56cf4e8e9e469d5bc5cc06ff71ad4ca16a6a9/docs/PORTING.md)
identifies the main attribute as required for the public HDR-capable VideoOut
profile. The game category and direct-memory budget remain the same. A shared
validator runs before compilation, in host checks, when recording build info,
and against metadata extracted from the final image. This verifies the declared
profile; HDR acceptance and motion cadence still require console testing.

The target firmware range is **9.00 and above**, where the required jailbreak,
kstuff-lite and ShadowMount+ work. **Firmware below 9.00 needs testing.** This
range describes intended support; it has not been verified on every version.

Console reports on firmware 11.20 confirm earlier builds' startup, QR sign-in,
1080p playback and HEVC Main10 decoding. v0.5.9 corrects known 10-bit packing,
resolution, H.264 setup and DNS retry problems, but recent console feedback still
reports choppy 1080p HEVC and haze or moving background pixels in otherwise
smooth 4K playback. Their cause remains unconfirmed. Live account sync and other
firmware versions remain unverified. See [playback quality](PLAYBACK_QUALITY.md)
for the video/audio path, equipment limits and the remaining HDR checks.

## App updates

Settings → App updates uses the public download feed and a bundled payload
helper to replace the FFPFSC after the app exits. This path needs ShadowMount+
1.7 and still needs a console test. See [UPDATING.md](UPDATING.md).

## Build on Linux or WSL

Use the versions and checksums in [dependencies.json](dependencies.json).
You'll need LLVM/Clang/lld 18 or newer, g++, zlib development headers, Python 3,
git and zip, plus these components:

1. **PS5 payload SDK 0.45**, including its playback and networking libraries.
2. **ps5-native-app-boilerplate** at the recorded commit. Build
   `build/host/ps5-native-tool`, reproduce `runtime/libc.prx` with
   `tools/rebuild-libc.sh` and check the runtime checksum.
3. **ps5-homebrew-ui** at the recorded vendored base, with the local adaptations.
   `native-app/tools/fetch_opengl_sdk.sh` downloads verified OpenGL 1.0.2; the
   build validates the manifest and every SDK file even when GL_SDK is supplied.
4. **MkPFS 1.1.0** at the recorded revision. Install its Python dependencies and
   set MKPFS to a wrapper invoking that version. The older boilerplate toolchain
   remains pinned for native SELF/libc generation.

The maintenance output pins also record the original SDK prefix. To reproduce
those binaries, use `/workspace/nuvio-maintenance-libs` as the maintenance work
directory, and export `CPPFLAGS=-I/workspace/nuvio-maintenance-libs/sdk/target/user/homebrew/include`
before running `tools/build_maintenance_libraries.sh BASE_SDK /workspace/nuvio-maintenance-libs`.
The include path is needed for libass's early iconv header check. Use the resulting
`/workspace/nuvio-maintenance-libs/sdk` as `PS5_PAYLOAD_SDK`; keep the base SDK unchanged.
The recipe validates every source and recorded output hash. The codec/scaler archives
were independently rebuilt for 1.0.0.8; their old and new hashes, tool hashes and
reproduction result are recorded in `DEPENDENCY_REBUILD_1.0.0.8.json`. Other work paths can
embed different compiler/configuration paths in FFmpeg archives and pkg-config files.

From the repository root, set the paths to your toolchain and build:

```sh
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
export BOILERPLATE_DIR=/path/to/ps5-native-app-boilerplate
export GL_SDK=/path/to/ps5-opengl-sdk-1.0.2/sdk
export LLVM_CONFIG=llvm-config-19
export MKPFS=/path/to/ps5-native-app-boilerplate/.deps/MkPFS/.mkpfs-run-linux
bash native-app/gl/build.sh PPSA99288 "Nuvio Max'd"
```

Set `COMPILER_RT` if LLVM puts `libclang_rt.builtins-x86_64.a` outside its resource
directory. `JOBS` defaults to 4.

The build also compiles `update/helper.cpp` as a payload and bundles it as
`nuvio-updater.elf`. It never needs to be downloaded separately.

The build produces `native-app/dist/PPSA99288/`, `PPSA99288.zip` and
`PPSA99288.ffpfsc`. The FFPFSC wraps an exFAT filesystem in a PFSC-compressed PFS
container, with the app files at the inner filesystem root. Licenses and
`build-info.json` travel with the app. Effective exFAT mount permissions still
need checking on the console.

## Run the host checks

Install g++, pkg-config, OpenSSL/curl development packages, the FFmpeg CLI and
avcodec/avutil/avformat/swscale development packages, EGL/GL development packages and
Mesa. From the repository root:

```sh
bash native-app/tests/run.sh
```

For an optional UI preview using the production login, film, series, home and playback screens:

```sh
bash native-app/tests/preview.sh
```

The v0.5.14 suite has **227 tests and 27 display-selection assertions**:

| Area | Checks | What they cover |
| --- | ---: | --- |
| Account and HTTPS | 52 | Pairing, sessions, addons, catalogs, progress, read-only provider import, form requests and redirect restrictions |
| Connected Services | 16 | Cached-file resolution, provider choice, exact episode/file selection, cancellation, QR pairing, credential storage and sanitized failures |
| Instant playback | 26 | Original-link reuse, expiry, resume identities, next-episode isolation, bounded cache/budgets, cancellation, adopting pending work, settings changes and focus/filter priority |
| Navigation | 6 | Empty/loading pages, catalog arrival and normal card navigation |
| Stream cards and series | 12 | Addon formatting, filters, season selection, episode focus and late artwork |
| Episode playback | 35 | IntroDB timings, skip targets, credits/countdown, cancellation, season rollover and direct/resolvable debrid quality matching |
| Decoder setup | 10 | Simulated platform failures, allocation cleanup, codec switching and bounded retries |
| Video packing, GPU presentation and pacing | 22 | 8/10-bit planes, crops/strides, neutral HDR-to-SDR shadows, colour balance/gamut, peak metadata, exact 10-bit HDR packing, UI luminance, native 4K detail and 60/120 Hz scheduling |
| HDR output transitions | 8 | Refused switches, flip-queue drain, post-flip confirmation, timeout, SDR restoration and handle ownership |
| Display selection | 27 assertions | Full output vs pane dimensions, 1080p/1440p/4K selection, overrides, failed queries and handle cleanup |
| Display refresh lifecycle | 6 | Pre-EGL 120 Hz request, 60 Hz fallback without resolution loss, failed requests/readback and confirmed-rate reporting |
| Network | 6 | Reads/seeks, recovery, shared cooldown, cancellation and bounded DNS retries |
| FFPFSC updater | 28 | Release selection, title/path/hash checks, cancellation, mounts, disconnected storage, verified backups and atomic replacement failures |

Account checks use production C++ and curl against a local HTTPS fixture.
Decoder setup, display selection and HDR transition checks simulate PS5 platform
calls. GPU checks use Mesa, including
an actual H.264 High clip with B-frames and a one-pixel 3840x2160 checkerboard
through the UI renderer, plus all 1,024 levels in packed HDR output and HDR
controls at 100-nit white. Network checks use a local server and injected DNS
failures. These checks don't establish PS5 GPU performance, live Nuvio account
sync, personal debrid-provider connectivity or firmware compatibility.

Release validation fully extracts the image, compares every packaged file hash
and checks the native SELF and title metadata. See the
[release guide](../ps5/GITHUB.md) for the verification command and asset names.

## Source and licenses

The native UI and player are adapted from
[unofficial-stremio-ps5-port](https://github.com/Sp9nky/unofficial-stremio-ps5-port)
at commit `a4b12fb515a3044f073f4befba0dd90d8244eddd`. Nuvio branding and protocols
come from [NuvioTVSmart](https://github.com/NuvioMedia/NuvioTVSmart).
This is an unofficial client. See [LICENSE](LICENSE) and
[THIRD_PARTY.md](THIRD_PARTY.md) for component details.

## JavaScript provider repositories (0.5.29 test build)

Standard Stremio addons remain supported. Settings > Addons > **Add addon or plugin URL** also accepts a raw Nuvio provider manifest with a `scrapers` list. Select its repository on the Addons page to enable individual providers, then open a title. Providers start disabled and run separately from normal addon requests. Movie/episode IDs are mapped to TMDB through metadata rather than passing IMDb IDs to TMDB scrapers.

The isolated QuickJS runtime includes common HTML, cryptography and URL helpers. Providers requiring unsupported APIs, custom settings or browser challenges may not work. See [testing and limitations](TESTING-0.5.29.md). Console compatibility remains unverified until tested on PS5.

## Tracking accounts (0.5.31 test build)

Settings → Account & Services now includes Trakt, SIMKL and MDBList connections,
plus independent Library Source and Watch Progress selectors. Both default to
Nuvio. See [Tracking setup and testing](TRACKING.md), including the application
registration required for Trakt/SIMKL phone pairing in this test build.

## Staged Live TV

The next build adds M3U playlists and Xtream Codes live channels in a dedicated tab. See [Live TV](LIVE_TV.md) for setup, controls, limits and testing status. The published 0.5.34.3 test package does not contain this staged feature.

## Staged anime timings

The next build adds free AniSkip and optional Anime-Skip coverage alongside IntroDB. See [Anime timings](ANIME_TIMINGS.md) for setup, contribution provenance, profile handling and validation limits.

### Staged settings search

Select **Search settings** at the top of Settings, enter words from a setting name, description or category, then select a matching result to open or change it. Search ignores letter case and searches every category. Cancelling leaves settings unchanged. Pending packaging and PS5 testing.

### Staged trailers

From a movie or show's details, press **Options → Watch trailer**, select a trailer, and return with Circle when finished. The selected player is used. Trailer playback leaves title watch progress/history and trackers untouched. Discovery uses addon trailer metadata and our TMDB application registration. Direct HTTPS trailers and supported public YouTube MP4/HLS sources can play; YouTube restrictions or unsupported playback methods can make individual trailers unavailable. No browsing autoplay is enabled. See [trailer setup and limits](TRAILERS.md).

### Staged source-list caching

Returning to the same title or episode can show recent eligible sources immediately while refreshing in the background. Torrent descriptors last up to five minutes; stable direct URLs last sixty seconds. Signed links and credential-bearing resolver payloads are not reused. Reload forces a fresh search. The bounded cache is session-only, scoped to profile and addon/provider options, and is cleared on profile changes. This reduces repeated empty-list waits without treating cached availability or seeder counts as a fresh check.

## Staged IPTV Library

The next build adds a separate **IPTV Library** sidebar page for movies and
series from VOD-enabled Xtream services, including recognized Xtream M3U export
links. It stays hidden for live-only services, retains cached browsing during
outages, and keeps provider playback/resume separate from addon catalogs and
Nuvio/tracker history. See [IPTV Library](IPTV_LIBRARY.md) for controls, limits
and validation. This is staged source, not a replacement 1.0.0.1 installer.


## Optional torrent hub (1.0.0.9 experimental)

Enable **Settings > Addons > Peer-to-peer torrents** to reveal Torrents in the sidebar. The hub accepts magnets, info hashes, local USB/app .torrent files and direct HTTP(S) .torrent URLs. Choose a video from multi-file torrents, search local files, and resume recent streams independently for each profile. It uses the native player even when EVO/VLC is selected. Disabling torrents stops its network engine and removes the hub.

The rolling disk cache offers 1, 2, 4 or 6 GiB (default 6); stop playback before resizing it. Download scheduling prioritizes blocked reads and the playback position, retains container headers/tails, and performs bounded sequential readahead. DHT bootstraps with numerical IP routes without waiting for DNS. Two tracker workers run concurrently. Discovery speed still depends on reachable peers, trackers and network access.

**Phone / PC Web Drop** starts only when its QR screen is opened. Scan that QR on the same trusted Wi-Fi network; the URL includes a random pairing token. The listener uses port 8088, lasts ten minutes, and stops on QR closure, profile change, disabling torrents or app shutdown. It accepts a magnet or up to 4 MiB of torrent metadata, rejects cross-origin submissions, and holds one pending item. Confirm **Open torrent** on the console before anything starts or uploaded data is saved. The local HTTP link is not encrypted; use it on a trusted LAN and keep the QR private. No router mapping is requested for this listener.

The integration adapts [chewlord76/nuvio-torrent-edition](https://github.com/chewlord76/nuvio-torrent-edition) at commit `8e34590582ad89c0f12182289f83c2526bd47c4a` under the repository's GPL license. Its torrent engine/parser/stream changes and hub were reviewed and adapted into the existing app; the current Plex/Jellyfin/Emby integration, authenticated artwork, verified connection persistence and playback improvements are retained. Hardware testing is required before treating this experimental build as console-verified.

## Game panel and offline downloads

Enable Sports Hub, then open **Game details** on an event or press **R3 / Game**
while watching a channel opened from Sports Hub. The panel offers events, stats,
line-ups, top players and the official standings where the competition provides
them. Hide Scores applies to the panel too. Standings may not include games
still in progress.

Enable **Video downloads** in Settings. Open a movie or episode's sources, press
**Options → Download video**, and confirm the file size. **Downloads** in the menu
shows progress, offline playback, cancellation and deletion. This build saves
complete direct files and cached debrid file links in this PS5's saved storage,
separately for each profile. Set the storage limit in Settings; completed videos
are never automatically deleted. Keep the app open until finished. Completed
videos survive a restart. Version 1.0.1.13 queues up to 20 selected sources,
keeps private partial files and retries recoverable connection failures. Choose
fresh sources after an app restart; compatible partial files are reused. Live
channels, streaming playlists and USB download storage are not included.

Embedded audio/subtitle tracks remain in the video. Choose **Downloads → a
completed video → Save subtitles** to save selected external captions before
going offline. See [offline downloads](OFFLINE_DOWNLOADS.md) for queue controls,
recovery, storage limits and supported subtitle files.


### Pick for Me

Open **Pick for Me** when you are unsure what to watch. Choose **Discover**, your
movie library, or one of your configured movie catalogues. Set a genre, era and
optional maximum US age rating, then choose **Pick a movie**. **Pick again** gives
you another choice; **View movie** opens the usual title and source menu.

Filters are saved separately for each profile. Watched filtering uses known
movie history and checks IMDb/TMDB aliases where available. Discovery starts
with a score of at least 6 and 500 votes, and can widen those two limits when
needed; genre, era and rating limits stay strict. A rating limit excludes titles
without a verified US rating. Discovery and list sampling have fixed request,
time and size limits, so an empty search can be retried. Availability still
depends on your addons. This tab does not include movie streams.

## 1.0.1.21 test

See [the test checklist](TESTING-ISSUES37-42.md) for the checked PLT storage lookup candidate and standalone Usenet streaming. In Settings > Account & Services > Usenet streaming, add your own NNTP provider and Newznab indexer, test the connections and enable search. Direct yEnc videos and stored RAR4/5 archives are supported in this first test; compressed/password-protected and nested archives are not. Credentials stay private to each profile. No companion server or video disk reservation is needed.
