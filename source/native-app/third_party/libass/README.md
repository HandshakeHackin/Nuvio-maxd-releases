# libass 0.17.5 input hardening

The maintenance overlay retains libass 0.17.5 and applies seven upstream ISC-licensed commits, in order:

- [d4fa71042524](https://github.com/libass/libass/commit/d4fa710425240cc1c1fcee1815041263bf83c745): reserve the terminator on empty codepage-converted input.
- [1f0f8e344b30](https://github.com/libass/libass/commit/1f0f8e344b30b27123bf9801d337448f68e18449): reject size overflow when growing the conversion buffer.
- [fe25f50686b1](https://github.com/libass/libass/commit/fe25f50686b1a6babef2f9b703abead0e97e0fec): reject overflowing ass_read_memory input sizes.

- [4af3320969f1](https://github.com/libass/libass/commit/4af3320969f1a4a63ee37b72002f39278151f8fa): clamp non-positive vector-clip scales to one.
- [89cc0f4e450d](https://github.com/libass/libass/commit/89cc0f4e450d64f74281a17d7f11ed05229665e8): use signed range comparisons instead of overflowing absolute-value checks.

- [be773a5a24dc](https://github.com/libass/libass/commit/be773a5a24dcc678fe6c5c89abb8f0468da5cf22): leave font-table buffer ownership with HarfBuzz when blob creation fails.
- [587bec52029c](https://github.com/libass/libass/commit/587bec52029c73d8f9a5fd8ce1663939d7991639): avoid freeing embedded font data twice when adding the font fails.

Source and patch checksums, provenance and target library hashes are recorded in dependencies.json. The source archive checksum is unchanged. The recipe rebuilds libass when this patch set changes, and the library validator checks the patch and binary hashes. Other maintenance-library versions and their licenses are recorded independently in dependencies.json.

Run `tests/libass_hardening.sh /path/to/libass-0.17.5.tar.xz` for the real-library regressions. They cover empty/codepage input, oversized lengths, vector clips and both ownership failures. Each new ownership fixture must reproduce the original double free and pass with the patches. The tests explicitly load the instrumented library ahead of restored host libraries. Leak checking is disabled by default for restricted hosts; address checking remains enabled.

Original copyright and ISC terms are retained in LICENSE and in the upstream sources.
