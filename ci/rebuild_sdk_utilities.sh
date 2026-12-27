#!/usr/bin/env bash
# Independent clean object/source directories on a new hosted runner.
set -euo pipefail
[[ ${GITHUB_ACTIONS:-} == true && ${RUNNER_ENVIRONMENT:-} == github-hosted ]]
ROOT=$GITHUB_WORKSPACE/source/native-app
W=/workspace/nuvio-upgrade-toolchain
export PATH="$W/llvm23/bin:$W/host-venv/bin:$PATH"
export LLVM_CONFIG="$W/llvm23/bin/llvm-config"
export PYTHONDONTWRITEBYTECODE=1
python3 - "$ROOT/dependencies.json" "$W" <<'PY'
import hashlib,json,sys,tarfile
from pathlib import Path
pins=json.loads(Path(sys.argv[1]).read_text());work=Path(sys.argv[2])
for key in ['libiconv','libpsl','curl']:
    pin=pins['maintenanceLibraries']['sources'][key]
    file=work/'downloads'/pin['archive']
    assert hashlib.sha256(file.read_bytes()).hexdigest()==pin['sha256']
    with tarfile.open(file) as archive: archive.extractall(work,filter='data')
PY
REFRESH_COMPONENTS=libiconv,libpsl,curl JOBS=4 bash "$ROOT/tools/build_dependency_refresh.sh" "$W"
python3 - "$ROOT/dependencies.json" "$W" <<'PY'
import hashlib,json,sys
from pathlib import Path
pins=json.loads(Path(sys.argv[1]).read_text());work=Path(sys.argv[2])
prior=Path('/workspace/nuvio-1.0.1.5-toolchain/sdk')
proof={}
for name in ['curl','iconv','psl']:
    path='target/user/homebrew/bin/'+name
    a=hashlib.sha256((prior/path).read_bytes()).hexdigest()
    b=hashlib.sha256((work/'sdk'/path).read_bytes()).hexdigest()
    proof[path]={'firstCleanBuild':a,'independentCleanBuild':b,'identical':a==b}
    assert a==b, 'Standalone utility rebuild is nondeterministic: '+name
for name,digest in pins['maintenanceLibraries']['targetFileSha256'].items():
    if name in proof:continue
    assert hashlib.sha256((prior/name).read_bytes()).hexdigest()==digest, 'Original quarantined application dependency changed: '+name
print('INDEPENDENT UTILITY REBUILD '+json.dumps(proof),flush=True)
PY
