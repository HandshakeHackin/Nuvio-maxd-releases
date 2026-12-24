# Movies and episodes on this PS5

1. Open **Settings → Downloads** and turn on **Video downloads**.
2. Open a movie, or choose an individual episode, then open its video sources.
3. Highlight a supported source and choose **Options → Download video**.
   Confirm the file size and keep Max'd open until the download finishes.
4. Open **Downloads** in the menu and select **Play offline**.

The source must provide a complete direct video file or a cached debrid file.
Live channels and HLS/DASH playlists cannot be saved by this downloader. Audio
and subtitle tracks embedded in the file are retained; separate addon subtitle
files are not saved. There is no whole-season download queue or automatic retry
of interrupted files: select the source again if a transfer was interrupted.

Downloads use this PS5's private app storage, separately for each profile. Choose
a 5, 10, 20, 50 or 100 GB limit in Settings; the default is 20 GB. Completed files
survive an app restart and are never automatically deleted. The Downloads page
shows progress and provides cancellation and confirmed deletion.

## Restarting without a connection

Version 1.0.1.12 adds **Play saved downloads** when the account profile service
cannot be reached at startup. It opens completed videos from the last selected
unlocked profile on this PS5. You must have selected that profile successfully
online before, with Video downloads enabled and completed files saved there.

This mode opens local media and keeps local resume positions. A newer resume
position for a saved file survives reconnecting; newer server progress still
takes precedence. It does not sign
in, unlock an account profile, stream new videos or send cloud history changes.
Connect and open **Settings → Account & Services → Profiles** to resume online
use. Other profiles cannot be selected through offline download access.

**PIN-protected profiles require an internet connection for PIN verification.**
Unknown or missing cached lock state is also rejected. Guest downloads continue
to work through the normal Guest profile.

The offline entry point is a new candidate change and needs physical PS5 testing.
The existing profile PIN checks, private atomic files, storage quotas, validated
video downloads and per-profile ownership checks are retained.
