#!/usr/bin/env bash
# Verify deterministic link metadata in independent clean object/source trees.
set -euo pipefail
[[ ${GITHUB_ACTIONS:-} == true && ${RUNNER_ENVIRONMENT:-} == github-hosted ]]
ROOT=$GITHUB_WORKSPACE/source/native-app
W=/workspace/nuvio-upgrade-toolchain
export PATH="$W/llvm23/bin:$W/host-venv/bin:$PATH"
export LLVM_CONFIG="$W/llvm23/bin/llvm-config"
export PYTHONDONTWRITEBYTECODE=1
for pass in first second; do
  python3 - "$ROOT/dependencies.json" "$W" "$pass" <<'PY'
import hashlib,json,shutil,sys,tarfile
from pathlib import Path
pins=json.loads(Path(sys.argv[1]).read_text());work=Path(sys.argv[2]);saved=work/('cli-proof-saved-'+sys.argv[3])
saved.mkdir()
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
import hashlib,json,re,subprocess,sys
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
    assert hashlib.sha256((Path('/workspace/nuvio-1.0.1.5-toolchain/sdk')/name).read_bytes()).hexdigest()==digest, 'Quarantined app dependency changed: '+name
(work/('cli-proof-'+sys.argv[3]+'.json')).write_text(json.dumps(proof))
print('DETERMINISTIC CLI '+sys.argv[3]+' '+json.dumps(proof),flush=True)
if sys.argv[3]=='second':
    assert json.loads((work/'cli-proof-first.json').read_text())==proof, 'Independent deterministic links differ'
    print('Independent deterministic SDK utility builds are byte-identical; all 765 other pinned files are unchanged.',flush=True)
PY
done
