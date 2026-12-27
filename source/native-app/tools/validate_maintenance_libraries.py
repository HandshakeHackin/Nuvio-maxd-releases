"""Fail closed if a build uses older or unrecorded networking/subtitle libraries."""
from pathlib import Path
import hashlib,json,sys
root=Path(__file__).resolve().parents[1]
pins=json.loads((root/'dependencies.json').read_text())
sdk=Path(sys.argv[1])
maintenance=pins['maintenanceLibraries']
assert hashlib.sha256((root/maintenance['recipe']).read_bytes()).hexdigest()==maintenance['recipeSha256'], 'Maintenance build recipe differs'
for name,digest in maintenance.get('extraRecipeSha256',{}).items():
    assert hashlib.sha256((root/name).read_bytes()).hexdigest()==digest, 'Maintenance sub-recipe differs: '+name
for patch in maintenance.get('libassPatches',[])+maintenance.get('libxml2Patches',[]):
    assert hashlib.sha256((root/patch['path']).read_bytes()).hexdigest()==patch['sha256'], 'Source hardening patch differs'
if rebuild:=maintenance.get('artifactRebuild'):
    receipt_path=root/rebuild['receipt']
    assert hashlib.sha256(receipt_path.read_bytes()).hexdigest()==rebuild['receiptSha256'], 'Rebuild receipt differs'
    receipt=json.loads(receipt_path.read_text())
    assert receipt['source']==maintenance['sources']['ffmpeg'], 'Rebuild source provenance differs'
    assert receipt['independentCleanRebuildsIdentical'] is True
    for name,output in receipt['outputs'].items():
        assert output['sha256']==output['independentCleanBuildSha256']==maintenance['targetFileSha256'][name], 'Rebuild output pin differs'
if cli:=maintenance.get('sdkCliRebuild'):
    file=root/cli['receipt']
    assert hashlib.sha256(file.read_bytes()).hexdigest()==cli['receiptSha256'], 'SDK utility recovery receipt differs'
    record=json.loads(file.read_text())
    assert record['independentCleanBuildsIdentical'] is True
    assert record['deterministicUtilityRecipeSha256']==maintenance['extraRecipeSha256'][record['deterministicUtilityRecipe']]
    for name,output in record['outputs'].items():
        assert output['sha256']==output['independentCleanBuildSha256']==maintenance['targetFileSha256'][name], 'SDK utility rebuild output differs'
for name,digest in maintenance['targetFileSha256'].items():
    assert hashlib.sha256((sdk/name).read_bytes()).hexdigest()==digest, (
        'Maintenance dependency differs: '+name+
        '. Build the pinned overlay with tools/build_maintenance_libraries.sh BASE_SDK WORK_DIRECTORY')
assert hashlib.sha256((root/'third_party/json.hpp').read_bytes()).hexdigest()==pins['json']['sha256'], 'Vendored JSON differs'
assets=dict(pins.get('dependencyRefresh20261113',{}).get('assetSha256',{}))
assets.update(pins.get('dependencyUpgrade20261129',{}).get('assetSha256',{}))
for name,digest in assets.items():
    assert hashlib.sha256((root/name).read_bytes()).hexdigest()==digest, 'Refreshed asset differs: '+name
print('Maintenance libraries verified: '+', '.join(k+' '+v['version'] for k,v in maintenance['sources'].items())+'; JSON '+pins['json']['version'])
