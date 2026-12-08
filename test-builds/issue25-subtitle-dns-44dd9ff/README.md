# Issue #25 — 1.0.1.10 subtitle download test

Download `PPSA99288.zip` for the app folder, or `PPSA99288.ffpfsc` for the native image.
Close Max’d before installing and keep saved data and your previous installer.

This adds a possible OpenSubtitles download-timeout fix to the caption fix from
1.0.1.9. Subtitle downloads use console DNS on the existing background worker,
including new redirect hosts. URLs keep their original hostname for HTTPS checks.
The 60-second request deadline, eight redirects per attempt, one fresh retry and
8 MiB decoded-file limit remain. No dependency versions change.

Please retest OpenSubtitles while the same Torbox source plays in Native and EVO.
Also check dialogue around signs and seek back through that scene. Report your
engine, firmware and results. See `TESTING.txt`; keep private URLs and credentials
out of the issue. This is an unconfirmed, unsigned test. The expected dismissible
**Unverified build** notice remains. Keep #25 open pending console results.

Source: `44dd9ff29de10a452ff7fc33e8823554a6effaa9`.
The complete native app, host suite, exact-source CI (386 UI scenes),
ZIP, native image and matching source archive passed verification. New coverage
includes 17 real pinned-curl/TLS cases with resolver threads unavailable and six
parallel playback transfers, plus host and PS5-compiled DNS bridge tests. The
reporter's exact console/network conditions have not been reproduced locally.
