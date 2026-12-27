# Fresh PS5 build environment

The isolated GitHub Actions workflow rebuilds or restores the checksum-pinned SDK without accessing the failed Cloud workspace. Earlier branches, toolchains, tags and downloads remain preserved.

The recovered SDK matched all 765 pinned application libraries, headers and configuration files. The three standalone SDK utilities (`curl`, `iconv`, `psl`) initially failed their whole-file hashes. LLVM 23.1.6's PS5 driver adds `--build-id=uuid` by default. A comparison of independent curl builds differed only in `.note.gnu.build-id`.

Those three utilities now link with `-Wl,--build-id=sha1`, which supplies a deterministic symbol identifier. SHA-256 remains the artifact integrity check. Two clean builds produced identical complete utility files. This changes no dependency source version, application library or header. The utilities are not shipped in the app.

DEPENDENCY_SDK_RECOVERY_1.0.1.14.json records the old pins, new reproducible pins, recipe, sources and independent workflow evidence. The original 765 pins remain unchanged. The SDK core pin set now also includes the archive's 49 core libraries/startup objects. The recovery helper verifies SDK archive contents and restored compilation inputs before rebuilding, then the normal strict verifier checks every resulting dependency before app compilation.

Use the `Isolated PS5 build recovery` workflow on the versioned delivery branch. Only a fully validated SDK is promoted to the normal cache; failures are retained in a separate quarantine cache with diagnostics. The complete app is compiled from clean committed source. ZIP/image extraction, native SELF, app registrations and matching source archive are checked before uploading a test artifact.

The previous ZIP is used only to recover existing app registrations after checking its published digest. Its executable is not used in the new package. Test artifacts are unsigned and unconfirmed on physical hardware; this workflow does not publish a release, comment on issues or update a store.
