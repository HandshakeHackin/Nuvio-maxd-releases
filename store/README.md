# Nuvio Max'd 1.0.1.11 delivery

[GitHub release](https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/latest) · [Homebrew Store](https://prosperostore.net/app/PPSA99288/) · [Current features](../README.md)

**1.0.1.11 is available on GitHub and Homebrew Store as the official release.**
GitHub prerelease is disabled. The store's live API and website both list this
version, with contentVersion **07.001.011**, and serve the verified ZIP:

`9c1e7e5e6311da8ac4af6631b1499e64174e40bc807a8f39d99b133d09387b8c`

## Catalog submission

[PR #1991](https://github.com/darkxex/ps5-homebrew-catalog/pull/1991) was approved
and merged as `40607555d3ccac84011e226dca5ce6999257ebfd`. Its submission check
and release scan passed. The [publication workflow](https://github.com/darkxex/ps5-homebrew-catalog/actions/runs/51089874660)
deployed the catalog update, and the [live API](https://prosperostore.net/api/v1/apps/PPSA99288.json)
confirms the same version, content version, official release status and ZIP digest.
The PR changed only `apps/PPSA99288.json`; no further submission is needed.

The owner submitted the PR through GitHub after the integration's HTTP 403
prevented automatic creation. That earlier submission block is resolved for
this update; the integration's permissions have not been changed.

## Verified downloads

The nine GitHub assets include the installable ZIP, native image, matching source,
checksums and verification notes. Public downloads match their GitHub digests
and verified local files. Earlier releases and assets are preserved. The existing
`v1.0.1.11-native-experimental` tag remains immutable; the release is official,
not a GitHub prerelease.

See [verification results](../TEST_RESULTS.txt) and [release notes](../RELEASE_NOTES.md)
for feature limits and console test status.
