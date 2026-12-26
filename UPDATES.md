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

# 1.0.1.11 — official release

Promoted the verified 1.0.1.11 release to official/latest on GitHub and disabled
the prerelease flag. Published binaries, source archive, tag and checksums are
unchanged. Feature limits and test results below still apply.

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

# 1.0.1.10 — subtitle download timeout test (#25)

Subtitle downloads resolve each new host through console DNS on the existing
background worker. Every redirect keeps its original hostname for TLS and uses
private address overrides. One request-wide 60-second deadline, at most eight
redirects, one fresh DNS/connect retry and the 8 MiB decoded-body limit remain.
No new resolver service or dependency version is introduced. Account and add-on
transport remains unchanged. Diagnostics include phases and counts without URLs,
credentials or subtitle content.

The previous transport stalls with resolver-thread creation denied in real pinned
curl 8.23.0. The new route passes that fixture plus cold-CDN redirects, six parallel
playback transfers, strict TLS, cancellation, retries and bounds. Both host and
PS5-compiled bridge tests verify resource cleanup, budgets and concurrent pools.
The 1.0.1.9 caption fix is retained. Physical confirmation remains outstanding.

# 1.0.1.9 — subtitle read-ahead test (#25)

A reproduced ASS event-limit bug discarded future dialogue after dense sign
subtitles. Whole packets now wait in the bounded pending queue until expired
events free space. Queue overflow preserves earlier cues. Seeking clears deferred
work, and a full track does not block the other languages.

The renderer regression fails on 1.0.1.8 and passes with this change. The candidate
also covers multi-rectangle packets, overflow and seeking. Physical confirmation
of #25 remains outstanding; this does not claim to fix OpenSubtitles timeouts.
No dependencies change. Existing features, downloads and profiles are retained.

# Update status — 1.0.1.8

- **Remote-friendly Search:** press Up at the top of a page, then OK on Search. Down or Back returns to the same place. Works with the side menu and top tabs.
- **Controller button mapping:** Settings > Controls lets each profile change ten shortcuts and reset them. Button hints follow the assignments. Navigation, Select, Back, dialogs and keyboards keep working normally.
- **Retained features:** Pick for Me, Sports Game details, optional video downloads, live TV and the previous playback/dependency updates.

No dependency versions change. Build/package/CI verification is pending. Physical PS5 testing remains outstanding.

# Update status — 1.0.1.7

**Pick for Me** helps choose a movie when you do not know what to watch.
Use Discover, your movie library or an installed addon list. Choose a genre,
era or maximum US age rating, skip known watched movies, then pick or reroll.
The result opens the normal title and source menu. Filters stay with each profile.

The picker resolves IMDb/TMDB history aliases, cancels stale profile/page/filter
requests and uses bounded requests and catalogue samples. Genre, era and age
filters stay strict when score/vote limits are broadened. Unrated titles are
excluded when an age limit is selected. Menus and new release notes are translated
into all eight interface languages. Physical PS5 testing remains outstanding.

No dependency versions change. The Game panel, optional video downloads,
FFmpeg 9.1, and the previous progress/playback fixes are retained. The
[component tracker](source/native-app/UPDATE_STATUS.json) still records all
47 components and deferred upgrades. Build/package/CI verification is pending.

# Update status — 1.0.1.6

This development build adds the Game panel and optional offline video downloads.
It retains the verified FFmpeg 9.1, EVO timing and typed progress changes from
1.0.1.5. Complete build/package checks and console acceptance remain gates for
this new candidate. Earlier workspaces and published assets are preserved.

| New work | Status | Scope |
| --- | --- | --- |
| Live Game panel | Implemented; verification pending | Events, stats, line-ups, top players and official standings for supported ESPN competitions. Open Game details from Sports Hub, or R3 / Game during a channel started there. |
| Offline video downloads | Implemented; verification pending | Opt-in, per-profile PS5 storage; source-size confirmation, quota, progress, cancel, offline playback/resume and confirmed deletion. Complete direct files and cached debrid links. |
| Menu languages | Implemented | 48 feature controls and core messages in all eight menu languages; advanced help/diagnostics may fall back to English. |
| Updater identity | Fixed; regression added | The updater had still used 1.0.1.3. Runtime, build revision and package now agree on 1.0.1.6; a build check rejects mismatches. |

