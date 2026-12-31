"""Publish only verified test artifacts to the delivery branch; never create a release."""
import hashlib,json,os,re,shutil,subprocess,time,urllib.request
from pathlib import Path
repo='HandshakeHackin/Nuvio-maxd-releases'
source=os.environ['EXPECTED_SOURCE']
native_workflow=os.environ['NATIVE_WORKFLOW_COMMIT']
assert re.fullmatch('[0-9a-f]{40}',source) and re.fullmatch('[0-9a-f]{40}',native_workflow)
def gh(*args):return subprocess.check_output(['gh',*args],text=True)
required={'Native Nuvio Max\'d checks','Issue adapter and keyboard checks','Isolated PS5 build recovery','Download library metadata regression'}
deadline=time.monotonic()+85*60
while True:
    runs=json.loads(gh('api',f'repos/{repo}/actions/runs?head_sha={source}&event=push&per_page=100'))['workflow_runs']
    chosen={}
    for run in sorted(runs,key=lambda r:r['id'],reverse=True):
        if run['head_sha']==source and run['name'] in required and run['name'] not in chosen:chosen[run['name']]=run
    # The controlled native workflow checks out the exact frozen source and
    # verifies it in the package/source receipt. Its GitHub head is the immutable
    # workflow controller, recorded separately rather than pretending it is source.
    native_runs=json.loads(gh('api',f'repos/{repo}/actions/runs?head_sha={native_workflow}&event=push&per_page=100'))['workflow_runs']
    candidates=[r for r in native_runs if r['head_sha']==native_workflow and r['event']=='push'
                and r['head_branch']=='builds/v1.0.1.19' and r['name']=='Isolated PS5 build recovery'
                and r['path']=='.github/workflows/ps5-build-recovery.yml']
    chosen.pop('Isolated PS5 build recovery',None)
    if candidates:chosen['Isolated PS5 build recovery']=max(candidates,key=lambda r:r['id'])
    print('Verification gates: '+json.dumps({k:{'id':v['id'],'status':v['status'],'conclusion':v['conclusion']} for k,v in chosen.items()}),flush=True)
    if len(chosen)==len(required) and all(v['status']=='completed' and v['conclusion']=='success' for v in chosen.values()):break
    if any(v['status']=='completed' and v['conclusion'] in ['failure','cancelled','timed_out','action_required'] for v in chosen.values()):raise SystemExit('A required check failed; test publication stopped.')
    if time.monotonic()>deadline:raise SystemExit('Checks remain pending; no artifacts were published.')
    time.sleep(30)
native=chosen['Isolated PS5 build recovery']
out=Path(os.environ['RUNNER_TEMP'])/'verified-ps5-artifact'
subprocess.run(['gh','run','download',str(native['id']),'--repo',repo,'--name','NuvioMaxd-1.0.1.19-unconfirmed-PS5-test','--dir',str(out)],check=True)
names={'PPSA99288.zip','PPSA99288.ffpfsc','NuvioMaxd-1.0.1.19-source.tar.gz','verification.json','SHA256SUMS'}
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
assert report['sourceCommit']==source and report['version']=='1.0.1.19-native' and report['hardwareVerified'] is False
for field in ['testBuild','nativeAppContentImportsVerified','nativeSelfVerified','nativeImageDeepExtractionMatches','matchingSourceArchiveVerified','zipFilesMatchImage']:assert report[field] is True
for file in out.iterdir():assert file.stat().st_size<100*1024*1024, 'Artifact exceeds GitHub Git-file limit; retain the Actions artifact instead.'
folder=Path('test-builds')/('issue37-native-imports-'+source[:7])
assert not folder.exists(), 'Published artifacts already exist; never overwrite them.'
folder.mkdir(parents=True)
for name in names:shutil.copy2(out/name,folder/name)
(folder/'CI_VERIFICATION.json').write_text(json.dumps({'sourceCommit':source,'nativeWorkflowCommit':native_workflow,'checks':{k:{'runId':v['id'],'headSha':v['head_sha'],'sourceCommit':source,'sourceBinding':'verified-native-package-and-exact-source-archive' if k=='Isolated PS5 build recovery' else 'workflow-head','conclusion':v['conclusion'],'url':v['html_url']} for k,v in chosen.items()}},indent=2)+'\n')
(folder/'README.md').write_text("# Nuvio Max'd 1.0.1.19 — unconfirmed download-storage test\n\n"+
    "Possible #37 fix for DLS1/app-symbol/00000000/e78: use checked native imports for the read-only AppContent storage query. Unknown capacity stops safely; the 256 MiB reserve, profile quota and private atomic files remain. No automatic resizing or deletion of saved data.\n\n"+
    "Close Max'd, install this ZIP or matching FFPFSC, and keep saved data. Try a small direct-file download first, then restart/offline playback. If it fails, open Downloads > failed item > Diagnostic summary and send a screenshot with firmware/install format. No log.txt needed.\n\n"+
    "The manifest requests 16 GiB of private storage; console-wide free space and a 100 GB profile limit do not measure that area.\n\n"+
    "This unsigned test has no physical PS5 confirmation. SHA256SUMS, verification.json and CI_VERIFICATION.json record package and host checks. Matching source commit: "+source+".\n")
