# Nuvio Max'd 1.0.1.5 development candidate

- Updated the shared playback libraries to FFmpeg 9.1 for Native, EVO and VLC.
- Added EVO's AVI decode-timestamp fix, including replay after seeking.
- Keep movies and series with the same ID separate in library progress and resume sync.
- Added regression coverage for pending library changes, malformed addons and content-type isolation.

The update tracker lists all reviewed components, existing safeguards and deferred upgrades. SDK, graphics runtime and other app feature ports retain their verified versions.

This is an unsigned development build. Physical PS5 testing is still needed. Issues #25 and #29 remain open; this is not a confirmed fix for either.
