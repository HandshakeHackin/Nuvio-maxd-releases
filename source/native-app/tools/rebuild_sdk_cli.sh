#!/usr/bin/env bash
# Build deterministic SDK-only utilities; preserves every old source/build directory.
set -euo pipefail
[[ ${GITHUB_ACTIONS:-} == true && ${RUNNER_ENVIRONMENT:-} == github-hosted ]]
ROOT=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
W=$(realpath "${1:?Isolated dependency work root required}")
FINAL=$(realpath "${2:?Final private SDK root required}")
export NUVIO_FINAL_SDK="$FINAL"
export PATH="$W/llvm23/bin:$W/host-venv/bin:$PATH"
export LLVM_CONFIG="$W/llvm23/bin/llvm-config"
export PYTHONDONTWRITEBYTECODE=1
python3 - "$ROOT/dependencies.json" "$W" "$FINAL" <<'PY'
import hashlib,json,os,stat,sys,zipfile
from pathlib import Path
pins=json.loads(Path(sys.argv[1]).read_text());work,final=map(Path,sys.argv[2:]);cli={'target/user/homebrew/bin/'+name for name in ['curl','iconv','psl']}
archive_path=work/'downloads'/('ps5-payload-sdk-'+pins['sdk']['version']+'.zip')
assert hashlib.sha256(archive_path.read_bytes()).hexdigest()==pins['sdk']['archiveSha256']
with zipfile.ZipFile(archive_path) as archive:
    prefix=next(n[:-len('bin/prospero-clang')] for n in archive.namelist() if n.endswith('bin/prospero-clang'))
    for entry in archive.infolist():
        if not entry.filename.startswith(prefix) or entry.is_dir():continue
        name=entry.filename[len(prefix):]
        if name.startswith('target/user/homebrew/'):continue
        data=archive.read(entry)
        for sdk in [work/'sdk',final]:
            path=sdk/name
            if stat.S_ISLNK(entry.external_attr>>16):
                assert path.is_symlink() and os.readlink(path)==data.decode(), 'SDK core link differs: '+name
            else: assert path.is_file() and path.read_bytes()==data, 'SDK core file differs: '+name
for name,digest in pins['maintenanceLibraries']['targetFileSha256'].items():
    if name in cli:continue
    assert hashlib.sha256((final/name).read_bytes()).hexdigest()==digest, 'Retained dependency differs: '+name
    codec_input=any(('/include/'+part+'/') in name or name.endswith('/lib/'+part+'.a') for part in ['libavcodec','libavdevice','libavfilter','libavformat','libavutil','libswresample','libswscale','libpostproc'])
    if ('/include/' in name or name.endswith('.a')) and not codec_input:
        assert hashlib.sha256((work/'sdk'/name).read_bytes()).hexdigest()==digest, 'Build input differs: '+name
print('SDK archive contents and all retained application dependencies verified before utility rebuild.')
PY
for pass in first second; do
  python3 - "$ROOT/dependencies.json" "$W" "$pass" <<'PY'
import hashlib,json,shutil,sys,tarfile
from pathlib import Path
pins=json.loads(Path(sys.argv[1]).read_text());work=Path(sys.argv[2]);saved=work/('cli-proof-saved-'+sys.argv[3])
if saved.exists():
    import tempfile
    saved=Path(tempfile.mkdtemp(prefix='cli-proof-saved-'+sys.argv[3]+'-',dir=work))
else:saved.mkdir()
for key in ['libiconv','libpsl','curl']:
    pin=pins['maintenanceLibraries']['sources'][key];file=work/'downloads'/pin['archive']
    assert hashlib.sha256(file.read_bytes()).hexdigest()==pin['sha256']
    with tarfile.open(file) as archive:
        top=Path(archive.next().name).parts[0]
        for path in [work/top,work/('build-'+key),work/('stage-'+key),work/'receipts'/(key+'.done')]:
            if path.exists():shutil.move(str(path),str(saved/path.name))
        archive.extractall(work,filter='data')
PY
  LDFLAGS='-Wl,--build-id=sha1' REFRESH_COMPONENTS=libiconv,libpsl,curl JOBS=4 bash "$ROOT/tools/build_dependency_refresh.sh" "$W"
  python3 - "$ROOT/dependencies.json" "$W" "$pass" <<'PY'
import hashlib,json,os,re,subprocess,sys
from pathlib import Path
pins=json.loads(Path(sys.argv[1]).read_text());work=Path(sys.argv[2]);proof={}
for name in ['curl','iconv','psl']:
    path='target/user/homebrew/bin/'+name;file=work/'sdk'/path
    notes=subprocess.check_output([str(work/'llvm23/bin/llvm-readelf'),'-n',str(file)],text=True)
    identity=re.search(r'Build ID: ([0-9a-f]+)',notes).group(1)
    assert len(identity)==40, 'Linker still uses random UUID build IDs'
    proof[path]={'sha256':hashlib.sha256(file.read_bytes()).hexdigest(),'buildId':identity,'bytes':file.stat().st_size}
for name,digest in pins['maintenanceLibraries']['targetFileSha256'].items():
    if name in proof:continue
    assert hashlib.sha256((Path(os.environ['NUVIO_FINAL_SDK'])/name).read_bytes()).hexdigest()==digest, 'Quarantined app dependency changed: '+name
(work/('cli-proof-'+sys.argv[3]+'.json')).write_text(json.dumps(proof))
print('DETERMINISTIC CLI '+sys.argv[3]+' '+json.dumps(proof),flush=True)
if sys.argv[3]=='second':
    assert json.loads((work/'cli-proof-first.json').read_text())==proof, 'Independent deterministic links differ'
    print('Independent deterministic SDK utility builds are byte-identical; all 765 other pinned files are unchanged.',flush=True)
PY
done
python3 - "$W" "$FINAL" <<'PY'
import json,shutil,sys
from pathlib import Path
work,final=map(Path,sys.argv[1:])
proof=json.loads((work/'cli-proof-second.json').read_text())
for name in proof:
    destination=final/name
    destination.unlink()
    shutil.copy2(work/'sdk'/name,destination)
(final.parent/'sdk-cli-provenance.json').write_text(json.dumps(proof,indent=2)+'\n')
PY
