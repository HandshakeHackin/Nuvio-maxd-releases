# Nuvio Max'd 1.0.1.20 — unconfirmed PS5 test

Retains the #37 native storage lookup fix, requests a 512 MiB default download reservation (#38), and adds per-profile live subtitle positioning (#40).

Keep saved data. Existing allocations may remain: there is no automatic shrinking, formatting or expansion. A profile quota does not allocate space. A fresh 512 MiB area retains the 256 MiB reserve: test a direct video under 200 MiB. Larger downloads require more actual app storage.

Settings > Subtitles > Subtitle position; player > Subtitle appearance > Position. Test live changes, restart and separate profiles.

No physical PS5 confirmation. SHA256SUMS, verification.json and CI_VERIFICATION.json record exact-source host/native package checks. Source: 657eccc7a421b5fe7ab8b38e3dd83429ae6de9f5.
