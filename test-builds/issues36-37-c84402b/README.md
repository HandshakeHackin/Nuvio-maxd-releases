# Nuvio Max'd 1.0.1.16 — unconfirmed keyboard/storage test

Search adds a blinking typing caret, trailing-space visibility, long-query scrolling and RTL placement. Reduced motion keeps it steady. Possible #37 follow-up fix: correct privileged/non-privileged free-block accounting and distinguish unavailable capacity from full storage. Existing saved files, quotas and the 256 MiB reserve remain.

Close Max'd and install PPSA99288.zip, or use the matching FFPFSC. Keep saved data. Try Search with spaces, a long title and your normal language, then retry a direct-file download. If #37 still fails, send firmware, installation type and the [downloads] storage_query/storage_check line with private details removed.

This unsigned test has no physical PS5 confirmation. SHA256SUMS, verification.json and CI_VERIFICATION.json record package and host checks. Matching source commit: c84402b230e1ad8b009dd986d4e584e99b9e5a1d.
