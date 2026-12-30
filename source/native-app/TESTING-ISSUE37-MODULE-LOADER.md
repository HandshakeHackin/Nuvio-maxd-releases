# 1.0.1.18 — issue #37 module-loader candidate

The tester's 1.0.1.17 screenshots (ZIP; PS5 12.70 / Y2JB) show:
```
DLS1/app-module/80020002/e0
method=app-content
available_bytes=unknown
required_bytes=559560458
policy_limit_bytes=107374182400
reserve_bytes=268435456
```
This identifies a module-load failure before the transfer, not a measured full
volume. 0x80020002 is the kernel ENOENT result. The earlier fixed-path load
cannot locate the capacity service in that installation.

The candidate first checks loaded modules, then asks the platform Sysmodule
loader for AppContent (public module ID 0x00B4). Its return is a status, never
a kernel handle. A second bounded scan resolves the real module handle and
exports, including when the service became loaded concurrently. The existing
single fixed-path attempt remains only as a compatibility fallback. Resolution
is cached; no modules are unloaded. No startup dependency or global dlopen
changes are introduced. If loading, enumeration or symbol resolution still
fails, the on-screen DLS1 report distinguishes app-sysmodule, app-modules and
app-symbol stages. Capacity remains unknown and the transfer stops safely.

All other limits remain: 256 MiB reserve, per-profile quota/private files,
validated direct videos, bounded queue/retries, atomic completion and saved
subtitles. No private storage resizing, formatting, content deletion or guessed
capacity. The manifest's 16 GiB request and console-wide free space do not
measure the current app volume.

ABI source: SvenGDK/SharpProspero commit
5dfdb4b0b166e83dc9ae275001afb695f12c7174,
src/SharpProspero/Interop/Sysmodule/Sysmodule.cs: AppContent=0x00B4 and
sceSysmoduleLoadModule(ushort). This uses the same imported Sysmodule API the
app already uses for its keyboard. AppContent query ABI remains as recorded in
TESTING-ISSUE37-APP-STORAGE.md. SDK/library dependency pins are unchanged.

Regression requirements:
- Compile unchanged 1.0.1.17 loader and reproduce the exact screenshot code.
- Check recovery when the fixed path is missing but the system loader succeeds.
- Check status-vs-handle, concurrent loading, missing exports, failed rescans,
  oversized module lists, bounded/cache behavior and compatibility fallback.
- Repeat real HTTP/private-file/restart/codec/profile/recovery/subtitle tests
  through the native adapter with the fixed-path loader denied.
- Run full host/VLC/render checks, strictly verify SDK inputs and outputs,
  compile the complete app, and verify ZIP/native image/exact source archive.

Tester: close Max'd, install one matching 1.0.1.18 test format, keep saved data,
and retry the small direct-file download. Check restart/offline playback after
success. If it fails, select the failed item > Diagnostic summary and send its
screenshot. This is unconfirmed until tested on the affected console.

Candidate source: 3f506cefaf8ceb31fac4c3757082004a0d3429d1. Focused hosted preflights
were queued without runner assignment when full verification was requested.
No test success is claimed here. The complete delivery gates include the exact
legacy-error reproduction and patched loader/HTTP regressions; all must pass
before publishing this candidate. The failed Cloud workspace remains untouched.
