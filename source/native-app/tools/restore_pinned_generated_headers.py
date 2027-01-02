#!/usr/bin/env python3
"""Recover build-year-only OpenSSL metadata if and only if whole-file pins match."""
import hashlib,json,os,sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
expected=json.loads((root/'dependencies.json').read_text())['maintenanceLibraries']['targetFileSha256']
cli={'target/user/homebrew/bin/'+n for n in ('curl','iconv','psl')}
backup=Path(os.environ['RUNNER_TEMP'])/('nuvio-generated-header-backup-'+os.environ['GITHUB_RUN_ID'])
directories=sys.argv[1:]
for index,directory in enumerate(directories):
    sdk=Path(directory)
    if not sdk.exists():continue
    recovered=0
    for name,digest in expected.items():
        if name in cli:continue
        # The base SDK retains its original FFmpeg; validate only the shared
        # generated headers there. Validate every retained file in the final SDK.
        if index<len(directories)-1 and not name.startswith("target/user/homebrew/include/openssl/"):continue
        path=sdk/name
        raw=path.read_bytes()
        if hashlib.sha256(raw).hexdigest()==digest:continue
        assert name.startswith('target/user/homebrew/include/openssl/') and name.endswith('.h'), 'Unexpected dependency mismatch: '+name
        candidate=b''.join(line.replace(b'2027',b'2026') if b'Copyright' in line else line for line in raw.splitlines(keepends=True))
        assert hashlib.sha256(candidate).hexdigest()==digest, 'Generated header cannot be restored to its exact pin: '+name
        saved=backup/str(index)/name;saved.parent.mkdir(parents=True,exist_ok=True)
        assert not saved.exists(), 'Preserve previous recovery backups'
        saved.write_bytes(raw)
        path.unlink();path.write_bytes(candidate)
        assert hashlib.sha256(path.read_bytes()).hexdigest()==digest
        recovered+=1
    scope='all retained final SDK files' if index==len(directories)-1 else 'base SDK generated OpenSSL headers'
    print('SDK '+str(index)+': restored '+str(recovered)+' generated headers; '+scope+' match their original SHA-256 pins')
