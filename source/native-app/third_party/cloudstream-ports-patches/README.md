# Provider build dependency update

The twenty provider bundles and their modular JavaScript source remain identical
to dw98-git's version 1.0.16. Nuvio Max'd updates the preferred source's host
build lock from Undici 7.30.0 to 7.30.2 to include upstream maintenance fixes.
This Node dependency does not provide networking inside the PS5 runtime.

The original upstream hashes remain in `cloudstream-ports/UPSTREAM.json`.
Its `localChanges` records identify this patch and the updated file. The
verifier reverses the patch and checks the recovered upstream bytes, as well
as checking every unchanged provider script and preferred source file.

Original authorship and GPL terms are preserved. This patch and the modified
lockfile are included with the matching source archive.
