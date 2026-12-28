# Nuvio Max'd 1.0.1.15 — unconfirmed download-library test

Possible fix for issue #37. Private download metadata uses opened descriptors through imported libkernel functions. Existing saved videos, queues, recovery and subtitles are retained. Dependencies are unchanged.

Close Max'd and install PPSA99288.zip, or use the matching FFPFSC. Keep saved data. Try a direct-file download, restart and play the saved file. If it still fails, send the app version, firmware, install method and the [downloads] library_read log line with private details removed.

This unsigned test has no physical PS5 confirmation. SHA256SUMS, verification.json and CI_VERIFICATION.json record package and host checks. Matching source commit: 1856863430917f096bc36448aca99c2effd5b3a8.
