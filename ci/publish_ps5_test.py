"""Publish only verified test artifacts to the delivery branch; never create a release."""
import hashlib,json,os,re,shutil,subprocess,time,urllib.request
from pathlib import Path
repo='HandshakeHackin/Nuvio-maxd-releases'
source=os.environ['EXPECTED_SOURCE']
assert re.fullmatch('[0-9a-f]{40}',source)
def gh(*args):return subprocess.check_output(['gh',*args],text=True)
required={'Native Nuvio Max\'d checks','Issue adapter and keyboard checks','Isolated PS5 build recovery','Download library metadata regression'}
# Stop only unfinished checks for this task's known superseded source commits.
# Completed runs, artifacts, historical branches and the failed Cloud workspace are retained.
superseded={'31cc7b3543638c891dde90684895dd5bc67c2b3c','9c71b88ec4060a4acef02057e4a231397bd9831b','ad0eae71887864495d5e118ed125f1514fbcf787'}
for old in superseded:
    previous=json.loads(gh('api',f'repos/{repo}/actions/runs?head_sha={old}&event=push&per_page=100'))['workflow_runs']
    for run in previous:
        if run['head_sha']==old and run['head_branch']=='builds/v1.0.1.16' and run['name'] in required and run['status']!='completed':
            subprocess.run(['gh','run','cancel',str(run['id']),'--repo',repo],check=False)
deadline=time.monotonic()+85*60
while True:
    runs=json.loads(gh('api',f'repos/{repo}/actions/runs?head_sha={source}&event=push&per_page=100'))['workflow_runs']
    chosen={}
    for run in sorted(runs,key=lambda r:r['id'],reverse=True):
        if run['head_sha']==source and run['name'] in required and run['name'] not in chosen:chosen[run['name']]=run
    print('Verification gates: '+json.dumps({k:{'id':v['id'],'status':v['status'],'conclusion':v['conclusion']} for k,v in chosen.items()}),flush=True)
    if len(chosen)==len(required) and all(v['status']=='completed' and v['conclusion']=='success' for v in chosen.values()):break
    if any(v['status']=='completed' and v['conclusion'] in ['failure','cancelled','timed_out','action_required'] for v in chosen.values()):raise SystemExit('A required check failed; test publication stopped.')
    if time.monotonic()>deadline:raise SystemExit('Checks remain pending; no artifacts were published.')
    time.sleep(30)
native=chosen['Isolated PS5 build recovery']
out=Path(os.environ['RUNNER_TEMP'])/'verified-ps5-artifact'
subprocess.run(['gh','run','download',str(native['id']),'--repo',repo,'--name','NuvioMaxd-1.0.1.16-unconfirmed-PS5-test','--dir',str(out)],check=True)
names={'PPSA99288.zip','PPSA99288.ffpfsc','NuvioMaxd-1.0.1.16-source.tar.gz','verification.json','SHA256SUMS'}
assert {p.name for p in out.iterdir()}==names and all(p.is_file() and not p.is_symlink() for p in out.iterdir())
def digest(path):
    with path.open('rb') as stream:return hashlib.file_digest(stream,'sha256').hexdigest()
expected={}
for line in (out/'SHA256SUMS').read_text().splitlines():
    value,name=line.split('  ',1)
    assert name in names-{'SHA256SUMS'} and re.fullmatch('[0-9a-f]{64}',value)
    assert name not in expected;expected[name]=value
assert set(expected)==names-{'SHA256SUMS'}
for name,value in expected.items():assert digest(out/name)==value
report=json.loads((out/'verification.json').read_text())
assert report['sourceCommit']==source and report['version']=='1.0.1.16-native' and report['hardwareVerified'] is False
for field in ['testBuild','nativeSelfVerified','nativeImageDeepExtractionMatches','matchingSourceArchiveVerified','zipFilesMatchImage']:assert report[field] is True
for file in out.iterdir():assert file.stat().st_size<100*1024*1024, 'Artifact exceeds GitHub Git-file limit; retain the Actions artifact instead.'
folder=Path('test-builds')/('issues36-37-'+source[:7])
assert not folder.exists(), 'Published artifacts already exist; never overwrite them.'
folder.mkdir(parents=True)
for name in names:shutil.copy2(out/name,folder/name)
(folder/'CI_VERIFICATION.json').write_text(json.dumps({'sourceCommit':source,'checks':{k:{'runId':v['id'],'headSha':v['head_sha'],'conclusion':v['conclusion'],'url':v['html_url']} for k,v in chosen.items()}},indent=2)+'\n')
(folder/'README.md').write_text("# Nuvio Max'd 1.0.1.16 — unconfirmed keyboard/storage test\n\n"+
    "Search adds a blinking typing caret, trailing-space visibility, long-query scrolling and RTL placement. Reduced motion keeps it steady. Possible #37 follow-up fix: correct privileged/non-privileged free-block accounting and distinguish unavailable capacity from full storage. Existing saved files, quotas and the 256 MiB reserve remain.\n\n"+
    "Close Max'd and install PPSA99288.zip, or use the matching FFPFSC. Keep saved data. Try Search with spaces, a long title and your normal language, then retry a direct-file download. If #37 still fails, send firmware, installation type and the [downloads] storage_query/storage_check line with private details removed.\n\n"+
    "This unsigned test has no physical PS5 confirmation. SHA256SUMS, verification.json and CI_VERIFICATION.json record package and host checks. Matching source commit: "+source+".\n")
readme=Path('README.md')
if readme.is_file():
    text=readme.read_text().replace('## Test candidate: 1.0.1.16','## Test build: 1.0.1.16')
    link=f'https://raw.githubusercontent.com/{repo}/refs/heads/builds/v1.0.1.16/{folder.as_posix()}/PPSA99288.zip'
    text=text.replace('Native package verification is pending. This is an unconfirmed test candidate.',
                      '[Download the test ZIP]('+link+'). Host checks and native packaging passed; PS5 confirmation remains pending.')
    readme.write_text(text)
subprocess.run(['git','config','user.name','github-actions[bot]'],check=True)
subprocess.run(['git','config','user.email','41898282+github-actions[bot]@users.noreply.github.com'],check=True)
subprocess.run(['git','add','--sparse','-f','--',str(folder)],check=True)
if readme.is_file():subprocess.run(['git','add','--','README.md'],check=True)
subprocess.run(['git','commit','-m','Deliver verified unconfirmed PS5 test build 1.0.1.16 from '+source[:7]],check=True)
subprocess.run(['git','push','origin','HEAD:refs/heads/builds/v1.0.1.16'],check=True)
published=subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip()
links={}
for name in ['PPSA99288.zip','PPSA99288.ffpfsc','NuvioMaxd-1.0.1.16-source.tar.gz']:
    url=f'https://raw.githubusercontent.com/{repo}/{published}/{folder.as_posix()}/{name}'
    for attempt in range(6):
        try:
            checksum=hashlib.sha256()
            with urllib.request.urlopen(url,timeout=120) as response:
                while block:=response.read(1024*1024):checksum.update(block)
            assert checksum.hexdigest()==expected[name], 'Published bytes differ'
            break
        except Exception:
            if attempt==5:raise
            time.sleep(5)
    links[name]={'url':url,'sha256':expected[name]}
print('PUBLIC TEST BUILD '+json.dumps({'artifactCommit':published,'sourceCommit':source,'files':links}),flush=True)
