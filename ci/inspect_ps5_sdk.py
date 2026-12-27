"""Inspect quarantined SDK provenance; do not build or package the app."""
import hashlib,io,json,os,re,stat,subprocess,urllib.request,zipfile
from pathlib import Path
work=Path('/workspace/nuvio-upgrade-toolchain')
sdk=Path('/workspace/nuvio-1.0.1.5-toolchain/sdk')
llvm=work/'llvm23/bin/llvm-readelf'
def sha(data):return hashlib.sha256(data).hexdigest()
def comments(path):
    p=subprocess.run([str(llvm),'-p','.comment',str(path)],capture_output=True,text=True)
    return sorted(set(line.strip() for line in p.stdout.splitlines() if 'clang version' in line))
with zipfile.ZipFile(work/'downloads/ps5-payload-sdk-0.45.zip') as archive:
    prefix=next(n[:-len('bin/prospero-clang')] for n in archive.namelist() if n.endswith('bin/prospero-clang'))
    core={}
    for entry in archive.infolist():
        if not entry.filename.startswith(prefix+'target/lib/') or entry.is_dir():continue
        name=entry.filename[len(prefix):]
        if entry.filename.endswith(('.a','.o','.so')):
            raw=archive.read(entry)
            path=sdk/name
            if stat.S_ISLNK(entry.external_attr>>16):
                core[name]={'symlink':raw.decode(),'matches':path.is_symlink() and os.readlink(path)==raw.decode()}
            else: core[name]={'archive':sha(raw),'sdk':sha(path.read_bytes()),'bytes':len(raw),'matches':sha(raw)==sha(path.read_bytes())}
    print('SDK CORE ARCHIVE COMPARISON '+json.dumps(core),flush=True)
    assert all(v['matches'] for v in core.values()), 'Core SDK was modified'
for path in list((sdk/'target/lib').glob('*.a'))+list((sdk/'target/lib').glob('*.o')):
    print('SDK CORE COMPILER '+path.name+' '+json.dumps(comments(path)),flush=True)
for name in ['curl','iconv','psl']:
    path=sdk/'target/user/homebrew/bin'/name
    print('CLI '+name+' '+sha(path.read_bytes())+' '+json.dumps(comments(path)),flush=True)
url='https://raw.githubusercontent.com/HandshakeHackin/Nuvio-maxd-releases/d1cf39c0df96e6305d499b3271a882b4f2a23fa1/test-builds/downloads-b9875ef/PPSA99288.zip'
with urllib.request.urlopen(url,timeout=120) as response: raw=response.read()
assert sha(raw)=='f01929afb0c0187a9adefe7efca5d9d4a2c1e52f7e522ceef41ec86aa520085f'
with zipfile.ZipFile(io.BytesIO(raw)) as archive:
    for name in ['nuvio-updater.elf','nuvio-usb-reader.elf','nuvio-usb-cache.elf']:
        path=Path('/tmp')/('previous-'+name)
        path.write_bytes(archive.read('PPSA99288/'+name))
        print('PREVIOUS SDK HELPER COMPILER '+name+' '+json.dumps(comments(path)),flush=True)
        path.unlink()
print('Inspection only: no app build, pin changes, releases or store writes.')
