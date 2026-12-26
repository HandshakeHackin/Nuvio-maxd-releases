# Movies, episodes and subtitles on this PS5

1. Open **Settings → Downloads** and turn on **Video downloads**.
2. Open a movie or individual episode, highlight a supported video source and
   choose **Options → Download video**. Confirm the size.
3. Add more movie or episode sources the same way. Up to 20 selected files can
   wait in the queue; one downloads at a time. Keep Max'd open until finished.
4. Open **Downloads**. Select the top row to pause/resume the queue or change
   its storage limit. Select an active file to pause it or cancel and remove it.
5. Select a completed file and choose **Play offline**. To save captions, choose
   **Save subtitles**, select a subtitle file and wait for the saved message.
   Repeat for another language if wanted, before going offline.

## If a download stops

Connection failures get up to three attempts. Max'd keeps private partial files
and can continue from the saved position when the server provides compatible
byte ranges and the same strong file validator at the same final source URL.
A changed file, different URL or unsupported range response restarts safely or
asks you to select the source again. Partial files are never playable.

The queue pauses after a recoverable interruption. Use **Resume queue** or the
file's **Resume download** action after reconnecting. **Cancel download** discards
that file's partial copy; completed downloads are kept.

Queue entries and partial data survive restarting Max'd. Source URLs and request
headers are kept in memory only. After restarting, select **Choose source** on a
queued/interrupted file and confirm a fresh source. Compatible saved bytes are
reused; expired or changed links may require starting that file again.

## Saved subtitles

Up to four external subtitle files can be stored per completed video, with an
8 MB limit per file. SRT, WebVTT, ASS/SSA and supported MicroDVD text are parsed
before saving. Saved tracks appear in the normal subtitle picker during offline
playback. Files stay private to the profile and are checked before being loaded.
Deleting a downloaded video also deletes its saved subtitle files.

Subtitle availability depends on the profile's enabled addons. Embedded audio
and subtitles are retained in the video as before. Separate subtitle saving is
manual; it does not download every available subtitle automatically.

## Supported sources and storage

Downloads require complete direct video files or cached debrid files. Live TV,
HLS/DASH playlists, USB storage and whole-season automatic source selection are
not included. You can queue episodes individually after selecting their sources.

Files use this PS5's private app storage, separately for each profile. Limits are
5, 10, 20, 50 or 100 GB (20 GB default). Queued files reserve their full size;
saved subtitles count toward the limit. A 256 MB free-space reserve is kept.
Completed videos are never automatically deleted. The next queued file waits
while another video is playing.

## Restarting without a connection

**Play saved downloads** is offered when the account profile service cannot be
reached. It opens completed videos from the last selected profile whose cached
PIN protection is explicitly disabled. Select that profile online first, with
Video downloads enabled and completed files saved there.

Offline mode plays local media and saves local resume positions. Newer local
resume positions survive reconnecting; newer server progress still wins. It does
not grant an online account session, stream new videos or send cloud history.
Reconnect and open **Settings → Account & Services → Profiles** for online use.
Other account profiles cannot be selected through offline download access.

**PIN-protected profiles require online PIN verification.** Unknown cached lock
state is rejected. Guest downloads use the normal Guest profile.

Version 1.0.1.13 is a test candidate and still needs physical PS5 confirmation.
