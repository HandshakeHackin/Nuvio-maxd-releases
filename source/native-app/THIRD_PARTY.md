# Third-party code, tools and assets

Nuvio Max'd is licensed under the GNU General Public License v3.0 (see
`LICENSE`), as required by the GPL-licensed code it includes and links (the
FFmpeg build it uses is GPL-3.0-or-later). It is an unofficial port and is not
affiliated with or endorsed by Stremio.

This native adaptation incorporates [Sp9nky/unofficial-stremio-ps5-port](https://github.com/Sp9nky/unofficial-stremio-ps5-port), commit a4b12fb515a3044f073f4befba0dd90d8244eddd (GPL-3.0), including its UI and integrated playback engine. Nuvio account integration and the Nuvio Max'd interface and branding have been added.

## Code included in this repository

The standalone German provider ports are pinned to
[dw98-git/nuvio-german-providers](https://github.com/dw98-git/nuvio-german-providers),
commit `ab054659edcdfee0599a50af0e219509d835415c` (GPL-3.0), which ports
[Bnyro/GermanProviders](https://github.com/Bnyro/GermanProviders) for Nuvio.
Twenty unmodified JavaScript bundles run in the existing bounded QuickJS
runtime. Original modular source, build inputs, license, hashes and the native
module mapping are in `third_party/cloudstream-ports/`. The app verifies each
bundle's SHA-256 before execution. It never executes Android `.cs3` bytecode.
The host build lock has a recorded Undici maintenance update; see
`third_party/cloudstream-ports-patches/`. Original upstream hashes and the local
patch are both verified; the twenty runtime bundles remain unchanged.

The optional Free Live TV feature uses public catalogue and programme data
from [jyotiprakash101/nuvio-livetv](https://github.com/jyotiprakash101/nuvio-livetv),
the data source used by Horizon Home Kit. Its independently written GPL client
copies no upstream implementation code. Data-source credits and reviewed
revisions are in `app/licenses/free-live-tv/NOTICE.txt`; channel listings and
video content retain the rights/notices of their respective providers.

| Where | What | License |
| --- | --- | --- |
| `gl/update_channel.cpp`, `update/helper.cpp` | Bundled helper handoff follows BlackBearReloaded's [ProsperoEden](https://github.com/blackbearreloaded/ProsperoEden/tree/868669fe63d44cf41ffe3412aeaac2527cff5f57/headless/update_check), commit `868669fe63d44cf41ffe3412aeaac2527cff5f57`, and the native app kit. The FFPFSC transaction is specific to Nuvio; it uses the documented public HTTP API of [ShadowMount+ 1.7](https://github.com/drakmor/ShadowMountPlus/blob/4cde42a2293756132735d8e4280eb71f089865ee/docs/api.md), rather than its private control protocol. | GPL-3.0-or-later |
| `src/display_output.h`, `src/display_output.cpp`, `tests/display_output_host.cpp` | PS5 output-resolution selection and probe tests adapted from [LoZazaMastro/Stremio-Plus](https://github.com/LoZazaMastro/Stremio-Plus/tree/64d1bfb5b78b3c6a37e013973402f3239bee5df0), commit `64d1bfb5b78b3c6a37e013973402f3239bee5df0`; the VideoOut ABI follows BlackBearReloaded's ProsperoLight, with its attribution retained | GPL-3.0-or-later |
| `native/console_curl.c`, `native/console_curl.h` | libcurl support for PS5 native titles, from [ps5-native-app-boilerplate](https://github.com/blackbearreloaded/ps5-native-app-boilerplate) (BlackBearReloaded; its `gmtime_r` follows Howard Hinnant's public-domain `civil_from_days`) | GPL-3.0-or-later |
| `native/ps5-app.ld` | linker layout, from ps5-native-app-boilerplate's `tooling/native/ps5-pie.ld`, with unwind-table symbols added | GPL-3.0-or-later |
| `native/heap.c`, `native/posix_fixes.c`, `native/ps5_modules.c` | approach and parts adapted from the [Kodi port for PS5](https://github.com/VivaLaVent/kodi-ps5) (Team Kodi / VivaLaVent: `shims/native-app/heap_dmem.c`, `thread_stack.c`, `pipe_fallback.c`, `PS5ImeDialog.cpp`) | GPL-2.0-or-later |
| `native/dlmalloc.c` | Doug Lea's malloc 2.8.6 | MIT-0 |
| `third_party/hui/` | [ps5-homebrew-ui](https://github.com/blackbearreloaded/ps5-homebrew-ui) (BlackBearReloaded), the OpenGL interface toolkit: renderer, controller input, text and shape drawing, glyphs, PS5 display and pad code; vendored at commit `4bd9425` (see `third_party/hui/VERSION.txt`) with local texture updates, display-mode selection and optional refresh requests/readback. Its own notices are `third_party/hui/THIRD_PARTY_NOTICES.md`; the shape shader follows Inigo Quilez's published 2D distance functions (MIT); `stb_truetype` and `stb_image_write` (Sean Barrett, public domain / MIT) are in it; stb_truetype is used by host font tools and stb_image_write is also used by the app artwork cache | GPL-3.0-or-later |
| `native/hui_runtime_shims.c` | process-level runtime shims for the OpenGL runtime, from ps5-homebrew-ui's `src/runtime/runtime_shims.c` (itself adapted from ps5-opengl's `native-app/runtime_shims.c`) | GPL-3.0-or-later |
| `third_party/qrcodegen.c`, `third_party/qrcodegen.h` | [Nayuki QR Code generator](https://github.com/nayuki/QR-Code-generator), C library; license embedded in both files | MIT |
| `third_party/json.hpp` | [nlohmann/json](https://github.com/nlohmann/json) 3.12.0 (Niels Lohmann) | MIT |
| `third_party/stb_image.h` | [stb_image](https://github.com/nothings/stb) 2.34 (Sean Barrett): loads the artwork and icons | MIT / public domain |
| `src/hwdec_ps5.cpp` (hardware video decoding), `native/stubs/videodec2.c` | ported from [Nuvio PS5](https://github.com/theghostonline/Nuvio-PS5) (`app/engine/media/src/evo_vdec_native.c`, Husam Osman, itself built on an open-source GPL-3.0 PS5 media player); the libSceVideodec2 structures and call sequence come from there and from [ProsperoLight](https://github.com/blackbearreloaded/ProsperoLight) (BlackBearReloaded) and [SharpProspero](https://github.com/SvenGDK/SharpProspero) (SvenGDK) | GPL-3.0-or-later |
| HEVC Main10 smaller-pipeline retry in `src/hwdec_ps5.cpp` | adapted from [EVO Player's native decoder](https://github.com/sainsaji/EVO-PLAYER-PS5/blob/21524a4a6effa65312be2026042e44a96efca4c6/projects/evoplayer/media/src/evo_vdec_native.c), commit `21524a4a6effa65312be2026042e44a96efca4c6` | GPL-3.0-or-later |
| `gl/hdr_output.cpp` (in-place HDR10 VideoOut transitions) | call sequence and VideoOut ABI adapted from [EVO Player's native AGC renderer](https://github.com/sainsaji/EVO-PLAYER-PS5/blob/9715f6ee9bf9b53461d6fdf9a2e11b4c48357783/projects/evoplayer/media/src/evo_agc_runtime.c), commit `9715f6ee9bf9b53461d6fdf9a2e11b4c48357783`; VideoOut type definitions credited there to SharpProspero (SvenGDK) | GPL-3.0-or-later |
| `gl/hdr_output.cpp`, `gl/hdr_compositor.cpp` (RGB HDR10 scanout token and channel layout) | [ProsperoLight's shared VideoOut format definitions](https://github.com/blackbearreloaded/ProsperoLight/blob/a6e56cf4e8e9e469d5bc5cc06ff71ad4ca16a6a9/include/ps5_videoout_formats.h), commit `a6e56cf4e8e9e469d5bc5cc06ff71ad4ca16a6a9`; its [validation notes](https://github.com/blackbearreloaded/ProsperoLight/blob/a6e56cf4e8e9e469d5bc5cc06ff71ad4ca16a6a9/docs/VALIDATION.md) record native HDR10 hardware acceptance | GPL-3.0-or-later |
| `src/netstream.cpp` (several connections for big files) | the approach and sizes of Nuvio PS5's `evo_parallel_io.c` | GPL-3.0-or-later |
| `gl/session_watch.cpp` (torrent stream set-up) | follows the behaviour of `createTorrent` in [stremio-video](https://github.com/Stremio/stremio-video) (Stremio) | MIT |
| `third_party/evo/` | EVO Player 0.13.7 video decoder, native decoder, presentation core and clock, commit `08bcab5de76cb7507ecc0bc3e1d4bca9bea13788`. Unmodified upstream files are listed in `UPSTREAM.json`; Nuvio host integration and limitations are described in `INTEGRATION.md`. | GPL-3.0 |

## Linked into the app (downloaded at build time, not included here)

The release `eboot.bin` statically links these. All come from the
[ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk) and its
[PacBrew](https://github.com/ps5-payload-dev/pacbrew-repo) packages
(both GPL-3.0 for their own recipes and code); every library keeps its own
license:

| Component | License |
| --- | --- |
| ps5-payload-sdk `libc.a`, start-up code and system-module stubs | GPL-3.0-or-later; FreeBSD-derived parts BSD |
| ps5-native-app-boilerplate start-up code (`tooling/native/app_crt.cpp`) and the clean-room `sce_module/libc.prx` loader shim shipped with the app | GPL-3.0-or-later |
| [LLVM](https://llvm.org/) libc++, libc++abi, libunwind | Apache-2.0 WITH LLVM-exception |
| [ps5-opengl](https://github.com/blackbearreloaded/ps5-opengl) SDK (BlackBearReloaded), v1.0.2: OpenGL 4.6 on the PS5, with [Mesa](https://mesa3d.org/) and OpenGNM PSBC components. Downloaded at build time (checksum-verified); its license texts and notices are copied into the app (`licenses/ps5-opengl/`) | GPL-3.0-or-later; Mesa MIT; the other parts as stated in the SDK |
| [miniupnpc](https://github.com/miniupnp/miniupnp) (Thomas Bernard): the built-in torrent engine's port mapping | BSD-3-Clause |
| [dht](https://github.com/jech/dht) (Juliusz Chroboczek): the built-in torrent engine's DHT | MIT |
| [FFmpeg](https://ffmpeg.org/) (libavformat, libavcodec, libavutil, libswresample, libswscale), built with `--enable-gpl --enable-version3` | GPL-3.0-or-later |
| [x264](https://www.videolan.org/developers/x264.html) (pulled in by that FFmpeg build) | GPL-2.0-or-later |
| [libcurl](https://curl.se/) 8.23.0 | curl license (MIT/X derivative) |
| [OpenSSL](https://www.openssl.org/) 4.1.0 | Apache-2.0 |
| [libpsl](https://github.com/rockdaboot/libpsl) | MIT; Public Suffix List data MPL-2.0 |
| [libwebp](https://chromium.googlesource.com/webm/libwebp) and libsharpyuv (the posters' format) | BSD-3-Clause |
| [zlib](https://zlib.net/) | zlib |
| [zstd](https://github.com/facebook/zstd) | BSD-3-Clause (dual GPL-2.0) |
| [xz / liblzma](https://tukaani.org/xz/) | 0BSD / public domain |
| [bzip2](https://sourceware.org/bzip2/) | bzip2 license (BSD-style) |
| [GNU libiconv](https://www.gnu.org/software/libiconv/) | LGPL-2.1-or-later |
| [GNU FriBidi](https://github.com/fribidi/fribidi): right-to-left subtitles (Arabic, Hebrew) | LGPL-2.1-or-later |

## Build tools (downloaded at build time, not included here)

| What | License |
| --- | --- |
| [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk): compiler wrappers, headers, sysroot | GPL-3.0-or-later (FreeBSD headers BSD) |
| [LLVM/Clang/lld](https://llvm.org/) 23.1.6 | Apache-2.0 WITH LLVM-exception |
| [ps5-native-app-boilerplate](https://github.com/blackbearreloaded/ps5-native-app-boilerplate) (BlackBearReloaded): native-app converter, signer, asset validation; its converter and FSELF writer are derived from [SharpProspero](https://github.com/SvenGDK/SharpProspero) (SvenGDK) | GPL-3.0-or-later; GPL-3.0 |
| [MkPFS](https://github.com/PSBrew/MkPFS) (PSBrew): packs the `.ffpfsc` image | GPL-3.0 |
| [DirectXTex texconv](https://github.com/microsoft/DirectXTex) (Microsoft): converts the home-screen pictures | MIT |
| [librsvg](https://gitlab.gnome.org/GNOME/librsvg) `rsvg-convert`: renders the UI icons (`tools/make_icons.sh`) | LGPL-2.1-or-later |
| [ps5-homebrew-ui](https://github.com/blackbearreloaded/ps5-homebrew-ui): its `tools/fetch-opengl-sdk.sh` downloads the pinned ps5-opengl SDK | GPL-3.0-or-later |
| [Pillow](https://python-pillow.org/): draws the sample artwork for the screen-preview tool (`tools/preview/make_sample_art.py`) | MIT-CMU (HPND) |

## Assets in `app/`

| What | Source | License |
| --- | --- | --- |
| UI icons (`app/assets/icons_4k/`, made by `tools/make_icons.sh`) | [Stremio/stremio-icons](https://github.com/Stremio/stremio-icons) | MIT (as declared in its `package.json`) |
| Nuvio Max'd icon and menu mark (`app/sce_sys/icon0.png`, `app/assets/icons_4k/logo*.png`) | Original artwork prepared for this project with OpenAI image generation; released with this project. Nuvio identifies the external service, whose branding belongs to its owners. | GPL-3.0-or-later |
| Fonts (`app/fonts/`) | Noto Sans and Noto Emoji (Google) | SIL Open Font License 1.1 (`app/fonts/OFL.txt`) |
| Interface fonts (`app/fonts/Inter-*`, `app/fonts/Montserrat-Medium.ttf`) | Inter (The Inter Project Authors), Montserrat (The Montserrat Project Authors) | SIL Open Font License 1.1 (`app/fonts/Inter-LICENSE.txt`, `app/fonts/Montserrat-LICENSE.txt`) |
| Baked interface fonts (`third_party/hui/assets/fonts/*.huifont`, distance-field renderings made by the toolkit) | Inter, Montserrat, DejaVu Sans Mono (Bitstream, DejaVu), Press Start 2P, Patrick Hand | SIL Open Font License 1.1; Bitstream Vera license for DejaVu (texts beside the files) |
| Interface sounds (`app/sounds/glass/`) | the "glass" sound set of ps5-homebrew-ui (originally ProsperoEden, BlackBearReloaded), generated with ElevenLabs Sound Effects v2 for those projects and prepared by the toolkit's tools; played by the toolkit's mixer (`third_party/hui/src/audio`) | GPL-3.0-or-later, as stated in `third_party/hui/THIRD_PARTY_NOTICES.md` |
| Arabic font (`app/fonts/NotoNaskhArabicUI-*`) | Noto Naskh Arabic UI (Google), as shipped by [Nuvio PS5](https://github.com/theghostonline/Nuvio-PS5) | SIL Open Font License 1.1 (`app/fonts/NotoNaskhArabicUI-NOTICE.txt`) |
| `app/ca-bundle.crt` | Mozilla's CA certificate list, as distributed by curl | MPL-2.0 |

## License texts

`app/licenses/` holds the license text of every component above, with an
index (`app/licenses/README.txt`). The build copies that folder,
`LICENSE` and this file into the app, together with the notices of the toolkit and
of the OpenGL SDK, so they ship inside the `.ffpfsc`.

## Services and runtime

The app talks to Nuvio's public account and device-pairing services (`api.nuvio.tv`, `nuvio.tv/link`) and to configured addons. Metadata and streams belong to their owners. Cinemeta and OpenSubtitles are optional fallback addons. Streams play directly on the console using the integrated torrent engine or the stream's HTTP link. On the console it relies on
[ShadowMountPlus](https://github.com/drakmor/ShadowMountPlus) (drakmor),
[etaHEN](https://github.com/etaHEN/etaHEN) and
[kstuff](https://github.com/EchoStretch/kstuff); none of them is included.

"Stremio" and the Stremio logo are trademarks of their owner. They are used
here only to identify the service this unofficial client connects to.

This project is not affiliated with, endorsed by or connected to Sony
Interactive Entertainment. "PlayStation", "PS5" and "DualSense" are trademarks
of Sony Interactive Entertainment Inc., used only to say which console the
app runs on. No Sony code, SDK, keys or firmware files are included: the
system-module stubs and the `libc.prx` loader shim are independently written
(ps5-payload-sdk, ps5-native-app-boilerplate).

## Episode timings

Intro, recap and credit timings come from [IntroDB](https://introdb.app/) through
its HTTPS API, following the episode mapping used by Nuvio's
`js/data/repository/skipIntroRepository.js`. Requests contain only the IMDb title
ID and season/episode numbers (or a movie flag); no account tokens, playable
URLs or provider headers are sent. Coverage and release timing accuracy vary.
The native implementation validates timings and preserves known post-credit
scenes before automatic transitions.

## 0.5.16 adaptations

Unicode-safe wrapping in `third_party/hui/src/gfx/font.cpp` follows ps5-homebrew-ui commit `aed286b81cdf70a814d3059f54633ba34844e46e` (BlackBearReloaded, GPL-3.0-or-later). The vendored base remains in `VERSION.txt`; only the wrapping function was ported. Native frame-selection principles and the display declaration follow ProsperoLight commit `91c0cf8b6bc6c9cbb2d48c8cc6994fbccaa2d61f` (BlackBearReloaded, GPL-3.0-or-later). Background logging is an independent implementation inspired by ProsperoEden; its reference pin appears in `dependencies.json`. See `UPSTREAM_REFRESH.md` for scope.

## 0.5.17 experience improvements

The preference choices and user-facing features were informed by [Stremio-Plus 0.5.6](https://github.com/LoZazaMastro/Stremio-Plus/tree/64d1bfb5b78b3c6a37e013973402f3239bee5df0) (LoZazaMastro, GPL-3.0). Their integration here is specific to Nuvio. The vendored hui `core/tween.hpp` adds a local UI-only reduced-motion override; original copyright and licensing remain. Subtitle styling uses Nuvio's existing dynamic Unicode font chains and shared preview/playback drawing.

### Subtitle rendering additions (0.5.18)

The original 0.5.18 subtitle adapter used libass and HarfBuzz (MIT-style/ISC),
FreeType (FTL), fontconfig (MIT-style), Expat (MIT) and libpng (PNG Reference
Library License), supplied by the pinned homebrew SDK. Exact license texts are
in `app/licenses/`. Noto Sans CJK SC and Noto Sans Thai are bundled under SIL OFL
1.1; file hashes are recorded in `dependencies.json`. New local playback/subtitle/
audio adapters are GPL-3.0-or-later.

0.5.23 uses ps5-opengl SDK 1.0.2 at a519561626933257213d64a4a8bd5e02b55dceb2. Its runtime is rebuilt with Nuvio's existing driver-owned HDR extension. The toolkit's SDK consumption update follows dbf8286661224c7d8b01fdea62052251eec43eca; local UI adaptations remain. Stream reload selection behavior is independently implemented following NuvioTVSmart 1.2.4 (c003faf6a0641296c5d02914d9ca3b56a6988e9c). Startup stage timing follows ProsperoLight's diagnostics approach; no standalone player or privileged helper is bundled.

0.5.24 adds an independent Nuvio logo lightbar animation. The vendored ps5-homebrew-ui pad wrapper gains bounded light updates, failure suppression, reconnect invalidation and reset-on-close; original notices remain.

### Optional VLC engine (0.5.28)

libVLC 3.0.24 (VideoLAN/VLC authors, LGPL-2.1-or-later) and its selected GPL
plugins are rebuilt statically against the shared FFmpeg 9.1 libraries. PS5 patches,
compatibility code and the hardware decoder module are from
[ZiZc3/VLC v0.4](https://github.com/ZiZc3/VLC/tree/d46be6a68f4244466b041c2dc1b640915ac1a983)
under their original GPL-2.0-or-later notices. libdvbpsi 1.3.3
(VideoLAN/libdvbpsi authors, LGPL-2.1-or-later) supplies MPEG-TS tables for HLS.
Source URLs, hashes, local changes, and the plugin manifest are retained in
`third_party/vlc/`; build with `tools/build_vlc.sh`. The new Nuvio bridges are
GPL-3.0-or-later. License texts travel in `licenses/vlc/` with the app.
No VLC application's Vulkan renderer is bundled.

VLC's native Matroska module uses libebml 1.4.7 and libmatroska 1.7.2
(Matroska project contributors, LGPL-2.1-or-later), plus utf8cpp 3.2.5
(Nemanja Trifunovic and contributors, Boost Software License 1.0). Pinned
release sources and full license texts are included with the test distribution.

## JavaScript provider runtime

QuickJS 2026-06-04 (MIT), retained from the Payload SDK 0.44 library set and linked with the SDK 0.45 toolchain, and a pinned browser bundle of cheerio-without-node-native, CryptoJS, whatwg-url, Buffer and their dependencies. Source/build recipe, lockfile, provenance and notices are in `third_party/provider-runtime/`; notices are copied into the app's licenses folder. Provider host integration is implemented locally.

Noto Sans Hebrew (google/fonts, pinned in dependencies.json) is bundled for UI and subtitle fallback under SIL OFL 1.1; see app/fonts/NotoSansHebrew-LICENSE.txt and NotoSansHebrew-NOTICE.txt.


### Staged next revision playback updates

The optional VLC integration retains VideoLAN libVLC 3.0.24 and uses the shared
FFmpeg 9.1 libraries. The console decoder module is updated from
[ZiZc3/VLC 0.4.5](https://github.com/ZiZc3/VLC/releases/tag/v0.4.5), with selected
vmem, adaptive buffering/cancellation and input-clock patches. The exact upstream
commit and all vendor hashes are recorded in `third_party/vlc/UPSTREAM.json`;
existing VideoLAN and port license notices remain in place.

The blocked-reader torrent recovery and dedicated picture-memory design were
adapted with reference to
[Stremio-Plus 0.5.11](https://github.com/LoZazaMastro/Stremio-Plus/releases/tag/0.5.11)
(GPL-3.0). Completion and tracker-outage behavior follow
[NuvioTVSmart 1.2.7](https://github.com/NuvioMedia/NuvioTVSmart/releases/tag/1.2.7).
The HDR packing audit follows
[ProsperoTV's channel-order correction](https://github.com/blackbearreloaded/ProsperoTV/commit/f984b545).
These are targeted adaptations to Nuvio's existing integration, not imported app
frontends. See `dependencies.json` and `NEXT_REVISION.md` for scope and validation.

The 0.5.34.1 issue #3 candidate additionally adapts the pinned VLC PS5 decoder to
reject unknown-dimension opens and use direct CPU workspace when flexible memory
is unavailable. Local provenance and the modified file hash are recorded in
`third_party/vlc/UPSTREAM.json`; upstream license notices are retained.

## TMDB metadata service

This product uses the TMDB API but is not endorsed or certified by TMDB.
Movie and TV metadata is provided by https://www.themoviedb.org/.
The application's own TMDB registration is configured at build time; no other
application's registration is reused. Third-party provider availability is not
guaranteed by TMDB.

## Anime timing services

Anime timing support is adapted from [Rasmulus's contribution, PR #6](https://github.com/HandshakeHackin/Nuvio-maxd-releases/pull/6), pinned to `0f8bb43ef45541f67757c9dc6887429bae9e148d`, with current-profile integration and timing/fallback corrections. Existing GPL source notices are retained.

[ARM](https://arm.haglund.dev/) maps public anime catalog identities. [AniSkip](https://aniskip.com/) receives a MyAnimeList identity, episode number and file duration. Optional [Anime-Skip](https://anime-skip.com/) receives an AniList identity and the user's configured client ID over HTTPS without redirects. No playable URL, provider headers, debrid credential or Nuvio account token is sent to these services. See [Anime timings](ANIME_TIMINGS.md) for scope and safeguards.

## Staged playback stability backports

VLC late-clock rebuffering and post-preroll discard policy patches are adapted from [LoZazaMastro/Stremio-Plus 0.5.18](https://github.com/LoZazaMastro/Stremio-Plus/commit/1475f4c66202325ff5bfde9e715e1dca4420a248), GPL-3.0. Existing VLC/FFmpeg notices remain. Audio grain ownership and native VideoSurface cleanup are Nuvio-specific implementations following the same lifetime safeguards. The OpenGL SDK download now uses LedyBacer's maintained fork, preserving version 1.0.2 and its existing archive checksum.

## Staged trailer discovery

[TMDB](https://www.themoviedb.org/) video metadata and addon-provided trailer identities support manual trailer selection. This product uses the TMDB API but is not endorsed or certified by TMDB. YouTube is used only for user-selected public trailers; no login cookies, private resolver service or credentials from another app are used. The design was compared with [NuvioTV Enhanced](https://github.com/yesnt10/NuvioTV-Enhanced) at `33097a775120559caa191e3098268c99e4d0b297`; the C++ discovery, response parsing and PS5 session integration are independent implementations.

## Staged upstream adaptations (2026-11-02)

The next revision compares [NuvioTV beta.9](https://github.com/NuvioMedia/NuvioTV/releases/tag/1.1.0-beta.9), its [Night Mode](https://github.com/NuvioMedia/NuvioTV/pull/4366) and [LFE downmix](https://github.com/NuvioMedia/NuvioTV/pull/4367) changes, [NuvioTVSmart 1.3.1](https://github.com/NuvioMedia/NuvioTVSmart/releases/tag/1.3.1) chapter/title, subtitle timing and trailer-language behavior, and [ProsperoTV guide correction](https://github.com/ThatGuyKalvin/ProsperoTV/commit/d8410e5b4bd6). The linked-channel C++ PCM processor, conservative cue-timing matcher, session integration and guide offset handling are Max’d-specific implementations. Chapter label classification adapts the GPL-3.0 Smart TV rules; ordinary chapters and post-credit scenes retain their protection. Existing upstream copyright notices remain.

Three ISC-licensed libass hardening patches retain their original source notice in [third_party/libass/LICENSE](third_party/libass/LICENSE). Patch commits and checksums are recorded in dependencies.json and [the patch notes](third_party/libass/README.md). The next package includes the ISC notice.

## 1.0.0.20 feature references

[abbaskip/Nuvio-ReSeq](https://github.com/abbaskip/Nuvio-ReSeq/tree/3c7bd94dd1ae596fef6ff983518b121b5e261040) (GPL-3.0), especially its TVDB, Stalker portal and Drive-sync behavior, was reviewed as a compatibility reference. The native C++ feature modules are implemented in this source tree and keep the app's GPL-3.0-or-later notices. No Android runtime or provider application credentials were imported.

Optional episode-order metadata is supplied by [TheTVDB.com](https://thetvdb.com/), with the user's own appropriate API access. Google Drive is an optional user-authorised encrypted backup destination. Max'd is not endorsed by these services or portal/content providers.

## Current component baseline — 1.0.1.4

The isolated build uses LLVM 23.1.6, Payload SDK 0.45 and the PacBrew 0.41.1 library prefix, with a fully rebuilt source-pinned overlay. Native/EVO/VLC share FFmpeg 9.1; libVLC remains 3.0.24. EVO decoder/presentation sources are 0.13.7 with the recorded Nuvio HEVC patch. Its private Dolby Vision parser and standalone frontend are not linked. VLC port 0.6.1 was reviewed; its standalone frontend changes do not replace the embedded modules.

The refresh includes zlib 1.4, zstd 1.6.0, XZ 5.8.4, libpsl 0.23.3, fontconfig 2.18.4, libiconv 1.19.1, miniupnpc 2.3.5, dht 0.28, libebml 1.4.7 and utf8cpp 4.2.1. Original component licenses and new notices are preserved. The packaged CA data is the checksum-verified November 5 Mozilla/curl bundle. STB image, truetype and image-write headers are updated at their recorded upstream commit.

Montserrat is 7.222. Noto Naskh Arabic 2.021 hinted faces replace legacy Arabic UI faces while retaining the loader filenames; their OFL notice ships with them. Existing Inter faces already match release 4.1. Other bundled font sources remain pinned. All eight menu languages retain their existing translations. Provider package integrity, compatibility adapters and notices are recorded in third_party/provider-runtime.

## NuvioTVLauncher feature inspiration

The native start-page, remembered TV groups, channel customization and backup
selection behavior was inspired by Br0ck25/NuvioTVLauncher (GPL-3.0), reviewed at
7867b98484a6fb2c4af4914abe494c825c2fc541. Max'd uses independent C++ implementations.
See app/licenses/nuvio-tv-launcher/ for credits and source provenance, including
NuvioMedia/NuvioTV and homelessbrian/NuvioPlusIPTV. Android-specific code is not bundled.

## Thai subtitle fallback

`app/fonts/NuvioSubtitleFallback-Regular.ttf` is a renamed OFL-1.1 derivative
of the unchanged bundled Noto Sans, Noto Sans Thai and Inter regular faces.
It preserves their complete Unicode coverage and merges their layout tables;
no console font is used. See its adjacent NOTICE and original font licenses.
The reproducible fontTools recipe and input/output pins are recorded in
`dependencies.json`. Native/EVO and VLC use it when the requested subtitle
font cannot supply a glyph, including Thai text without a language tag.

The 1.0.1.4 maintenance batch additionally uses Expat 2.11.0, HarfBuzz 15.2.0,
seven checksum-pinned libass patches, stb_image 2.34 and stb_image_write 1.19.
Provider host build dependencies have a declared local lockfile patch; provider
bundles retain their original hashes. See the component receipts in dependencies.json.

## 1.0.1.5 reliability references

The EVO software decoder timestamp backport follows upstream commit
9495870a8a3f4f6ae57e641d84d1c41fa53d97d0 (GPL-3.0-or-later). Its reversible
patch and original 0.13.7 file hashes remain in third_party/evo/UPSTREAM.json.

The native library/resume identity fixes and preservation checks were informed
by NuvioMedia/NuvioTVSmart 1.5.2, commit
441c6fe290b32f90bd42ad260b7f95e2b9300e52 (GPL-3.0). These are independent C++
adaptations; no Smart TV JavaScript runtime is bundled. UPDATE_STATUS.json records
the review, including behaviors already covered and work deferred.

## 1.0.1.6 feature references

The live Game-panel and complete-file offline-download flows were reviewed in
[homelessbrian/NuvioPlusIPTV](https://github.com/homelessbrian/NuvioPlusIPTV),
release **1.2.0-beta.4.3**, commit
`1335624c611f61bcb67cf7ca9b2152db7f96dd50` (GPL-3.0). Credit to homelessbrian and
the NuvioPlusIPTV/Nuvio contributors. This integration uses native PS5
implementations, not the Android application or its bytecode. The reviewed
source-file Git object IDs and scope are recorded in `FEATURE_PORTS_1.0.1.6.json`.
The existing ReSeq/ESPN schedule and channel matching are retained. Game details
use public ESPN summaries and official standings; availability and delay vary.
The optional downloader handles complete direct HTTP(S) files, keeps request
URLs/headers in memory, and publishes completed profile-local files atomically.
USB persistent media and segmented/live recording are outside this batch.

## Local search-caret integration (1.0.1.16)

The existing vendored ps5-homebrew-ui Font header exposes its raw advance measurement
through measure_visual for an already shaped caret prefix. Normal text measurement,
rendering, licensing and pinned upstream versions are unchanged. Max'd's own
FriBidi wrapper supplies the logical-end mapping used by the search field.

## Native Usenet integration

Standalone NNTP/Newznab support is maintained in `src/usenet*`. Stored RAR4/5 header mapping is adapted from NuvioMedia/nuvio-usenet-engine commit `aaaf67ef1fd08db4c8e6202816f7a2d51ae10452` (GPL-3.0-or-later), including upstream adaptations from AltMount (Javier Blanco, MIT) and rardecode (Nicholas Waples, BSD). Full licenses, attribution and the pinned source reference are included under `third_party/usenet-reference` and packaged under `licenses/usenet-reference`.
