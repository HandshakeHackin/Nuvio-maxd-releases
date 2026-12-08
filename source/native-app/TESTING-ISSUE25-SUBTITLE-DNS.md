# OpenSubtitles download test — 1.0.1.10 (#25)

This adds a possible download-timeout fix to the caption changes from 1.0.1.9.
The issue remains open until it is tested on a PS5.

## What changed

The app's pinned curl 8.23.0 can remain blocked when it cannot create a DNS worker.
This class of failure was reproduced with the previous subtitle transport by
denying curl's real `pthread_create` calls. The request remained blocked beyond
the fixture's 10-second observation window, including after cancellation.

Native subtitle requests now use the console's configured IPv4 DNS on the
existing background worker. Each new redirect host is resolved there as well.
The URL retains its hostname for SNI, HTTP Host and certificate checks. Address
overrides and connections are private to each request; a fresh attempt gets new
DNS answers. Account and add-on transport is unchanged.

Limits remain one 60-second deadline across the entire request, at most eight
redirects and one fresh DNS/connect retry before a final response. Each console
lookup gets at most five seconds within the remaining request budget. A cancelled
lookup finishes within that bound and cannot start another transfer. The decoded
file limit remains 8 MiB; existing text conversion, playlist/source separation,
subtitle validation and profile-generation checks remain in place.

Resources are released on success and each failure. Numeric addresses need no
resolver pool; other requests use unique pool names. Diagnostics contain phases,
counts, error/status codes and elapsed time, without hostnames, URLs, credentials,
filenames or subtitle text. No new resolver service or dependency update is used.

## Please test

1. Check that the installed version is **1.0.1.10**. Open the same affected Torbox
   source in **Native**, then select an OpenSubtitles download while it is playing.
2. Try another subtitle, then Off. Stop playback or change the episode during a
   download and check that an old request does not change the new selection.
3. Repeat in **EVO**. Also recheck dialogue around the troublesome signs and seek
   back through that scene to test the retained caption fix.
4. Report the engine, firmware, result and any remaining error. If sharing logs,
   keep private source/subtitle URLs and credentials out of the issue.

This is an unconfirmed, unsigned test. The dismissible **Unverified build** notice
is expected. The reporter's exact console/network conditions are not reproduced
locally; the passing host fixture establishes the resolver-thread failure class.

Regression coverage uses real pinned curl/TLS with resolver threads unavailable:
17 cases cover a cold CDN redirect, six concurrent playback transfers, fresh DNS
and connection retries, credentials, relative/unsafe/looping redirects, wrong CA
and hostname, cancellation and decoded-size limits. Both host and PS5-compiled
bridge tests exercise caller-thread execution, resource failures/cleanup, budgets
and 16 concurrent unique pools. The existing generic transport and caption tests
remain part of the full suite.
