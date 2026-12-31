# 1.0.1.19 — unconfirmed native storage-import test

The reporter's 1.0.1.18 screenshots (PS5 12.70 / Y2JB, ZIP) show:
```
DLS1/app-symbol/00000000/e78
method=app-content
available_bytes=unknown
required_bytes=895163185
policy_limit_bytes=107374182400
reserve_bytes=268435456
```
This is a failed API lookup, not a measured full volume. ENOSYS is 78 on
the target. The generic final diagnostic can also hide individual lookup errors;
it does not prove every module operation succeeded.

The native app already uses normal imports plus Sysmodule loading for the
keyboard and hardware decoder. This candidate applies that pattern to AppContent:
exactly two link declarations, initialization and the read-only download-space
query. The declaration stub is used only by the native import converter; it is
not shipped or executed. No new SDK/library version or pin is substituted.

On the first storage query, load public AppContent ID 0x00B4 once. If loading
reports an error, proceed only if sceSysmoduleIsLoaded confirms it is ready.
Only then read and check the imported function addresses. A missing address
stops with app-import; an unavailable module stops with app-sysmodule. The native
path never scans module lists, loads a guessed filesystem path or calls dlsym.
Legacy resolver fixtures remain solely to reproduce older failures.

The build verifies that the AppContent stub exports only the two allowed names,
that the linked app imports those names and the checked Sysmodule APIs, and
that both AppContent addresses have real GOT relocation slots. The import receipt
is tied to the linked app and stub hashes and checked during package verification.
Do not declare console success from these host/build checks.

Capacity behavior is unchanged: one lazy initialization only on NOT_INITIALIZED,
one retry, checked KiB-to-byte conversion, genuine zero preserved, unknown space
stops safely. Keep the 256 MiB reserve, profile quota/isolation, private files,
validated direct videos, bounded queue/retries, atomic completion and saved
subtitles. No resizing, formatting, deletion or guessed capacity. The existing
16 GiB package declaration is not a free-space measurement.

Public ABI references: SvenGDK/SharpProspero commit
5dfdb4b0b166e83dc9ae275001afb695f12c7174,
src/SharpProspero/Interop/AppContent/AppContent.cs and
src/SharpProspero/Interop/Sysmodule/Sysmodule.cs. Native loading pattern:
native/ps5_modules.c and src/hwdec_ps5.cpp in this app.

Required checks:
- Compile unchanged 1.0.1.18 and reproduce app-symbol/result zero/ENOSYS.
- With runtime lookup unavailable, verify normal imports recover; test null
  imports, failed/duplicate loading, initialization, invalid output, true zero
  and cached attempt limits.
- Repeat the actual HTTP/file/restart/codec/profile/subtitle integration with
  module enumeration, fixed-path loading and dlsym forbidden at the boundary.
- Verify strict dependency pins, full host/VLC/UI checks, complete native app,
  native import slots, ZIP/deep image equivalence and exact source archive.

Tester: close Max'd, install one matching 1.0.1.19 format, keep saved data, and
retry a small direct-file download. If it fails, send the updated Diagnostic
summary screenshot. Check restart/offline playback after a successful download.
This remains an unconfirmed fix until the affected console passes.

Focused preflight passed on free Ubuntu 24.04 runner run 52957515041,
preflight commit 8bcb5a26c9ecec7b77e8f831afa82874116b6764. The previous
lookup failure, checked import behavior and actual host-linked GOT slots passed.
Full native/pinned-dependency/package and complete host gates are still required.
