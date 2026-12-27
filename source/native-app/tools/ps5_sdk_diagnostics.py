"""Public build diagnostics only; never reads app registrations or user data."""
import hashlib,json,subprocess,sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sdk,work,out=map(Path,sys.argv[1:4])
pins=json.loads((root/'dependencies.json').read_text())
records=[]
for name,expected in pins['maintenanceLibraries']['targetFileSha256'].items():
    path=sdk/name
    actual=hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None
    if actual!=expected: records.append({'path':name,'expected':expected,'actual':actual,'bytes':path.stat().st_size if path.exists() else None})
out.mkdir(parents=True,exist_ok=True)
report={'pinnedFiles':len(pins['maintenanceLibraries']['targetFileSha256']),'matches':len(pins['maintenanceLibraries']['targetFileSha256'])-len(records),'differences':records}
(out/'sdk-differences.json').write_text(json.dumps(report,indent=2)+'\n')
print('SDK comparison: '+json.dumps(report),flush=True)
for command in [[str(work/'llvm23/bin/llvm-config'),'--version'],['cmake','--version'],['autoconf','--version'],['meson','--version']]:
    result=subprocess.run(command,capture_output=True,text=True)
    print('HOST TOOL '+command[0]+': '+result.stdout.split('\n')[0],flush=True)
for name in ['lib/libcrypto.a','lib/libcurl.a','lib/libavcodec.a','bin/curl']:
    file=sdk/'target/user/homebrew'/name
    if not file.is_file():continue
    result=subprocess.run([str(work/'llvm23/bin/llvm-readelf'),'-p','.comment',str(file)],capture_output=True,text=True)
    print('COMPILER '+name+': '+json.dumps(sorted(set(line.strip() for line in result.stdout.splitlines() if 'clang version' in line))[:4]),flush=True)
for name in ['lib/libass.la','bin/curl-config','lib/pkgconfig/libcurl.pc','lib/pkgconfig/fontconfig.pc']:
    file=sdk/'target/user/homebrew'/name
    if file.is_file(): print('PUBLIC SDK CONFIG '+name+': '+json.dumps(file.read_text()[:4000]),flush=True)
