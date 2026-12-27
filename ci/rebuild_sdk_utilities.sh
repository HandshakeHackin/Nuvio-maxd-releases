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
import os,shutil,struct,subprocess,tempfile
def sections(data,allocated_only=False):
    assert data[:6]==b'\x7fELF\x02\x01'
    off=struct.unpack_from('<Q',data,40)[0]
    size,count,index=struct.unpack_from('<HHH',data,58)
    headers=[struct.unpack_from('<IIQQQQIIQQ',data,off+i*size) for i in range(count)]
    names=data[headers[index][4]:headers[index][4]+headers[index][5]]
    return {names[h[0]:].split(b'\0',1)[0].decode():data[h[4]:h[4]+h[5]] for h in headers if h[1]!=8 and (not allocated_only or h[2]&2)}
proof={}
with tempfile.TemporaryDirectory(prefix='sdk-utility-proof-') as temporary:
    for name in ['curl','iconv','psl']:
        path='target/user/homebrew/bin/'+name
        first,second=prior/path,work/'sdk'/path
        a,b=first.read_bytes(),second.read_bytes()
        alloc_equal=sections(a,True)==sections(b,True)
        left,right=sections(a),sections(b)
        differing=[key for key in sorted(set(left)|set(right)) if left.get(key)!=right.get(key)]
        print('UTILITY SECTION DIFFERENCES '+name+' '+json.dumps({'allocatedSectionsEqual':alloc_equal,'differingSections':differing}),flush=True)
        assert alloc_equal, 'Utility machine code/data changed: '+name
        one,two=Path(temporary)/(name+'-first'),Path(temporary)/(name+'-second')
        shutil.copy2(first,one);shutil.copy2(second,two)
        for file,original in [(one,a),(two,b)]:
            subprocess.run([str(work/'llvm23/bin/llvm-strip'),'--strip-all',str(file)],check=True)
            assert sections(file.read_bytes(),True)==sections(original,True), 'Strip changed allocated data'
        h1=hashlib.sha256(one.read_bytes()).hexdigest();h2=hashlib.sha256(two.read_bytes()).hexdigest()
        assert h1==h2, 'Normalized utility still differs: '+name
        proof[path]={'firstCleanBuild':hashlib.sha256(a).hexdigest(),'independentCleanBuild':hashlib.sha256(b).hexdigest(),'allocatedSectionsIdentical':True,'differingSections':differing,'normalizedSha256':h1,'independentNormalizedSha256':h2}
for name,digest in pins['maintenanceLibraries']['targetFileSha256'].items():
    if name in proof:continue
    assert hashlib.sha256((prior/name).read_bytes()).hexdigest()==digest, 'Original quarantined application dependency changed: '+name
print('INDEPENDENT UTILITY REBUILD '+json.dumps(proof),flush=True)
PY
