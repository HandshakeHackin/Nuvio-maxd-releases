# 1.0.1.17 — unconfirmed issue #37 candidate

This test uses AppContent's read-only available-space query for the app's own
`/download0` area instead of relying on filesystem statistics there. It does not
resize, format, recreate or delete saved storage. The profile download quota
and 256 MiB reserve still apply. Keep existing saved data.

Close Max'd, install one matching test format, then:
1. Retry a small complete direct-file video first.
2. Check completion, restart and offline playback; verify old downloads remain.
3. If it fails, select the failed item in Downloads, then **Diagnostic summary**.
   Send a screenshot and your firmware/install format. No log.txt is needed.
4. Try pause/resume and saved subtitles after the small-file test succeeds.

DLS1 reports only fixed stage/method names, numeric return code/errno, available,
required, policy and reserve bytes, plus the app version. No filename, title,
profile identifier, source URL, headers or credentials are included. The optional
structured report is bounded and persisted per entry; malformed report fields
are ignored without destroying the existing library.

The manifest requests 16,384 MiB (16 GiB) of private app storage. This declaration
is not a measurement of an existing installation. Console-wide free space and
a 100 GB profile quota do not guarantee the app area has that much space.
No capacity is invented if the platform service is unavailable. That case stops
safely with an on-screen app-module/symbol/init/query/output code. The generic
error previously seen also covered writes and finalization, so this remains a
candidate until the reporter tests it.

Public ABI references (read-only integration, no entitlement changes):
- SharpProspero AppContent bindings, SvenGDK/SharpProspero commit
  5dfdb4b0b166e83dc9ae275001afb695f12c7174,
  src/SharpProspero/Interop/AppContent/AppContent.cs.
- shadPS4 public AppContent declarations/registration, commit
  c8cca1063f9f821761dde6dbda08a19781f121de,
  src/core/libraries/app_content/app_content.cpp.
- NOT_INITIALIZED is 0x80D90001; 0x80D90002 is a parameter error.

The scoped loader uses imported sceKernel module APIs, normal names with public
export-ID compatibility, and at most one module load. Initialization is attempted
only once after NOT_INITIALIZED, then one retry. Output must change its sentinel
and fit after KiB-to-byte conversion. A real zero remains zero. No global
dlopen shim changes or mandatory AppContent dependency are introduced.

Validation must include ABI edge cases, real HTTP/file/codec/profile/recovery
regressions with pathname metadata unavailable, the same tests through the
native AppContent backend with generic filesystem statistics denied, complete
host/UI checks, strict pinned-dependency checks, full native compilation, ZIP
and deep native-image equivalence, and exact matching source archive.
Physical console testing remains pending.

Focused preflight passed on a fresh hosted runner for candidate
1964f625a725436e1bde7b4909ca5a37c431682b, workflow run 52531269498.
Both historical errors were reproduced. Patched HTTP, private-file, metadata,
profile, offline decoding, finalization fault and native-AppContent boundary
regressions passed. Full host/render/native/package gates are still required.
