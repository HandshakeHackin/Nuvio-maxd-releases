# 1.0.1.21 test: storage lookup and Usenet

This build is an unconfirmed PS5 fix. Keep saved data. No storage formatting or resizing is performed.

## #37

The tester’s 1.0.1.20 screenshots show `app-import/00000000/e78`: module loading succeeded but the eagerly bound API address stayed null. This test uses linker-managed PLT jump slots, checks their instruction layout and resolved address, and fails closed with `app-plt` if unresolved. It retains the read-only capacity query, exact ABI, optional-module readiness checks, bounded initialization retry, 256 MiB reserve, profile quotas and private atomic copies. No raw SDK filesystem wrappers or runtime module-symbol scans are introduced.

Install either ZIP or FFPFSC over the existing app. Try one small download (under 200 MiB). If it fails, send a screenshot of Settings > Diagnostic summary. Console behavior is not yet verified.

## #42

Settings > Account & Services > Usenet streaming. Accept the notice, add your own NNTP server/TLS port/username/password and a Newznab indexer URL/API path/key, test both connections, then enable streaming. Movie and episode pages include a Usenet source. Multiple providers/indexers are supported with priority and missing-article failover. Addon `nzbUrl` descriptors use these configured providers too.

Try movie and episode search, playback, seeking, stop, and profile switching. Accounts may require payment; Nuvio Max’d supplies no accounts or content. Only access material you are entitled to use. Plaintext NNTP/HTTP is optional and exposes credentials to the network; TLS verifies peer and hostname.

The first implementation supports direct yEnc video and stored/uncompressed RAR4/5 volumes. Compressed, password-protected, nested, 7z/disc archives and PAR2 repair are unsupported. Ambiguous episode packs fail rather than selecting the wrong episode. Playback uses a bounded 32 MiB decoded article RAM cache and a 127.0.0.1 capability URL, with no video disk reservation. Credentials are stored atomically with mode 0600 only in the selected profile; they are excluded from sync, exports, playback history and logs. Changing endpoints clears the old secret.

Host regressions exercise production import binding with a shared-library fixture, malformed/null/unresolved PLT guards, real NNTP authentication and provider failover, yEnc CRC/dot unstuffing, bounded/XXE-safe XML, RAR4/5 and split volumes, missing/encrypted/compressed archives, TLS trust rejection and acceptance, HTTP HEAD/ranges/seeking, and profile stop/private file modes. Full app compilation and package/source verification are required before delivery. `hardwareVerified` stays false.

Focused host checks also cover Guest restart and switching between independent profile directories: saved Usenet connections reload in their own profile and remain absent in another profile.

Private Usenet settings reuse the app’s verified descriptor metadata adapter. A regression blocks pathname `lstat` and SDK `fstat`, while exercising the actual PS5 adapter against a FreeBSD ABI fixture. It checks successful credential reload, symlink/directory rejection, oversized files and invalid JSON without unsupported metadata calls.

Compatibility checks include normal NZB public-DTD declarations without loading external resources, continued rejection of internal entities, and cancelled stale launches that must not replace current playback. The IPTV connection test evaluates the production expression over IPTV, Usenet, offline, trailer, torrent, media-server, HLS and ordinary movie/series cases.
