# 1.0.1.16 — keyboard caret and download capacity test

The #36 reporter confirmed the ABC layout and shortcuts in 1.0.1.14.
Their follow-up asks for a blinking text cursor. Search now draws one at the
logical typing position, including spaces and RTL text. Long queries show the
latest suffix. Typing/deleting resets the blink; Reduced motion keeps it steady.
No insertion/navigation shortcuts or secret-entry keyboards change.

The #37 reporter confirmed 1.0.1.15 fixed the library-read error, then reported a
free-storage error despite over 340 GB free and a higher app limit. The capacity
adapter now uses f_bfree for an actual privileged identity and f_bavail otherwise.
It validates the native layout/counters, preserves the 256 MiB reserve and app
quotas, and stops on genuinely low/read-only storage. Unavailable readings stop
with a generic check-storage error rather than falsely saying the disk is full.
The reporter has not supplied a capacity log, so this remains a possible fix.

Capacity diagnostics enter the app's existing private buffered log. They use fixed stages, numeric status and counters only:
[downloads] storage_query or [downloads] storage_check. No filenames, mount
names, profile IDs, URLs, credentials or media contents are logged. No raw SDK
filesystem syscalls or permission changes were added. A free reading from a
different filesystem is never substituted.

Try Search with an empty field, spaces, a long title and your normal language.
Try Reduced motion, Delete and the PS5 keyboard handoff. Keep saved data when
installing, then retry a direct video download. If #37 still fails, send the
firmware, installation type and the new [downloads] storage_query/storage_check
line with private details removed. Do not delete saved videos or broaden permissions.

Host regressions reproduce the previous privileged-space rejection and exercise
the patched download/codec path. Native ABI cases cover unavailable, invalid,
zero and large capacity, identity and overflow. UI tests check real font advances,
caret geometry, long suffixes, RTL, blink phases and Reduced motion.
Native packaging, exact source verification and physical-console confirmation
are recorded separately. Dependencies remain pinned; hardware confirmation is pending.
