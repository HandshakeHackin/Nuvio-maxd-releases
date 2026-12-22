# Nuvio Max'd 1.0.1.11 delivery

[GitHub release](https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/tag/v1.0.1.11-native-experimental) · [Current features](../README.md) · [Verification](../TEST_RESULTS.txt)

The official 1.0.1.11 ZIP, native image, matching source and six supporting
files are published. All nine public downloads match their GitHub SHA-256 digests
and verified local files. The app and tagged metadata use contentVersion
**07.001.011**. Earlier releases and assets are preserved.

GitHub now marks 1.0.1.11 as the official latest release, with prerelease disabled.
The existing release tag and verified download checksums are retained.

## Homebrew Store status

**Submission blocked:** GitHub returned HTTP 403, “Resource not accessible by
integration”, when creating the upstream pull request. No PR was created.
The [validated catalog branch](https://github.com/HandshakeHackin/ps5-homebrew-catalog/tree/update/nuvio-1.0.1.11)
is pushed to the owner's fork. It changes only `apps/PPSA99288.json`.

[Submit the prepared 1.0.1.11 update](https://github.com/darkxex/ps5-homebrew-catalog/compare/main...HandshakeHackin:ps5-homebrew-catalog:update/nuvio-1.0.1.11?expand=1&title=Update+Nuvio+Max%27d+to+1.0.1.11&body=Updates+only+apps%2FPPSA99288.json+to+official+release+1.0.1.11+%28existing+tag+v1.0.1.11-native-experimental%29.%0A%0AAdds+Connection+Health%2C+optional+channel+recovery+and+live+TV+rewind%2C+Pick+for+Me%2C+game+details%2C+downloads%2C+controller+mapping+and+subtitle+fixes.%0A%0AZIP+and+icon+are+pinned+to+the+release+tag%3B+contentVersion+07.001.011.+GitHub+ZIP+SHA-256%3A+9c1e7e5e6311da8ac4af6631b1499e64174e40bc807a8f39d99b133d09387b8c.%0A%0ACatalog+check+and+online+verify%3A+zero+errors%2Fwarnings.+Archive+scan%3A+zero+errors%2C+eight+review+warnings+%28full+report+in+release%29.+Native+compilation%2C+exact-source+CI+and+ZIP%2Fnative-image%2Fsource+verification+passed.+All+nine+public+assets+match+their+GitHub+digests.+New+live+TV+features+still+need+PS5+testing%3B+recovery%2Frewind+default+to+Off.%0A%0ARelease%3A+https%3A%2F%2Fgithub.com%2FHandshakeHackin%2FNuvio-maxd-releases%2Freleases%2Ftag%2Fv1.0.1.11-native-experimental%0A%0AGitHub+prerelease+is+disabled+and+this+is+the+latest+official+release.%0A). Select **Create pull request**
and submit the prefilled form. The catalog must merge and deploy the update
before the store serves it.

The live [store API](https://prosperostore.net/api/v1/apps/PPSA99288.json)
currently lists **1.0.1.4-native-experimental**, contentVersion **07.001.004**.
This is not yet a live store update.

Catalog format and online release verification passed with zero errors/warnings.
All 315 catalog records validate. The archive scan passed with zero errors and
eight review warnings; see the release's `catalog-scan.log`. Helper approvals
were not changed. The icon is pinned to the new tag and the ZIP checksum is
GitHub's published digest:

`9c1e7e5e6311da8ac4af6631b1499e64174e40bc807a8f39d99b133d09387b8c`

## Prepared submission text

Updates only apps/PPSA99288.json to official release 1.0.1.11 (existing tag v1.0.1.11-native-experimental).

Adds Connection Health, optional channel recovery and live TV rewind, Pick for Me, game details, downloads, controller mapping and subtitle fixes.

ZIP and icon are pinned to the release tag; contentVersion 07.001.011. GitHub ZIP SHA-256: 9c1e7e5e6311da8ac4af6631b1499e64174e40bc807a8f39d99b133d09387b8c.

Catalog check and online verify: zero errors/warnings. Archive scan: zero errors, eight review warnings (full report in release). Native compilation, exact-source CI and ZIP/native-image/source verification passed. All nine public assets match their GitHub digests. New live TV features still need PS5 testing; recovery/rewind default to Off.

Release: https://github.com/HandshakeHackin/Nuvio-maxd-releases/releases/tag/v1.0.1.11-native-experimental
