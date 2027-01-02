"""Verify an unsigned PS5 test ZIP, native image and exact matching source archive.
Host CI and physical-console results are separate evidence; this tool claims neither.
"""
import hashlib, io, json, os, re, struct, subprocess, sys, tarfile, tempfile, zipfile
from pathlib import Path, PurePosixPath
from validate_display_metadata import validate_display_metadata

dist, commit = Path(sys.argv[1]), sys.argv[2]
root = Path(__file__).resolve().parents[1]
repo = Path(subprocess.check_output(['git','-C',str(root),'rev-parse','--show-toplevel'],text=True).strip())
assert subprocess.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==commit
assert not subprocess.check_output(['git','-C',str(repo),'status','--porcelain'],text=True).strip()
app, image = dist/'PPSA99288', dist/'PPSA99288.ffpfsc'
def sha(path):
    with path.open('rb') as stream: return hashlib.file_digest(stream,'sha256').hexdigest()
def inventory(folder):
    result={}
    for path in folder.rglob('*'):
        assert not path.is_symlink(), 'Symlink in app'
        if path.is_file(): result[path.relative_to(folder).as_posix()]=sha(path)
    return result
mkpfs=os.environ['MKPFS']
check=subprocess.check_output([mkpfs,'verify',str(image)],text=True)
assert re.search(r'Errors:\s+0',check) and re.search(r'Warnings:\s+0',check)
assert 'PFSC' in check
expected=inventory(app)
with tempfile.TemporaryDirectory(prefix='nuvio-test-image-') as directory:
    extracted=Path(directory)/'app'
    subprocess.run([mkpfs,'unpack','--deep','--no-progress',str(image),str(extracted)],check=True,capture_output=True)
    assert inventory(extracted)==expected, 'Native image bytes differ'
    info=json.loads((extracted/'build-info.json').read_text())
    param=json.loads((extracted/'sce_sys/param.json').read_text())
    validate_display_metadata(param)
    assert param['contentVersion']=='07.001.021' and param['titleId']=='PPSA99288'
    assert info['version']=='1.0.1.21-native' and info['sourceCommit']==commit and info['sourceDirty'] is False
    assert info['appStorageCapacity']['importBinding']=='checked-plt-jump-slots' and info['appStorageCapacity']['eagerGlobalDataSlots'] is False
    assert info['usenet']['standalone'] is True and info['usenet']['profileLocalCredentials'] is True
    assert info['usenet']['credentialSync'] is False and info['usenet']['diskPreallocation'] is False
    assert info['usenet']['cacheBytes']==33554432 and info['usenet']['hardwareVerified'] is False
    assert info['hardwareVerified'] is False and info['verifiedFirmwares']==[]
    assert param['downloadDataSize']==512
    storage=info['appStorageCapacity']
    assert storage['issue']==37 and storage['readOnly'] and storage['unknownFailsClosed']
    assert storage['method']=='sceAppContentDownloadDataGetAvailableSpaceKb'
    assert storage['systemModuleLoader']=='sceSysmoduleLoadModule' and storage['systemModuleId']==0xb4
    assert storage['postLoadRescan'] is False and storage['moduleScans']==0 and storage['maxModuleHandles']==0
    assert storage['runtimeSymbolLookup'] is False and storage['importNullGuard']
    assert storage['systemReadinessCheck']=='sceSysmoduleIsLoaded'
    assert set(storage['normalImports'])=={'sceAppContentInitialize','sceAppContentDownloadDataGetAvailableSpaceKb'}
    assert storage['systemLoadAttempts']==1 and storage['legacyPathAttempts']==0
    assert storage['declaredMiB']==512
    reservation=info['downloadReservation']
    assert reservation['issue']==38 and reservation['defaultMiB']==512
    assert reservation['automaticResize'] is False and reservation['profileQuotaAllocatesStorage'] is False
    position=info['subtitlePosition']
    assert position['issue']==40 and position['perProfile'] and position['live']
    assert position['defaultIndex']==2 and position['options']==5 and position['safeInsetPixels1080']==24
    assert set(position['engines'])=={'native','evo','vlc'} and position['hardwareVerified'] is False
    assert json.loads((repo/'sce_sys/param.json').read_text())['downloadDataSize']==512
    assert storage['onScreen'] and storage['persistedPerProfile'] and storage['diagnosticSchema']=='DLS1'
    assert storage['automaticResize'] is False and storage['hardwareVerified'] is False
    pins=json.loads((root/'dependencies.json').read_text())
    assert info['dependencies']==pins
    assert sha(extracted/'sce_module/libc.prx')==pins['boilerplate']['runtimeSha256']
    data=(extracted/'eboot.bin').read_bytes()
    assert struct.unpack_from('<I',data)[0]==0x1D3D154F
    elf=data[:65536].find(b'\x7fELF')
    assert elf>=0 and data[elf+4:elf+6]==b'\x02\x01'
    assert struct.unpack_from('<HH',data,elf+16)==(0xFE10,62) and struct.unpack_from('<Q',data,elf+24)[0]
    for name in ['nuvio-updater.elf','nuvio-usb-reader.elf','nuvio-usb-cache.elf']:
        data=(extracted/name).read_bytes()
        assert data[:6]==b'\x7fELF\x02\x01' and struct.unpack_from('<H',data,18)[0]==62
    assert not any(PurePosixPath(name).name in ['account.json','settings.json','connected-services.json'] or name.endswith('.part') for name in expected)
    for name,digest in pins['subtitleStack']['newFonts'].items(): assert expected['fonts/'+name]==digest
    for name,source in [('providers/applications.json',os.environ['NUVIO_PROVIDER_APPLICATIONS']),('tracker-applications.json',os.environ['NUVIO_TRACKER_APPLICATIONS'])]:
        # Validators may normalize registrations; compare parsed objects, never print values.
        assert json.loads((extracted/name).read_text())==json.loads(Path(source).read_text())
    for k in ['downloadQueue','downloadRecovery','offlineSubtitles','keyboardPreferences','simklResumeFix','trailers']: assert k in info
    assert info['keyboardCaret']['issue']==36 and info['keyboardCaret']['rtlMapping'] and info['keyboardCaret']['reducedMotionSteady']
    assert info['storageCapacityFix']['issue']==37 and info['storageCapacityFix']['unknownIsNotFull'] and info['storageCapacityFix']['privilegedFreeBlocks']
    assert info['downloadLibraryFix']['issue']==37 and info['downloadLibraryFix']['nativeImport']=='_fstat'
    assert info['downloadLibraryFix']['corruptIndexPreserved'] and info['downloadLibraryFix']['hardwareVerified'] is False
    assert info['keyboardPreferences']['issue']==36 and info['simklResumeFix']['issue']==34
    assert info['trailers']['officialPhoneQrFallback'] and not info['trailers']['universalYouTubePlayback']
    manifest=json.loads((extracted/'release-manifest.json').read_text())
    assert manifest['sourceCommit']==commit and manifest['version']==info['version'] and manifest['titleId']=='PPSA99288'
    assert manifest['project']=='HandshakeHackin/Nuvio-maxd-releases'
    records={r['path']:r for r in manifest['files']}
    assert len(records)==len(manifest['files'])
    assert set(records)==set(expected)-{'release-manifest.json','release-manifest.sig'}
    for name,r in records.items():
        assert expected[name]==r['sha256'] and (extracted/name).stat().st_size==r['size']
    signed=info['buildIntegrity']['signedRelease']
    if signed:
        subprocess.run([sys.executable,str(root/'tools/create_release_manifest.py'),str(extracted),'--verify'],check=True)
    else: assert not (extracted/'release-manifest.sig').exists()