The reference is [NuvioPlusIPTV 1.2.0-beta.4.3](https://github.com/homelessbrian/NuvioPlusIPTV/releases/tag/1.2.0-beta.4.3),
pinned to commit `1335624c611f61bcb67cf7ca9b2152db7f96dd50`.
These flows are implemented in native PS5 code. Coverage varies by competition;
o new channel subscription or source of playable sports streams is bundled.

USB download storage, live recording/HLS/DASH offline export, projected live
tables and goal pop-ups are separate work. Finished downloads survive restart;
unfinished downloads require selecting a source again. Existing videos are
never automatically deleted when reaching the storage limit.

| Work | Status | Detail |
| --- | --- | --- |
| FFmpeg 9.1 | Retained verified 1.0.1.5 baseline | One shared version for Native, EVO and VLC. Sources are pinned to the upstream tag commit and archive hash. |
| EVO AVI timing | Implemented | Forward packet DTS as well as PTS. Preserve the existing fallback for a delayed frame without a timestamp. The 0.13.7 source baseline and HEVC patch remain recorded. |
| Isolated VLC build paths | Implemented | Normalize dependency metadata from a relocated SDK into the private VLC view, with a production-path regression test. |
| Movie/series identity | Implemented | Keep content type in library progress, sync snapshots and resume overlays when two titles share an ID. The server's progress-key format is retained. |
| Pending library edits | Existing safeguard; regression extended | Keep unsent additions and removals when a cloud pull succeeds, including after restart. |
| Malformed/unavailable addons | Existing safeguard; regression extended | A failed source retains its placeholder while healthy sources stay available. |
| Account handoff | Existing safeguard | Serialized account operations, cancelled-pairing checks and profile/auth generations already guard this path. |
| Catalogue freshness | Existing native behavior | Home reload and Discover fetch fresh pages; there is no persistent catalogue-page response cache to expire. |

## Deferred work

| Component or feature | Kept | Available/reference | Why it is deferred |
| --- | --- | --- | --- |
| PS5 SDK | 0.45 | 0.50 | Separate SDK compatibility build and console checks. |
| Mesa | Custom 26.2.0 | 26.3.1; 26.2.8 maintenance | Reapply and test Max'd's HDR/scanout changes. |
| utf8cpp | 4.2.1 | 5.0.0 | Major-version compatibility review with VLC's Matroska modules. |
| ReSeq feature adaptations | Current native features | rc.5.1 | Stage-specific source ordering and autoplay require a separate native feature port. |
| Launcher feature adaptations | Current native TV controls | 1.2.4 | HTTPS entry and lighter artwork handling need comparison with the existing UI and cache. Profile isolation stays intact. |
| NuvioTV adaptations | Current native behavior | 1.1.1 | Review source-switch/resume behavior separately from Android lifecycle code. |
| Stremio Plus TrueHD/Atmos | Existing PCM and compressed-audio modes | 0.6.00 reference | Separate HDMI framing, receiver compatibility and hardware tests. |
| EVO AI upscaling | Current OpenGL renderer | Upstream FSRCNNX work | Requires an OpenGL port and performance/quality testing. |
| Shared catalogue requests | Bounded per-view workers | Smart 1.5.2 request coalescing | Shared cancellation, profile ownership and benefit need a dedicated native design and measurement. |
| Smart changes after 1.5.2 | This pinned release review | Later development commits | Recheck release status and applicability in the next component review. |
| Issue #25 | Open | Reporter thread | Subtitles still fail on Native/EVO according to the latest tester. This feature batch is not a confirmed fix. |
| Issue #29 | Closed by reporter | 2026-12-01 | Changing to the provider maintainer's new repository URL resolved the report. No Max'd regression was established. |

The remaining networking, text, image, compression, provider and build-tool pins
are retained from the verified 1.0.1.4 baseline. Free-TV catalogue data continues
to refresh at the selected interval while Max'd is open, deferring during playback.

The [machine-readable status](source/native-app/UPDATE_STATUS.json) records all
47 reviewed components, source links and the disposition of each Smart reliability
item. Recheck upstream versions when taking an item off this list.
