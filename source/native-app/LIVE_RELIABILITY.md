# Connection health, channel recovery and live rewind

Open **Settings → Live TV**. These additions are included in the **1.0.1.11 test
build** and still need PS5 confirmation. Existing accounts and channel lists are
kept. Recovery and rewind both start **Off** and are saved per profile.

## Connection health

Open **Connection health** to view loaded channel/guide state and check saved TV
and addon metadata endpoints. Results use saved-source numbers rather than private
names. **Save connection health report** writes `connection-health.txt` in the
current profile's app storage. It includes counts, playback error categories,
subtitle download/failure counts and the rewind budget, without filenames,
titles, playlist contents, credentials, headers or URLs.

Checks are explicit, cancellable HEAD requests: at most 24 endpoints, five seconds
per endpoint, thirty seconds total, no response-body download and no redirects.
DNS, TLS, timeouts, HTTP access errors, missing endpoints and server errors have
separate statuses. A redirect or an unsupported HEAD request is inconclusive.
A successful check only establishes metadata reachability; it does not prove
playlist validity, account access or playable video. Portal handshakes, USB
reads, individual streams and subtitle downloads are not requested. Media-server
counts and current subtitle/player information are passive observations.

Checks wait for playback and source loading to stop. Starting playback cancels
them. A profile change cancels and discards pending results. Saved-source changes
invalidate earlier checks. Existing detailed diagnostics remain available.

## Smart channel recovery

Enable **Smart channel recovery** to try up to three matching backups from the
currently loaded list. Open the unified guide first to include loaded sources
together. Hidden channels, duplicate URLs/headers, differing country tags,
conflicting guide IDs and differently named variants such as `+1` are excluded.
Quality labels such as HD/SD may differ. Matching is conservative but imperfect;
the manual Backup channels picker remains available.

Recovery handles playback/open failures and buffering with no progress for thirty
seconds. Pausing, seeking back and using playback menus do not count as a stalled
stream. Decoder, output and seek failures keep the existing recovery dialog.
The old player is closed and joined before the next channel starts. Requests are
sequential and never run background stream probes. The attempt budget does not
reset after an automatic switch. A manual tune begins a new budget. Leaving the
profile clears it. Multiview is excluded. Switching resets rewind history.

## Pause and rewind live TV

Choose **128 MiB** or **256 MiB**, then open a channel with **Native** or **EVO**.
Press Cross to pause/resume, Left/Right for normal seeks, L1/R1 for longer seeks,
and L3 for **Go live**. Controller mappings apply to these logical actions.
The transport bar shows the retained interval and distance behind the live edge.

A separate capture worker keeps receiving from the same live demuxer while
playback is paused. Packets, timestamps, keyframe flags and codec side data are
retained in RAM. There are no saved recordings and no additional upstream
playback connection. HLS keeps its ordinary playlist/segment requests.

History is bounded by the selected byte budget, 65,536 packet entries and ten
minutes, whichever limit is reached first. Bitrate and codec keyframe spacing
determine the usable interval. Rewind starts at a retained keyframe and decodes
to the requested time. An expired position moves to the oldest decodable point
when playback resumes. Timestamp discontinuities invalidate the old history and
reset the decoders. Stop, channel change, profile change and app exit erase it.

VLC and multiview retain normal live playback. Finite files do not become live
recordings. Audio-track changes require rewind to be disabled before opening the
channel; HLS alternate audio playlists are not fetched in the background. Existing
subtitle controls remain available. Provider catch-up, permanent recordings and
USB/disk rewind storage are outside this addition.

## Verification

Host regression tests exercise byte/time/entry limits, codec side data, keyframe
seek, expired positions, timestamp resets, cancellation, conservative matching,
metadata-only HTTP status handling and sanitized reports. The production player
fixture uses a paced, unseekable HTTP MPEG-TS feed and verifies that pause capture,
paused rewind, resume and go-live use one upstream connection.

On PS5, test both a personal and a free channel in Native and EVO: pause for a
minute, rewind, resume, go live, then change channel/profile and verify the old
buffer disappears. Leave a high-bitrate channel paused until its buffer expires.
Test a live HLS feed as well as MPEG-TS, audio/subtitle controls, and prompt Stop
while receiving. Confirm VLC/multiview behavior. With recovery enabled, test a
dead primary, good backup, three dead backups and a paused healthy channel.
Run connection checks against working, offline, redirected and expired sources;
cancel a run and switch profiles before it completes. Review the saved report
for private data before sharing it. Physical firmware/player acceptance remains
required before claiming console compatibility.