source=dist/'NuvioMaxd-1.0.1.21-source.tar.gz'
with tarfile.open(source) as archive:
    members=archive.getmembers()
    assert len({m.name for m in members})==len(members), 'Duplicate source archive entry'
    for member in members:
        path=PurePosixPath(member.name)
        assert not path.is_absolute() and '..' not in path.parts and path.parts[0]=='NuvioMaxd-1.0.1.21-source'
        assert member.isfile() or member.isdir(), 'Source links are not supported'
    archived={m.name.split('/',1)[1]:archive.extractfile(m).read() for m in members if m.isfile()}
    receipt=json.loads(archived.pop('source-archive.json'))
    assert receipt['sourceCommit']==commit and receipt['version']=='1.0.1.21'
    assert {name:hashlib.sha256(data).hexdigest() for name,data in archived.items()}==receipt['fileSha256']
    paths=['source/README.md','source/native-app','source/ps5/account-config.json','source/ps5/GITHUB.md','source/.github/workflows/native-checks.yml']
    original=subprocess.check_output(['git','-C',str(repo),'archive','--format=tar',commit,*paths])
    with tarfile.open(fileobj=io.BytesIO(original)) as git_archive:
        git_files={m.name.removeprefix('source/'):git_archive.extractfile(m).read() for m in git_archive if m.isfile()}
    assert {name:data for name,data in archived.items() if not name.startswith('vendor-sources/')}==git_files, 'Source archive differs from Git'
    provenance=json.loads((root/'third_party/vlc/UPSTREAM.json').read_text())
    for pin in [provenance]+[provenance[k] for k in ['libdvbpsi','libebml','libmatroska','utf8cpp'] if k in provenance]:
        name='vendor-sources/'+pin['sourceUrl'].rsplit('/',1)[1]
        assert hashlib.sha256(archived[name]).hexdigest()==pin['sourceSha256']
native_build=Path(os.environ['BUILD_DIR'])/'app'
binding=json.loads((native_build/'app-storage-imports.json').read_text())
assert binding['pieSha256']==sha(native_build/'pie.elf')
assert binding['stubSha256']==sha(native_build/'stubs/libSceAppContent.so')
assert set(binding['normalImports'])=={'sceAppContentInitialize','sceAppContentDownloadDataGetAvailableSpaceKb'}
assert binding['pltSlotsVerified'] is True and binding['eagerGlobalDataSlots'] is False
assert binding['gotSlotsVerified'] is True and binding['runtimeLookupImports'] is False
report={'sourceCommit':commit,'version':info['version'],'testBuild':True,'signedRelease':signed,'hardwareVerified':False,
        'hostTestsClaimedByThisVerifier':False,'nativeAppContentImportsVerified':True,'nativeAppContentPltImportsVerified':True,'usenetMetadataVerified':True,'nativeSelfVerified':True,'nativeImageDeepExtractionMatches':True,
        'imageSha256':sha(image),'imageBytes':image.stat().st_size,'sourceArchiveSha256':sha(source),
        'matchingSourceArchiveVerified':True,'fileSha256':expected}
report_path=dist/'verification.json'
report_path.write_text(json.dumps(report,indent=2)+'\n')
subprocess.run([sys.executable,str(root/'tools/verify_zip.py'),str(dist/'PPSA99288.zip'),str(report_path)],check=True)
names=['PPSA99288.zip','PPSA99288.ffpfsc',source.name,'verification.json']
(dist/'SHA256SUMS').write_text(''.join(sha(dist/name)+'  '+name+'\n' for name in names))
print((dist/'SHA256SUMS').read_text(),end='')
print('Verified complete native SELF, ZIP/image byte equivalence, pinned runtime and exact matching source; console testing remains pending.')
