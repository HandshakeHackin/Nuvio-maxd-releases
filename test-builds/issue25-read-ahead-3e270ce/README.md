# Issue #25 — 1.0.1.9 subtitle test

Download `PPSA99288.zip` for the app folder, or `PPSA99288.ffpfsc` for the native image.
Close Max’d before installing and keep your saved data and previous installer.

This is a new possible fix for captions disappearing after dense signs or on-screen
text. The renderer keeps upcoming dialogue while older events expire, within the
existing queue and memory limits. Please retest the same scene in Native and EVO,
then seek back through it and try another subtitle language and Off.

OpenSubtitles download timeouts are unchanged and remain unresolved. The reporter’s
exact media has not been reproduced locally; keep #25 open pending console results.
See `TESTING.txt` for the checklist. This unsigned experimental test retains the
expected dismissible **Unverified build** notice.

Source: `3e270ce6b9a45884799d3979cffe53e13744855e`.
The complete native app, host suite, three new renderer regressions, exact-source CI
(386 UI scenes), ZIP, native image and matching source archive passed verification.
No dependencies changed; pinned sources and native outputs passed checks before and
after building. Previous workspaces, builds, downloads and release assets remain.
