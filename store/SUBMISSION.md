# Nuvio Max'd 1.0.1.11 delivery

[GitHub release](https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/tag/v1.0.1.11-native-experimental) · [Current features](../README.md) · [Verification](../TEST_RESULTS.txt)

The official 1.0.1.11 ZIP, native image, matching source and six supporting
files are published. All nine public downloads match their GitHub SHA-256 digests
and verified local files. The app and tagged metadata use contentVersion
**07.001.011**. Earlier releases and assets are preserved.

GitHub now marks 1.0.1.11 as the official latest release, with prerelease disabled.
The existing release tag and verified download checksums are retained.

## Homebrew Store status

[PR #1991](https://github.com/darkxex/ps5-homebrew-catalog/pull/1991) was approved
and merged as `40607555d3ccac84011e226dca5ce6999257ebfd`. The submission check,
release scan, catalog tests and online ZIP verification passed. Only
`apps/PPSA99288.json` changed. No additional submission is needed for this update.

The [publication workflow](https://github.com/darkxex/ps5-homebrew-catalog/actions/runs/51089874660)
is building the website and signed store feed. The live
[store API](https://prosperostore.net/api/v1/apps/PPSA99288.json) last checked still
served **1.0.1.4-native-experimental**, contentVersion **07.001.004**. Availability
of 1.0.1.11 will be confirmed after deployment and live verification.

The owner submitted through GitHub after HTTP 403 blocked automatic PR creation.
That submission block is resolved for this update; the integration's permissions
have not been changed.

The merged record uses the published GitHub ZIP SHA-256 and tagged icon:

`9c1e7e5e6311da8ac4af6631b1499e64174e40bc807a8f39d99b133d09387b8c`
