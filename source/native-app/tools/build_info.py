"""Record the source and dependency pins used for a native image."""
import json
import os
import hashlib
from pathlib import Path
import subprocess
import sys
from validate_display_metadata import validate_display_metadata

root = Path(__file__).resolve().parents[1]
def git(*args):
    return subprocess.check_output(['git', '-C', str(root.parent), *args], text=True).strip()

try:
    repository_root = Path(git('rev-parse', '--show-toplevel')).resolve()
    if root.parent.resolve() not in (repository_root, repository_root / 'source'):
        raise ValueError('source archive is outside its original repository')
    source_commit = git('rev-parse', 'HEAD')
    source_dirty = bool(git('status', '--porcelain', '--untracked-files=normal'))
except (subprocess.CalledProcessError, ValueError):
    archived = json.loads((root.parent / 'source-archive.json').read_text())
    source_commit = archived['sourceCommit']
    source_dirty = any(not (root.parent / path).is_file() or
                       hashlib.sha256((root.parent / path).read_bytes()).hexdigest() != digest
                       for path, digest in archived['fileSha256'].items())
    for file in root.rglob('*'):
        relative = file.relative_to(root)
        if relative.parts[0] in ('build', 'dist', 'test-output') or '__pycache__' in relative.parts:
            continue
        if file.is_file() and str(file.relative_to(root.parent)) not in archived['fileSha256']:
            source_dirty = True

display_profile = validate_display_metadata(json.loads(
    (Path(sys.argv[1]).parent / 'sce_sys/param.json').read_text()))
