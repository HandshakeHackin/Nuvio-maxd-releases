# Nuvio Max'd 1.0.1.17 — unconfirmed download-storage test

Possible #37 fix: query the app's own download area through the read-only AppContent service. Unknown capacity stops safely; the 256 MiB reserve, profile quota and private atomic files remain. No automatic resizing or deletion of saved data.

Close Max'd, install this ZIP or matching FFPFSC, and keep saved data. Try a small direct-file download first, then restart/offline playback. If it fails, open Downloads > failed item > Diagnostic summary and send a screenshot with firmware/install format. No log.txt needed.

The manifest requests 16 GiB of private storage; console-wide free space and a 100 GB profile limit do not measure that area.

This unsigned test has no physical PS5 confirmation. SHA256SUMS, verification.json and CI_VERIFICATION.json record package and host checks. Matching source commit: 4617bf31b1b2b7bc5e132c59d9b0afb633d68bc0.
