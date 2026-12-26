# Download queue, recovery and offline subtitles — 1.0.1.13 test build

[Installable PS5 ZIP](PPSA99288.zip) · [Native image](PPSA99288.ffpfsc) · [Matching source](NuvioMaxd-1.0.1.13-source.tar.gz) · [SHA-256 checksums](SHA256SUMS.txt)

## What changed

- Queue up to 20 selected movie/episode sources, with one active download.
- Pause/resume the queue, retain private partial files and retry recoverable connection drops up to three times.
- Resume with compatible HTTP byte ranges, an unchanged strong file validator and the same final source URL. Changed or unsupported sources restart or stop without publishing a partial file.
- Save up to four external subtitle files per completed video (8 MB each), then select them through the normal subtitle picker while offline.
- Keep per-profile storage, quotas, private atomic copies, cancellation and offline startup/PIN rules. Source URLs and request headers are not saved.

## Try it on PS5

1. Install the ZIP or native image using your normal homebrew installation method.
2. Enable **Settings → Downloads → Video downloads**. Open a movie or individual episode's sources, highlight a supported source and choose **Options → Download video**. Confirm the size.
3. Add a second movie/episode source while the first downloads. Verify it waits in Downloads and starts after the first finishes. Keep Max'd open. The next file waits during video playback.
4. Select the Downloads header to pause/resume the queue. Select the active file to pause it or cancel and remove its partial copy. Delete another queued file and confirm completed files remain intact.
5. Test a brief network interruption with a source that supports resuming. Check whether progress continues from the saved bytes. Sources without compatible validation/ranges restart instead.
6. Close/reopen Max'd with an interrupted file. Select **Choose source** and confirm a fresh source. Compatible partial data is reused. Expired or changed links can require a new download.
7. Select a completed video → **Save subtitles**, choose an available file and wait for the saved message. Repeat for another language if wanted.
8. Disconnect the network, choose **Play offline**, open the subtitle picker and check the saved track. Check pause, seek and resume too.
9. Restart offline and use **Play saved downloads** for the last selected profile with PIN protection disabled. PIN-protected profiles need online verification. Guest files use the normal Guest profile. Verify another profile cannot see these files.

Complete direct video files and cached debrid files are supported. HLS/DASH/live downloads, USB storage and automatic whole-season source selection are not included. Episodes can be queued individually. Queue metadata and partials survive restart; fresh source selection is required because private URLs/headers stay in memory only.

Subtitle availability depends on enabled addons. Supported text includes SRT, WebVTT, ASS/SSA and MicroDVD. Embedded tracks remain available as before. Caption saving is manual; deleting the video removes its saved caption files. Queued files reserve their full size and captions count toward the profile's storage limit (20 GB default, 5/10/20/50/100 GB choices).

## Verification

The complete native PS5 app compiled from the exact clean source below. Both hosted CI jobs passed, including 101 account tests, 33 download tests and 414 UI scenes with zero GL errors. Local checks also covered 414 scenes across eight languages, shutdown, catalog coverage and 4,902 glyph rasters. ZIP files, deep native-image extraction, matching source/vendor archives and pinned libraries were verified. Dependencies are unchanged.

Physical PS5 behavior still needs confirmation. This branch test package is unsigned by the project's release-manifest key. It does not create an official app Release or Homebrew Store update. Existing releases, branches, tags and assets are retained.

Source: `b9875eff7784e2ded32155b3f38e6a17742a0686`. See the included build, CI, targeted and compilation reports.