language_registry=json.loads((root/'ui/locales/languages.json').read_text())
language_counts={item['code']:len(json.loads((root/'ui/locales'/(item['code']+'.json')).read_text())['strings']) for item in language_registry}
info = {
    'name': "Nuvio Max'd",
    'version': '1.0.1.21-native',
    'controllerMapping': {'issue': 30, 'profileLocal': True, 'controllerButtons': 10, 'protectedNavigationSelectBack': True, 'standardDialogsAndKeyboards': True, 'remoteMappingsIndependent': True, 'heldInputSuppressedOnChanges': True, 'mappedButtonHints': True, 'resetAndSaveRollback': True, 'bufferedSampleEdgesPreserved': True, 'protectedInputEdgesUnchanged': True, 'postUpdateProfileScope': True, 'hardwareVerified': False},
    'keyboardCaret': {'issue': 36, 'blinking': True, 'editResetsBlink': True, 'reducedMotionSteady': True, 'trailingSpacesVisible': True, 'logicalEndPosition': True, 'rtlMapping': True, 'longQueryViewport': True, 'secretFieldsAffected': False, 'hardwareVerified': False},
    'downloadReservation': {'issue': 38, 'defaultMiB': 512, 'profileQuotaAllocatesStorage': False, 'automaticResize': False, 'hardwareVerified': False},
    'subtitlePosition': {'issue': 40, 'options': 5, 'defaultIndex': 2, 'perProfile': True, 'live': True, 'engines': ['native', 'evo', 'vlc'], 'safeInsetPixels1080': 24, 'hardwareVerified': False},
    'usenet': {'issue': 42, 'standalone': True, 'optIn': True, 'profileLocalCredentials': True, 'credentialSync': False, 'providers': 'NNTP', 'indexers': 'Newznab', 'tlsPeerVerification': True, 'cacheBytes': 33554432, 'diskPreallocation': False, 'loopbackOnly': True, 'seekable': True, 'formats': ['direct-yEnc-video', 'stored-RAR4', 'stored-RAR5'], 'compressedArchives': False, 'passwordProtectedArchives': False, 'hardwareVerified': False},
    'appStorageCapacity': {'issue': 37, 'method': 'sceAppContentDownloadDataGetAvailableSpaceKb', 'mount': '/download0', 'units': 'KiB', 'optionalScopedModule': True, 'normalImports': ['sceAppContentInitialize', 'sceAppContentDownloadDataGetAvailableSpaceKb'], 'runtimeSymbolLookup': False, 'importNullGuard': True, 'importBinding': 'checked-plt-jump-slots', 'eagerGlobalDataSlots': False, 'systemReadinessCheck': 'sceSysmoduleIsLoaded', 'systemModuleLoader': 'sceSysmoduleLoadModule', 'systemModuleId': 180, 'postLoadRescan': False, 'moduleScans': 0, 'maxModuleHandles': 0, 'systemLoadAttempts': 1, 'legacyPathAttempts': 0, 'readOnly': True, 'automaticResize': False, 'declaredMiB': 512, 'unknownFailsClosed': True, 'diagnosticSchema': 'DLS1', 'onScreen': True, 'persistedPerProfile': True, 'privateFieldsInReport': False, 'hardwareVerified': False},
    'storageCapacityFix': {'issue': 37, 'nativeImport': '_fstatfs', 'identityImport': 'geteuid', 'privilegedFreeBlocks': True, 'nonPrivilegedAvailableBlocks': True, 'unknownIsNotFull': True, 'numericDiagnosticsOnly': True, 'reserveBytes': 268435456, 'hardwareVerified': False},
    'keyboardPreferences': {'issue': 36, 'profileLocal': True, 'latinAlphabeticalLayout': True, 'nativeLanguageOrderRetained': True, 'buttons': ['Square','L1','R1','L2','R2'], 'protectedConfirmBackSearchSystemIme': True, 'resetAndSaveRollback': True, 'hardwareVerified': False},
    'simklResumeFix': {'issue': 34, 'missingRuntimeMetadata': True, 'metadataLookupsPerRefresh': 8, 'metadataSchedulingWindowSeconds': 8, 'metadataCacheEntries': 256, 'localDurationFallback': True, 'relativePosterIds': True, 'tvNextUp': True, 'unknownAnimeMappingGuessed': False, 'liveAccountVerified': False, 'hardwareVerified': False},
    'dpadSearch': {'issue': 30, 'upFocusesField': True, 'okOpensKeyboard': True, 'downOrBackRestoresFocus': True, 'sidebarAndTopNavigation': True, 'holdingUpDoesNotLeaveList': True, 'hardwareVerified': False},
    'liveReliability': {'connectionHealth': True, 'healthMaxEndpoints': 24, 'healthDeadlineSeconds': 30, 'metadataOnlyHead': True, 'healthRedirects': False, 'healthReportPrivateDetails': False, 'smartRecoveryOptIn': True, 'maxBackups': 3, 'stopOldPlayerFirst': True, 'timeshiftOptIn': True, 'timeshiftEngines': ['native', 'evo'], 'timeshiftStorage': 'RAM only', 'timeshiftMaxBytes': 268435456, 'timeshiftMaxSeconds': 600, 'timeshiftMaxPackets': 65536, 'timeshiftCaptureConnections': 1, 'timeshiftAudioTrackSwitch': False, 'hardwareVerified': False},
    'moviePicker': {'tab': 'Pick for Me', 'discover': True, 'libraryAndAddonLists': True, 'moviesOnly': True, 'genreEraAndUsRatingFilters': True, 'skipKnownWatched': True, 'resolveImdbAndTmdbAliases': True, 'recentPicksExcluded': True, 'profileLocalFilters': True, 'maxRequests': 12, 'deadlineSeconds': 25, 'maxResponseBytes': 1048576, 'maxCandidates': 200, 'maxLibraryEntriesScanned': 10000, 'maxMetadataCandidates': 6, 'normalTitleAndSourceMenu': True, 'autoPlayback': False, 'hardwareVerified': False},
    'sportsGamePanel': {'browseAndPlayback': True, 'sections': ['Events', 'Stats', 'Line-ups', 'Top Players', 'Table'], 'liveRefreshSeconds': 30, 'otherRefreshSeconds': 300, 'standingsRefreshSeconds': 600, 'maxResponseBytes': 2097152, 'maxRowsPerSection': 160, 'hideScoresRespected': True, 'projectedLiveStandings': False, 'hardwareVerified': False},
    'downloadLibraryFix': {'issue': 37, 'descriptorMetadata': True, 'nativeImport': '_fstat', 'pathnameMetadataRequired': False, 'missingLibraryAllowed': True, 'corruptIndexPreserved': True, 'symlinksRejected': True, 'diagnosticFields': ['stage', 'errno'], 'hardwareVerified': False},
    'downloadQueue': {'enabled': True, 'profileLocal': True, 'maxPending': 20, 'maxActive': 1, 'metadataPersists': True, 'sourceUrlsPersisted': False, 'requestHeadersPersisted': False, 'pauseResumeCancel': True, 'freshSourceRequiredAfterRestart': True, 'deferNextWhilePlaying': True, 'hardwareVerified': False},
    'downloadRecovery': {'privatePartialFiles': True, 'automaticAttempts': 3, 'requestDeadlineSeconds': 10800, 'resumption': 'HTTP Range + strong ETag + exact effective URL', 'range206Validated': True, 'changedSourceRestartsOrStops': True, 'noValidatorRestarts': True, 'sourceSelectionAfterRestart': True, 'partialFilesPlayable': False, 'hardwareVerified': False},
    'offlineSubtitles': {'manualSelection': 'Downloads > Save subtitles', 'maxFilesPerVideo': 4, 'maxFileBytes': 8388608, 'formats': ['SRT', 'WebVTT', 'ASS/SSA', 'MicroDVD'], 'privateAtomicFiles': True, 'validatedBeforeSave': True, 'hashCheckedBeforePlayback': True, 'quotaIncluded': True, 'networkNeededForSavedPlayback': False, 'profileLocal': True, 'hardwareVerified': False},
    'offlineDownloadStartup': {'lastSelectedUnlockedProfileOnly': True, 'localFilesOnly': True, 'cachedIdentityOnly': True, 'networkRequiredToOpenFiles': False, 'pinProfilesRequireOnlineVerification': True, 'verifiedAccountProfileGranted': False, 'cloudWritesInLocalMode': False, 'localResume': True, 'newerLocalDownloadResumeSurvivesAccountRefresh': True, 'hardwareVerified': False},
    'videoDownloads': {'optIn': True, 'profileLocal': True, 'storage': 'PS5 saved storage', 'directFiles': True, 'cachedDebridFiles': True, 'hlsDashOrLive': False, 'usb': False, 'maxEntries': 128, 'maxFileBytes': 107374182400, 'defaultQuotaBytes': 21474836480, 'freeSpaceReserveBytes': 268435456, 'atomicCompletion': True, 'sourceUrlsPersisted': False, 'requestHeadersPersisted': False, 'cancelAndDelete': True, 'completedFilesSurviveRestart': True, 'unfinishedDownloadsResumeAutomatically': False, 'hardwareVerified': False},
    'releaseChannel': 'stable',
    'buildIntegrity': {'offline': True, 'signature': 'Ed25519', 'fileHashes': 'SHA-256', 'signedRelease': bool(os.environ.get('NUVIO_RELEASE_SIGNING_KEY')), 'creditsRequired': True, 'warningOnly': True, 'startupAndManualChecks': True, 'noDeviceIdentifiers': True, 'noNetworkReporting': True, 'maxManifestBytes': 131072, 'maxFiles': 512, 'maxFileBytes': 134217728, 'maxTotalBytes': 268435456, 'deadlineSeconds': 30, 'hardwareVerified': False},
    'ageRatings': {'source': 'TMDB', 'detailPage': True, 'countryChoices': 32, 'defaultCountry': 'US', 'fallbackCountry': 'US', 'badgeIncludesCountry': True, 'profileLocal': True, 'profileBackup': True, 'hideWhenMissing': True, 'extraTitleRequests': False, 'parentalFiltering': False, 'countryScanLimit': 256, 'releaseScanLimit': 256, 'maxLabelBytes': 48, 'hardwareVerified': False},
    'watchedStateFix': {'mdblistNestedEpisodes': True, 'boundedHistoryPagination': True, 'activitySummariesExpanded': False, 'explicitEpisodesOnly': True, 'legacyScopeCacheRetired': True, 'watchedRefreshPreservesFocus': True, 'historyBasedMovieIndicators': True, 'localMarksRetainedOnIncompleteRead': True, 'liveAccountVerified': False},
    'mdblistMembershipFix': {'scalarAndMediaReceipts': True, 'removedReceipt': True, 'rawRemoteReconciliation': True, 'boundedOffsetPagination': True, 'guardedIdShapeCompatibility': True, 'liveAccountVerified': False},
    'interfaceLanguages': {'available': [item['code'] for item in language_registry], 'default': 'en', 'savedLocally': True, 'restartToApply': True, 'englishFallback': True, 'catalogEntries': language_counts['en'], 'translationsPerLanguage': language_counts, 'coreMenuEntries': len(json.loads((root/'ui/locales/core.json').read_text())['strings']), 'advancedHelpMayUseEnglish': True, 'arabicTextShaping': True, 'rtlTextLanguages': ['ar'], 'mirrorsScreenLayout': False, 'changesPlaybackLanguages': False, 'hardwareVerified': False},
    'configurationBackup': {'authenticatedEncryption': True, 'cipher': 'AES-256-GCM', 'kdf': 'PBKDF2-HMAC-SHA256-600000', 'profileScope': True, 'rollbackJournal': True, 'manualGoogleDriveSync': True, 'conditionalCloudUpdates': True, 'googleApplicationBundled': False, 'maxPlainBytes': 16777216, 'excludesAccountSessionsAndHistory': True, 'hardwareVerified': False},
    'tvdbOrdering': {'profileCredentials': True, 'perSeriesOrder': True, 'verifiedOneToOneMappings': True, 'canonicalHistoryIdentity': True, 'splitCombinedMappings': False, 'metadataProvider': 'TheTVDB.com', 'hardwareVerified': False},
    'stalkerPortal': {'liveTv': True, 'guide': True, 'moviesAndSeries': True, 'providerAssignedMac': True, 'memoryOnlyTokens': True, 'boundedPagination': True, 'credentialRedirects': False, 'hardwareVerified': False},
    'detailActions': {'libraryMembership': True, 'nuvioLibrarySync': True, 'trackerLibraryWrites': ['trakt','mdblist'], 'simklLibraryReadOnly': True, 'movieWatchedToggle': True, 'seriesSeasonWatchedBatch': True, 'bulkEpisodeLimit': 5000, 'confirmBulkChanges': True, 'futureUnknownDateGuard': True, 'profileAndServiceGuards': True, 'privateOfflineQueues': True, 'keepsResumeSeparate': True, 'controllerGlyphHints': True, 'hardwareVerified': False},
    'peopleBrowsing': {'castAndCrewPhotos': True, 'personBiography': True, 'movieAndTvCredits': True, 'configuredAddonPlayback': True, 'titleIdMapping': 'TMDB external IDs to IMDb, supported TMDB IDs otherwise', 'maxCastMembers': 80, 'maxCreditsPerKind': 256, 'historyDepth': 8, 'profileScopedCancellation': True, 'metadataProvider': 'TMDB', 'hardwareVerified': False},
    'issue10PlaybackControls': {'sourceSwitchPosition': True, 'torrentFilePicker': True, 'liveSubtitleAppearance': True, 'audioDelayStepsMs': [100, 200], 'containerAndMeasuredRatesDistinguished': True, 'hardwareVerified': False},
    'sportsHub': {'optional': True, 'profileSelections': True, 'sportLeagueTeamPicker': True, 'regions': True, 'scoreSpoilers': True, 'guideChannelCandidates': True, 'boundedPublicCatalogue': True, 'referenceCommit': 'd46b29a47487919057819602b614d5f7fbde7cba', 'hardwareVerified': False},
    'sourceSelection': {'metadataChecks': True, 'profilePreferences': True, 'qualityLanguageSizeHdr': True, 'explicitRankedPlay': True, 'showAllOverride': True, 'nextEpisodeFiltering': True, 'hardwareVerified': False},
    'usbTorrentCache': {
        'issue': 28, 'optIn': True, 'defaultLocation': 'internal', 'usbMounts': 8,
        'selectedMountOnly': True, 'cacheGiB': [1, 2, 4, 6], 'helper': 'nuvio-usb-cache.elf',
        'loader': '127.0.0.1:9021', 'extraListener': False, 'anonymousFileBeforeFirstWrite': True,
        'noUserPathInput': True, 'directoryDescriptorsAndNoFollow': True,
        'maxBytes': 6442450944, 'chunkBytes': 262144, 'operationDeadlineSeconds': 5,
        'socketTimeoutSeconds': 1, 'ramFallbackMaxBytes': 402653184,
        'fallbackWritesInternalRollingCache': False, 'lostPiecesRequestedAgain': True,
        'settingsAndMetadataRemainInternal': True, 'cachePrivatePerSession': True,
        'closeOnStopAndProfileSwitch': True, 'cachedReaderStopAndCancelGuard': True,
        'cacheChangesDuringPlayback': False,
        'hardwareVerified': False,
    },
    'missingProviderRecovery': {
        'issue': 29, 'triggerStatuses': [404, 410], 'originalRepositoryOnly': True,
        'sameUniqueProviderId': True, 'preservesProfileSettingsAndEnablement': True,
        'maxManifestBytes': 1048576, 'maxScriptBytes': 1048576, 'maxProviders': 256,
        'maxScriptRetries': 1, 'totalDeadlineSeconds': 15, 'requestAndRedirectGuardsRetained': True,
        'testerRootCauseConfirmed': False, 'hardwareVerified': False,
    },
    'torrentExperience': {'explicitFileResume': True, 'verifiedBufferTelemetry': True, 'recoveryActions': True, 'safeCacheCleanup': True, 'redactedDiagnosticTextQr': True, 'hardwareVerified': False},
    'titleId': sys.argv[2],
    'thaiSubtitleFix': {'issue': 27, 'untaggedAndMislabeledUtf8': True, 'genericAssFontFallback': True, 'nativeAndEvo': True, 'vlcBundledFonts': True, 'legacyThaiEncoding': ['Windows-874','TIS-620'], 'legacyDecodingRequiresThaiHint': True, 'utf8AndBomPrecedence': True, 'fallbackFont': 'NuvioSubtitleFallback-Regular.ttf', 'fallbackFontSha256': 'ad1b566bcc58e60627fa875eb28fda12b7014a09e258f8bd5c5396de7e1c4c71', 'fallbackCodePoints': 4021, 'originalFontsUnchanged': True, 'fontProviderRequiresSystemFonts': False, 'hardwareVerified': False},
    'unifiedTvGuide': {'allSourcesView': True, 'sourceIdentitiesPreserved': True, 'profileLocal': True, 'personalAndFree': True, 'perSourceGuideAndClock': True, 'xmltvAndProviderGuides': True, 'explicitCrossSourceBackups': True, 'maxSources': 17, 'maxChannels': 100000, 'maxRetainedChannelBytes': 33554432, 'loadTimeoutSeconds': 120, 'sourceLoadTimeoutSeconds': 30, 'guideConcurrency': 2, 'guideCacheChannels': 256, 'retainedXmlDocumentsBytes': 33554432, 'hardwareVerified': False},
    'freeLiveTv': {'defaultEnabled': False, 'profileLocal': True, 'disclaimerRequired': True, 'disclaimerVersion': 1, 'disclaimerLanguages': [item['code'] for item in language_registry], 'subscriptionRequired': False, 'countrySelection': True, 'multipleCountries': True, 'maxSelectedCountries': 256, 'maxCombinedCatalogueBytes': 33554432, 'loadTimeoutMs': 90000, 'personalSourcesPreserved': True, 'catalogueProject': 'jyotiprakash101/nuvio-livetv', 'sources': ['iptv-org','Free-TV','AdeelWajid/iptv_validated_list','dearbulut/iptv','Samsung TV Plus','Pluto TV','Roku Channel'], 'maxCatalogueBytes': 8388608, 'maxCountryBytes': 262144, 'maxCountryChannels': 10000, 'maxChannels': 100000, 'perChannelGuide': True, 'maxGuideBytes': 1048576, 'guideConcurrency': 2, 'guideCacheChannels': 256, 'credentialsUploaded': False, 'hardwareVerified': False},
    'providerPlugins': {'engine': 'QuickJS 2026-06-04', 'repositories': True, 'perProviderOptIn': True, 'consoleSocketMode': 'direct SO_NBIO via wrapped pinned curlx_nonblock; retains public-address checks', 'hardwareVerified': False},
    'cloudstreamPorts': {'standalonePs5': True, 'androidBytecodeExecution': False, 'repository': 'Bnyro/GermanProviders', 'portRepository': 'dw98-git/nuvio-german-providers', 'portCommit': 'ab054659edcdfee0599a50af0e219509d835415c', 'portVersion': '1.0.16', 'bundledPorts': 20, 'sha256CheckedBeforeExecution': True, 'perProviderOptIn': True, 'profileIsolated': True, 'unsupportedProvidersVisible': True, 'unavailableSourcesVisible': True, 'maxManifestBytes': 1048576, 'maxProviderEntries': 256, 'sourceRequestDeadlineSeconds': 15, 'hardwareVerified': False},
    'mediaRemote': {'hdmiCec': True, 'buttonRemapping': True, 'pressToAssign': True, 'testButtonDetection': True, 'appLocalOnly': True, 'controllerUnchanged': True, 'hardwareVerified': False},
    'iptvLibrary': {'conditionalSidebar': True, 'xtreamVod': True, 'profileLocalResume': True, 'cachedCatalogs': True, 'providerErrorGuidance': True, 'alphabetNavigation': True, 'savedCatalogSearch': 'active-profile movies/series; provider-labelled; bounded and cancellable', 'hardwareVerified': False},
    'upstreamRefresh': {'date': '2026-10-27', 'rectangleYuvUploads': True, 'nativeVp9Profile2': True, 'xtreamMultiCategory': True, 'addonManifestRevalidation': 'best effort, bounded worker budget', 'hardwareVerified': False},
    'dependencyMaintenance20261103': {'ffmpeg': '7.0.3', 'expat': '2.10.0', 'libpng': '1.6.59', 'freetype': '2.15.0', 'harfbuzz': '15.0.0', 'fribidi': '1.0.18', 'libassHardeningPatches': 5, 'nativeEvoHevcBaseLayerFilter': True, 'graphicsPinsUnchanged': True, 'hardwareVerified': False},
    'dependencyMaintenance20261105': {'harfbuzz': '15.1.0', 'libxml2': '2.15.4', 'libwebp': '1.6.0', 'cheerio': '1.2.0 slim', 'selectorAdvisoryFixed': 'GHSA-rp65-9cf3-cjxr', 'ps5XmlRandomSource': 'SDK arc4random_buf', 'ffmpegPinsPreserved': True, 'hardwareVerified': False},
    'maintenanceUpdates': {'libass': '0.17.5', 'curl': '8.23.0', 'openssl': '4.1.0', 'json': '3.12.0', 'videoModulePreloadBeforeGraphics': True, 'boundedArtworkQueues': True, 'hevcSpsColourFallback': True, 'playbackTrackReopenRecovery': True, 'vlcOwnedHttpFailureStopsAccessFallback': True, 'embeddedChapters': ['native', 'evo', 'vlc'], 'hardwareVerified': False},
    'issue25SubtitleDns': {'consoleResolverOnCallerThread': True, 'curlDnsWorkerRequired': False, 'perRequestAddressOverrides': True, 'urlHostnameAndTlsVerificationRetained': True, 'maxLookupMs': 5000, 'maxAttempts': 2, 'maxRedirects': 8, 'totalDeadlineMs': 60000, 'maxDecodedBytes': 8388608, 'accountAndAddonTransportUnchanged': True, 'diagnosticsExcludePrivateAddresses': True, 'hardwareVerified': False},
    'issue25ReadAheadRetry': {'deferWholePacketsAtEventBound': True, 'preserveEarliestPendingCues': True, 'maxEmbeddedEventsPerTrack': 10000, 'maxPendingPackets': 4096, 'maxPendingBytes': 33554432, 'expiredEventsOnlyPruned': True, 'seekClearsDeferredPackets': True, 'openSubtitlesTimeoutChanged': True, 'hardwareVerified': False},
    'issue25Followup': {'denseAssActiveCuesPreserved': True, 'maxEmbeddedEventsPerTrack': 10000, 'expiredEventsOnlyPruned': True, 'externalTimelineRetainedForSeeking': True, 'embeddedRetentionClockIndependentOfExternalSync': True, 'sharedDnsAddressesOnly': True, 'dnsScope': 'playback range readers; subtitle files use private console DNS', 'accountAndAddonDnsUnchanged': True, 'freshDnsOnStreamRetry': True, 'dnsTtlSeconds': 60, 'freshDnsOnSubtitleRetry': True, 'streamWorkerAllocationRecovery': True, 'existingReaderFallback': True, 'evoCrashRootCauseConfirmed': False, 'hardwareVerified': False},
    'issueTestFixes': {'issues': [12, 13], 'sharedSubtitleSizeScale': [42, 50, 60, 75, 100], 'independentLibraryArtwork': True, 'metadataConcurrencyLimit': 4, 'reporterConfirmationPending': False, 'reporterConfirmedFixes': [12, 13]},
    'librarySearch': {'activeProfileOnly': True, 'selectedLibrarySourceOnly': True, 'localLoadedTitlesOnly': True, 'typeAndSortFilters': True, 'clearOnProfileOrSourceChange': True, 'hardwareVerified': False},
    'newEpisodeIndicators': {'activeLibrarySeries': True, 'syncedHistoryRequired': True, 'airedDatesRequired': True, 'skipInProgress': True, 'profileScoped': True, 'metadataConcurrencyLimit': 2, 'hardwareVerified': False},
    'upstreamAdaptations20261102': {'nightMode': 'optional PCM, off by default', 'stereoLfeLevels': [0,50,100], 'guideClockCorrection': 'profile/source scoped, +/-12 hours', 'chapterSkipIntervals': True, 'trailerLanguageFallback': True, 'subtitleAutoSync': 'optional Native/EVO, bounded embedded text timing reference', 'subtitleReaderQueue': '4096 packets / 32 MiB', 'libassInputHardening': True, 'hardwareVerified': False},
    'passwordKeyboard': {'secretImeType': 'Basic Latin (1)', 'passwordMasking': True, 'disableLearning': True, 'disableResume': True, 'firmware7VerificationPending': True, 'issue': 14},
    'mediaServers': {'providers': ['jellyfin', 'emby', 'plex'], 'experimental': True, 'perProfileConnections': True, 'conditionalSidebar': True, 'directPlayback': True, 'compatibleHls': True, 'serverProgressReporting': True, 'lanHttp': True, 'plexDeviceLink': True, 'plexTokenRenewal': True, 'hardwareVerified': False, 'reporterConfirmationPending': True},
    'readAheadSeconds': [30, 60, 120, 300],
    'architecture': 'single native OpenGL app with integrated playback',
    'sourceCommit': source_commit,
    'sourceDirty': source_dirty,
    'dependencies': json.loads((root / 'dependencies.json').read_text()),
    'updater': {'repository': 'HandshakeHackin/Nuvio-maxd-releases', 'format': 'FFPFSC', 'helper': 'nuvio-updater.elf', 'shadowmountApi': '1.7 / public HTTP API v1', 'automaticInstallHardwareVerified': False},
    'userExperienceUpdates': {'versionChangelog': True, 'installSourceSelector': True, 'optionalDonationQr': True, 'sourceAwareUpdateReminders': True, 'startupUpdateCheck': True, 'subtitleStylingPreview': True, 'customSeekIntervals': True, 'customEpisodeCountdown': True, 'reducedMotion': True, 'higherContrast': True, 'privateRuntimeAndCrashDiagnostics': True, 'backgroundLogging': True, 'calmerBackgrounds': 'optional, saved locally; video quality unchanged', 'nativePresentation': 'timestamp order with bounded source-frame catch-up', 'longWordWrapping': 'UTF-8 code-point boundaries', 'updaterBackup': 'retains previous verified image'},
    'playbackQualityUpdates': {'sampleClock': True, 'seekGate': True, 'decoderFailureReseek': True, 'surroundPcm': True, 'floatingPointAudio': 'stereo fallback only', 'preferredPcm': 'S16 48 kHz', 'explicitStereoDownmix': True, 'pcmLevelDiagnostics': True, 'pcmDeviceLatencyEstimateGrains': 2, 'audioStereoFallback': True, 'embeddedFirstSubtitleDefaults': True, 'manualSubtitleChoiceProtected': True, 'externalSubtitleReopenRecovery': True, 'libassStyledText': True, 'bitmapSubtitles': True, 'bundledCjkThaiFonts': True, 'packetSlabBytes': 268435456, 'packetHardBudgetBytes': 335544320, 'pcmRingSeconds': 2, 'hardwareVerified': False},
    'experimentalAv': {'driverOwnedHdrSwitch': True, 'pcmDefault': True, 'audioModes': ['pcm','auto','bitstream'], 'bitstreamCodecs': ['AC3','EAC3','DTS core'], 'trueHdDtsHd': 'decoded PCM; S16 output preferred for compatibility', 'autoHonorsStereo': True, 'hardwareVerified': False, 'driverPatchSha256': hashlib.sha256((root/'gl/scanout_driver_extension.inc').read_bytes()).hexdigest(), 'driverObjectSha256': hashlib.sha256(Path(sys.argv[3]).read_bytes()).hexdigest()},
    'consoleLightSync': {'default': True, 'setting': 'Appearance & Lighting', 'channels': ['blue','white','amber'], 'approximateLogoColours': True, 'backgroundWorker': True, 'maxUpdatesPerSecond': 5, 'restoreOnDisableAndExit': True, 'respectSystemOwnership': True, 'hardwareVerified': False},
    'settingsCategories': True,
    'launcherUsability': {'preferredStartPage': True, 'profileLocal': True, 'disabledPageFallback': 'home', 'automaticPlayback': False, 'rememberGroupPerSource': True, 'renameChannels': True, 'hideAndRestoreChannels': True, 'originalChannelIdentityRetained': True, 'customChannelLimit': 1000, 'backupChannels': True, 'backupSource': 'current loaded view; source identity and headers retained', 'backupLimit': 32, 'hiddenBackupsIncluded': True, 'headersKeptPerChannel': True, 'automaticSwitching': False, 'encryptedConfigurationBackup': True, 'hardwareVerified': False},
    'localTestBuild': {'revision': '1.0.1.21', 'multiviewExperimental': True, 'hardwareVerified': False},
    'playbackBadges': {'sourceResolution': True, 'sourceHdr': True, 'selectedAudioChannels': True, 'releaseType': True, 'codecs': True, 'decodedFactsOverrideFilename': True, 'hardwareVerified': False},
    'settingsSearch': {'allCategories': True, 'caseInsensitive': True, 'hardwareVerified': False},
    'liveTv': {'sources': ['M3U', 'Xtream Codes', 'Stalker / Ministra', 'USB playlists', 'Free Live TV'], 'groups': True, 'search': True, 'favorites': True, 'profileLocal': True, 'usbPlaylistNativeIoFix': True, 'usbMountDiagnostics': True, 'usbReaderHelper': {'explicitChoice': True, 'roots': 8, 'readOnly': True, 'changesAppCredentials': False, 'payloadRuntimePreparesOwnCapabilities': True, 'extraListener': False, 'loader': '127.0.0.1:9021', 'oneRequestPerLaunch': True, 'profileWritesInApp': True, 'hardwareVerified': False}, 'usbDirectoryTypeFallback': 'picker hints only; import metadata required', 'usbPlaylistImport': True, 'usbImportedCopyProfileLocal': True, 'usbPlaylistHardwareVerified': False, 'nowNextGuide': True, 'optionalTimeGrid': True, 'maxListingsPerChannel': 96, 'xmltv': True, 'xtreamShortEpg': True, 'profileLocalGuideToggle': True, 'guideDocumentMaxBytes': 33554432, 'recording': False, 'catchup': False, 'hardwareVerified': False},
    'trailers': {'entry': 'Options → Watch trailer', 'sources': ['addon metadata', 'TMDB', 'supported public YouTube formats'], 'directFilePreference': True, 'officialPhoneQrFallback': True, 'exportsPrivateStreamLinks': False, 'universalYouTubePlayback': False, 'browsingAutoplay': False, 'updatesWatchHistory': False, 'hardwareVerified': False},
    'recentSources': {'sessionOnly': True, 'profileScoped': True, 'torrentTtlSeconds': 300, 'directHttpTtlSeconds': 60, 'backgroundRefresh': True, 'reloadBypassesCache': True},
    'nativeSeekRecovery': {'retiresOldEofBeforeSeekGateRelease': True, 'queueAndSeekDiagnostics': True, 'fullCandidateHardwareVerified': False},
    'nativeAudioSwitch': {'preservesPositionAndPause': True, 'retiresPreviousTrackPackets': True, 'reporterConfirmedTestBuild': '0.5.34.4', 'confirmation': 'https://github.com/HandshakeHackin/Nuvio-maxd-releases/issues/8#issuecomment-6294939778', 'fullCandidateHardwareVerified': False},
    'presentationTiming': {'source': 'VideoOut completed flip process timestamp', 'paths': ['GPU command', 'CPU submit'], 'minimumSamples': 3, 'maximumVideoLeadMs': 40, 'maximumSampleDelayMs': 100, 'staleAfterMs': 1000, 'physicalTvReceiverLatencyMeasured': False, 'hardwareVerified': False},
    'vlc': json.loads((root/'third_party/vlc/UPSTREAM.json').read_text()),
    'dependencyRefresh20261113': json.loads((root/'dependencies.json').read_text())['dependencyRefresh20261113'],
    'dependencyUpgrade20261129': json.loads((root/'dependencies.json').read_text())['dependencyUpgrade20261129'],
    'channelListRefresh': {
        'intervalHours': [0, 1, 3, 6, 12, 24], 'defaultHours': 6, 'profileLocal': True,
        'freeAndPersonalSources': True, 'unifiedView': True, 'startsAfterFirstLoad': True,
        'whileAppOpenOnly': True, 'playbackAndMenusDeferred': True, 'automaticDownloadCancellation': True,
        'failedOrPartialRefreshKeepsLastListAndGuide': True, 'manualRefreshWithOff': True,
        'retryBackoffSeconds': [300, 600, 1200, 2400, 3600], 'encryptedBackup': True,
        'hardwareVerified': False,
    },
    'searchNavigation': {
        'issue': 19, 'keyboardLanguages': ['en', 'de', 'es', 'fr', 'he', 'ar', 'ru', 'th', 'ja', 'ko', 'zh-Hans'],
        'chineseAndKanjiConversion': 'PS5 system IME', 'hangulComposition': True,
        'configuredCatalogSuggestions': True, 'suggestionDebounceMs': 500, 'maximumSuggestionCatalogs': 8,
        'maximumSuggestionRequests': 2, 'maximumSuggestions': 6, 'suggestionResponseLimit': 524288,
        'suggestionRequestTimeoutMs': 4000, 'suggestionDeadlineMs': 12000,
        'optionalTopNavigation': True, 'dedicatedSearchTab': True, 'allEnabledSectionsReachable': True,
        'profileScopedPreferences': True, 'privateEntryUnchanged': True, 'playbackShortcutsPreserved': True,
        'hardwareVerified': False,
    },
    'hardwareVerified': False,
    'controllerLightbar': {'logoPalette': 'teal/white/pink-purple', 'cycleSeconds': 18, 'sharedBootEnvelope': True, 'steadyAfterBoot': False, 'steadyWithReducedMotion': True, 'reducedMotion': True, 'maxUpdatesPerSecond': 30, 'reconnectRecovery': True, 'systemResetOnClose': True, 'hardwareVerified': False},
    'graphicsRefresh': {'opengl': '1.0.2', 'periodicDriverStatistics': 'opt-in; teardown summary retained', 'streamReloadSelection': True, 'startupStageTiming': True, 'hardwareVerified': False},
    'startupHotfix': {'displayFailureHaltConditional': True, 'productionEntryPointCompilerGuard': True, 'hardwareVerified': False},
    'firmwareTarget': '9.00 and above where required jailbreak and homebrew tools work; below 9.00 untested',
    'verifiedFirmwares': [],
    'applicationDisplayProfile': display_profile,
    'accountProfiles': {'maximum': 6, 'selection': True, 'create': True, 'pinVerification': 'Nuvio RPC', 'isolatedLocalData': True, 'sourceInheritance': True, 'sourceSyncQueue': True, 'watchedItemsSync': True, 'hardwareVerified': False},
    'cloudProgressSync': True,
    'tracking': {
        'providers': ['trakt', 'simkl', 'mdblist'],
        'librarySourceDefault': 'nuvio',
        'watchProgressSourceDefault': 'nuvio',
        'independentSourceSelectors': True,
        'connectedSourcesOnly': True,
        'profileScoped': True,
        'offlineWriteQueue': True,
        'temporaryReadFallback': 'Nuvio Library / Nuvio Sync',
        'phonePairingRequiresAppRegistration': True,
        'hardwareVerified': False,
    },
    'connectedServices': {
        'providers': ['torbox', 'premiumize'],
        'torboxAuthentication': ['device QR', 'API key', 'Nuvio Sync import'],
        'premiumizeAuthentication': ['API key', 'Nuvio Sync import'],
        'sync': 'explicit read-only credential import from selected Nuvio profile',
        'clientResolve': True,
        'cachedFilesOnly': True,
        'fileQuality': 'original provider file; no provider transcoded stream link',
        'preferredProvider': True,
        'cloudLibrary': False,
        'backgroundLinkPreparation': True,
        'preparationDefaultCandidates': 2,
        'preparationMaxCandidates': 5,
        'preparationMaxConcurrent': 1,
        'preparationStartsPerMinute': 6,
        'preparationStartsPerHour': 30,
        'preparedLinkTtlSeconds': 300,
        'preparedLinkCacheCapacity': 100,
        'preparedLinksPersisted': False,
        'hardwareVerified': False,
    },
    'episodePlayback': {'timings': ['IntroDB', 'AniSkip', 'optional Anime-Skip'], 'skipIntro': True, 'skipRecap': True, 'skipCredits': True, 'controllerGlyphs': True, 'nextEpisodePrefetch': True, 'creditsAutoplayCountdownSeconds': 10, 'qualityPolicy': 'same binge group then same addon; no missing advertised resolution/format traits', 'hardwareVerified': False},
    'displaySelection': 'PS5 configured resolution by default; 1080p, 1440p and 2160p overrides',
    'displayRefresh': {'default': 60, 'optional': 120, 'restartRequired': True, 'acceptedRateReadback': True, 'resolutionReducedForRefresh': False, 'hardwareVerified': False},
    'hdrToSdr': {'toneMap': 'luminance extended Reinhard', 'outputResponse': 'BT.1886 ideal black (2.4)', 'gamut': 'BT.2020 to BT.709 with luminance-preserving neutral-axis fitting', 'sourcePeak': 'MaxCLL, mastering display, otherwise 1000 nits', 'exposureGain': 1, 'hardwareVerified': False},
    'playbackEngines': {'default': 'native', 'optional': ['EVO Player 0.13.7', 'VLC 3.0.24'], 'scope': 'integrated optional playback engines', 'hardwareVerified': False},
    'presentationSafety': {'lowRatePacing': 'PTS deadlines at accepted 120 Hz; GPU completion before scheduled swap', 'refreshLattice': '119.88 Hz calibration from ProsperoTube; console validation pending', 'reset': ['pause', 'buffering', 'seek', 'output mode change'], 'textureLifetime': 'GPU fences before overwrite and teardown', 'hardwareVerified': False},
    'videoConversion': 'Native-resolution YUV to RGB10_A2; compatible PQ/BT.2020 sources use experimental 10-bit HDR10 output',
    'torrentRefresh': {'upstreamCommit': 'c8837a9e5f431ddf21b3aedb532f37c6923175d6', 'perFileResume': True, 'containerAwareStartup': True, 'boundedSeekRecovery': True, 'hardwareVerified': False},
    'torrentHub': {'optIn': True, 'magnetAndTorrentFiles': True, 'filePicker': True, 'profileLocalHistory': True, 'cacheGiB': [1, 2, 4, 6], 'numericDhtBootstrap': True, 'trackerWorkers': 2, 'pairedTemporaryWebDrop': True, 'consoleConfirmation': True, 'upstreamCommit': '8e34590582ad89c0f12182289f83c2526bd47c4a', 'hardwareVerified': False},
    'nativeHdr': {
        'default': True,
        'format': 'Bgr10A2Bt2100Pq; Rgb10A2Bt2100Pq only after invalid-format rejection',
        'switching': 'in-place SubmitChangeBufferAttribute2 only; no unregister fallback',
        'packingMatchesAcceptedFormat': True,
        'confirmation': 'VideoOut output status after a successful flip',
        'sdrConversion': 'Auto fallback after successful SDR restore, or explicit SDR setting; legacy choices retained',
        'sourceMasteringMetadataForwarded': False,
        'dynamicMetadataSupported': False,
        'hardwareVerified': False,
    },
}
Path(sys.argv[1]).write_text(json.dumps(info, indent=2) + '\n')
