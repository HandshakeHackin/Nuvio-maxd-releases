# Issue #37: private app-storage investigation

Date: 2026-12-29. Baseline: 1.0.1.16, source
`c84402b230e1ad8b009dd986d4e584e99b9e5a1d`.
Status: investigation and proposed next candidate; no new app binary or on-console
result is claimed here. Preserve all saved data and previous installers.

## What is established

- The reporter confirmed that 1.0.1.15 fixed the library-read error.
  On 1.0.1.16 the message is now “Could not finish the download. Check storage
  and choose the source again.” They cannot retrieve log.txt with PS5Upload.
- The app puts settings, logs, caches and profile downloads under
  `/download0/nuvio`; this is title-owned storage, rather than a direct view of
  all free space shown by the console.
- Both package parameter files declare `downloadDataSize: 16384`.
  Public native-app references identify that field's unit as MiB: a requested
  16 GiB app area. This is a declaration, not a measurement of an existing mount.
- Per-profile download policy defaults to 20 GiB and permits 100 GiB.
  Changing that policy does not call a platform storage-expansion service.
  A policy limit and an allocated app volume are therefore being treated as
  interchangeable even though other profiles and caches also use that volume.
- 1.0.1.16 still obtains available bytes through imported libkernel
  `_fstatfs` and a FreeBSD-layout prefix. Missing/invalid readings stop the
  operation. Other native PS5 projects document unavailable/stub filesystem
  capacity readings inside titles.
- The new generic message is emitted both for an unavailable capacity query
  and for some completion failures. Its wording alone does not prove which
  stage failed. The reporter's actual capacity/return code is still unknown.

## Most promising next candidate

1. Add a scoped, read-only app-storage capacity adapter using
   `sceAppContentDownloadDataGetAvailableSpaceKb` for the existing
   `/download0` mount. This service describes the title's mounted area and
   avoids interpreting a generic filesystem-statistics structure.
   Public bindings use a 16-byte mount-point record and a 64-bit KiB output.
   Check the return code, an untouched-output sentinel and KiB-to-byte overflow;
   zero available space must remain a real zero.
2. Initialize the app-content service only as required, using a verified ABI
   and bounded initialization/query attempts. Public bindings describe reserved
   32-byte initialization and 40-byte boot records. The pinned SDK has no
   AppContent stub library, and this app's __dlopen/__dlsym hooks intentionally
   return null. Plain dlopen is therefore not a working integration.
   Evaluate a narrowly scoped binding through existing libkernel module APIs;
   missing modules/exports must report an accessible error rather than prevent
   app startup or trigger a guessed function call.
3. Display a short numeric failure stage and capacity result in the app's
   download details/support dialog. The tester should be able to send a
   screenshot without retrieving log.txt. Include only fixed codes, version,
   allocated/available bytes when actually known, required bytes and the policy
   limit. Exclude filenames, titles, profile IDs, credentials and URLs.
4. Keep the 256 MiB reserve, per-profile policies, bounded queue/transfer
   behavior, validation and private atomic copies. Never substitute the
   console's global free space or the declared package size for measured
   writable app capacity. Any fallback must describe the same actual area.
5. Treat app-volume growth as a separate, explicit user action. A manifest
   change alone may not resize an existing area. Validate the platform's
   Download0Expand contract and its units before using it, show the requested
   allocation, and re-query after success. Do not silently reserve 100 GiB for
   every user. Never format, shrink, unmount, delete or recreate saved app data
   to make this work.

This can address unavailable native capacity readings for files that fit the
existing app area. Files larger than that area's available capacity also need
validated, non-destructive growth or another explicitly supported destination.
Neither cause nor an expansion implementation is confirmed on the reporter's
console yet.

## Required validation before delivering another test

- Production adapter with successful, zero, unavailable, invalid and unchanged
  output cases; missing module/export and initialization failure; exact mount
  record, output width, units and multiplication overflow.
- Reproduce the current unavailable-query failure, then use the actual new
  adapter in the HTTP/disk/codec download suite. Reject genuine low space.
- Cover a 16 GiB app allocation beside a 100 GiB policy and a console reporting
  much more free space; policy changes must not fabricate capacity.
- Show the exact failure stage on screen without private data. Cover failed
  writes, flush/fsync/close, rename and metadata commit separately from query
  failures so a generic completion error is not misdiagnosed as capacity.
- Preserve completed videos, private partial files, subtitles, other profiles,
  queues and cancellation behavior on every failure.
- Compile the complete native app, verify ZIP/native-image/exact-source
  equivalence, then ask the reporter to try a small supported direct file first.
  Larger-than-app-area tests require confirmed growth behavior and saved-data
  preservation. Keep #37 open until the reporter confirms the result.

## Evidence

- [Reporter feedback after 1.0.1.16](https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/37#issuecomment-8152197470)
- [Package allocation](https://github.com/HandshakeHackin/Nuvio-maxd-releases/blob/c84402b230e1ad8b009dd986d4e584e99b9e5a1d/source/native-app/app/sce_sys/param.json)
- [App data root](https://github.com/HandshakeHackin/Nuvio-maxd-releases/blob/c84402b230e1ad8b009dd986d4e584e99b9e5a1d/source/native-app/gl/main.cpp)
- [Current capacity query](https://github.com/HandshakeHackin/Nuvio-maxd-releases/blob/c84402b230e1ad8b009dd986d4e584e99b9e5a1d/source/native-app/gl/download_storage.cpp)
- [Current error/transfer paths](https://github.com/HandshakeHackin/Nuvio-maxd-releases/blob/c84402b230e1ad8b009dd986d4e584e99b9e5a1d/source/native-app/gl/video_downloads.cpp)
- [Native app-storage bindings](https://github.com/SvenGDK/SharpProspero/blob/5dfdb4b0b166e83dc9ae275001afb695f12c7174/src/SharpProspero/Interop/AppContent/AppContent.cs)
- [Independent PS5 app-storage allocation and capacity findings](https://github.com/cobanov/PS5LM/blob/828786fc645cec64e3fdb2673b673b740384520a/CHANGELOG.md)
