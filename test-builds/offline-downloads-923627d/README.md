# Offline movie and episode downloads — 1.0.1.12 test build

[Download the installable PS5 ZIP](PPSA99288.zip) · [Native image](PPSA99288.ffpfsc) · [Matching source](NuvioMaxd-1.0.1.12-source.tar.gz) · [SHA-256 checksums](SHA256SUMS.txt)

This candidate adds offline restart access to the existing movie and individual episode downloader. Completed files can be opened through **Play saved downloads** when the account profile service is unavailable. Access is limited to the last selected profile whose cached PIN setting explicitly says it is disabled. A newer local resume point for a saved download is kept when reconnecting; newer server progress still wins. This opens local files and saves local resume positions without granting an online account session or sending cloud history changes.

## Try it

1. Install the ZIP or native image using your normal PS5 homebrew installation method.
2. While online, select a profile without PIN protection. Open **Settings → Downloads** and enable **Video downloads**.
3. Open a movie or individual episode, highlight a supported video source and choose **Options → Download video**. Confirm the size. Keep Max'd open until it finishes.
4. Open **Downloads → Play offline**. Test pause, seek, stop and resume.
5. Close Max'd, disconnect the network and reopen it. Choose **Play saved downloads** when offered. Play the saved movie/episode and check its resume position after another restart.
6. Reconnect and open **Settings → Account & Services → Profiles** for normal online use. Check that the saved download keeps its newer resume position and another profile cannot see the saved files.
7. Optionally test cancellation, deletion and the configured storage limit. Existing completed downloads should remain intact.

Downloads support complete direct video files and cached debrid files. Live channels, HLS/DASH streams and whole-season queues are not supported. Embedded audio/subtitles stay in the file; separate subtitle files are not downloaded. Profiles with a PIN still require online PIN verification. Storage limits are 5/10/20/50/100 GB (20 GB default), with no automatic deletion.

The complete native PS5 app compiled. Both exact-source GitHub Actions jobs passed, targeted account/download tests passed, 35 targeted previews rendered across eight languages and all 398 hosted UI scenes reported zero GL errors, and every ZIP/native-image/source file was verified. Physical PS5 behavior still needs confirmation. This test package is unsigned by the project's release-manifest key. All dependency versions are unchanged and their pinned hashes were checked before and after the build.

Source: `923627d4b002ab312afd31df4bdf73549cd1dfe7`. The complete app was compiled from this exact clean source revision. Metadata, manifest, packages and source archive identify the same tested source commit. See the included provenance and verification reports.

This is a branch test build, not an official release or Homebrew Store update. Existing releases, catalog entries and assets are preserved.
