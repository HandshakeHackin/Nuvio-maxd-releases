# Subtitle test — 1.0.1.9 (#25)

This is another unconfirmed attempt to fix subtitles disappearing around signs,
billboards and other on-screen text in Native and EVO. These engines share the
subtitle renderer. The tester's exact media file has not been reproduced locally.

A host test reproduced a specific loss: once dense ASS sign events fill the
10,000-event track limit, the previous implementation drops later dialogue read
ahead from the stream. Expiring the sign cannot restore that discarded dialogue.
The new renderer defers whole packets until expired events free space. This also
avoids displaying only part of a multi-rectangle text packet near the event cap.
When the pending queue is full it preserves earlier queued cues. Other tracks
continue processing. Seeking clears deferred work as well as rendered events.

Limits remain 10,000 ASS events per embedded track and 4,096 pending packets /
32 MiB. External subtitle files keep their timeline for backward seeks. No raw
filesystem syscalls or network services are added. The one-time capacity message
logs counts only; it includes no subtitle text, filenames or private URLs.

## Please test

1. In Native, open the same affected source and select the same in-file subtitle.
2. Watch dialogue before, during and after the troublesome sign or on-screen text.
   Check that captions still end at the correct time and remain synchronized.
3. Seek back through that scene, then try another subtitle language and Off.
4. Repeat in EVO. Report the build version, engine, firmware and whether dialogue
   still disappears. Do not post private stream URLs, tokens or credentials.
5. Retest an OpenSubtitles download separately. The download transport is unchanged
   in this build; that timeout has no confirmed fix here.

This unsigned test retains the dismissible Unverified build notice. Host tests
cover the reproduced event-cap loss, intact multi-rectangle deferral, independent
tracks, overflow, seek reset, authored timing and external backward seeks. These
checks do not replace physical console confirmation. Keep #25 open pending results.