readme=Path('README.md')
if readme.is_file():
    text=readme.read_text().replace('## Test candidate: 1.0.1.19','## Test build: 1.0.1.19')
    link=f'https://raw.githubusercontent.com/{repo}/refs/heads/builds/v1.0.1.19/{folder.as_posix()}/PPSA99288.zip'
    text=text.replace('Native package verification is pending. This is an unconfirmed test candidate.',
                      '[Download the test ZIP]('+link+'). Host checks and native packaging passed; PS5 confirmation remains pending.')
    readme.write_text(text)
subprocess.run(['git','config','user.name','github-actions[bot]'],check=True)
subprocess.run(['git','config','user.email','41898282+github-actions[bot]@users.noreply.github.com'],check=True)
subprocess.run(['git','add','--sparse','-f','--',str(folder)],check=True)
if readme.is_file():subprocess.run(['git','add','--','README.md'],check=True)
subprocess.run(['git','commit','-m','Deliver verified unconfirmed PS5 test build 1.0.1.19 from '+source[:7]],check=True)
subprocess.run(['git','push','origin','HEAD:refs/heads/builds/v1.0.1.19'],check=True)
published=subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip()
links={}
for name in ['PPSA99288.zip','PPSA99288.ffpfsc','NuvioMaxd-1.0.1.19-source.tar.gz']:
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

# Post the authorized test request only after all gates and public-byte checks.
issue=json.loads(gh('api',f'repos/{repo}/issues/37'))
if issue['state']=='open':
    marker='<!-- nuvio-test-1.0.1.19-'+source+' -->'
    pages=json.loads(gh('api','--paginate','--slurp',f'repos/{repo}/issues/37/comments?per_page=100'))
    prior=next((c for page in pages for c in page if marker in c.get('body','')),None)
    if prior:
        comment=prior
    else:
        body=("Please try **1.0.1.19**: [ZIP]("+links['PPSA99288.zip']['url']+") · [FFPFSC]("+links['PPSA99288.ffpfsc']['url']+").\n\n"+
              "Unconfirmed fix for the storage API lookup error. Keep saved data and retry a small download. If it still fails, send the updated **Diagnostic summary** screenshot.\n\n"+marker)
        request=Path(os.environ['RUNNER_TEMP'])/'nuvio-issue37-comment.json'
        request.write_text(json.dumps({'body':body})+'\n')
        comment=json.loads(gh('api','-X','POST',f'repos/{repo}/issues/37/comments','--input',str(request)))
        assert comment['body']==body
    verified=json.loads(gh('api',f"repos/{repo}/issues/comments/{comment['id']}"))
    assert marker in verified['body']
    print('ISSUE TEST COMMENT '+json.dumps({'id':verified['id'],'url':verified['html_url'],'sourceCommit':source}),flush=True)
else:
    print('Issue #37 closed before delivery; test artifacts are ready, no comment posted.',flush=True)
