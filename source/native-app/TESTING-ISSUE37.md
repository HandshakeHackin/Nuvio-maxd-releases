# Download library test — 1.0.1.15

Issue #37 reports “The download library could not be read. Keep your saved files.”
before a movie or episode can download. Reinstalling and changing permissions
did not help. The thread has no console log yet, so this is a possible fix.

Private download storage now obtains metadata from opened descriptors. On PS5
it explicitly imports libkernel's `_fstat`, rather than relying on pathname
metadata through the compatibility runtime. This follows the existing imported
free-space adapter. No raw SDK filesystem syscalls were added.

Missing folders/indexes are accepted on first use. Symlinks, nonregular indexes,
oversized data and corrupt metadata still stop the operation without resetting
the library or deleting saved videos. Atomic 0600 copies, 0700 directories,
profile separation, quotas, bounded transfers, queues, recovery and subtitle
validation are retained. Diagnostics contain fixed stage codes and errno only;
they exclude filenames, playlist/media contents, profile IDs, credentials and URLs.

## Test on PS5

1. Close Max'd and install the test ZIP or matching FFPFSC, retaining saved data.
2. Enable video downloads and download a supported direct movie/episode source.
3. Check Downloads, restart, then play the saved video and any saved subtitles.
4. If an interrupted file exists, choose its source again and try Resume.
5. If the error remains, send the app version, firmware, installation method,
   whether any older downloads appear, and the `[downloads] library_read` log line.
   Remove private account/source details from any shared log.

Do not delete the library or saved videos, and do not broaden folder permissions.
This build remains unconfirmed until the reporter tests it. Host regression,
native compilation and package verification are recorded separately with delivery.

## Regression evidence

The focused CI suite first runs the previous 1.0.1.14 store against an unavailable
`lstat` and asserts the exact reported error. It then runs the patched store's
real HTTP/disk/codec suite under the same fault, including fresh and existing
libraries, profile separation, interruption recovery and offline subtitles.
Additional tests retain corrupt/oversized indexes, saved video bytes, symlink
targets and files across descriptor access failures. Native ABI tests cover
the imported layout, invalid/unpopulated metadata and error handling.
Dependencies and pinned toolchains are unchanged.
