# Nuvio Max'd 1.0.1.21 — unconfirmed PS5 test

Another possible fix for #37 storage API lookup: checked loader-managed PLT imports. Keep saved data and retry a small download under 200 MiB; send Settings > Diagnostic summary if it fails.

Adds #42 standalone Usenet: Settings > Account & Services > Usenet streaming. Add your own NNTP provider and Newznab indexer, test both, then enable streaming. Try movie/episode search, playback and seeking. Direct yEnc videos and stored RAR4/5 are supported; compressed, password-protected, nested and 7z/disc archives and PAR2 repair are unsupported in this initial test. Credentials stay private to the profile. No companion server or video disk reservation is needed.

Retains the smaller storage reservation confirmed in #38 and existing subtitle position controls. There is no automatic shrinking, formatting or expansion. A profile quota does not allocate disk space.

No physical PS5 confirmation. SHA256SUMS, verification.json and CI_VERIFICATION.json record exact-source host/native package checks. Source: ba5c006745c1dd8ffc8cad9fb7ae5a2ce5e9ded9.
