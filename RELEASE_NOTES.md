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

This experimental build passed native compilation, host/CI regressions and
ZIP/native-image/source verification. The new live TV features still need PS5
testing. The issue #25 tester confirmed the caption fix; the OpenSubtitles
timeout change has host regression coverage but no separate tester confirmation.
The expected dismissible Unverified build notice remains.

Install PPSA99288.zip as an app folder, or use NuvioMaxd-1.0.1.11-native.ffpfsc.
Close the app first and retain saved data. Matching source, SHA-256 checksums
and verification details are attached. Source commit:
d5cc7f0ade4c720fc650b7d180561643c31004b8. Content version: 07.001.011.
