"""Publish only verified test artifacts to the delivery branch; never create a release."""
import hashlib,json,os,re,shutil,subprocess,time,urllib.request
from pathlib import Path
repo='HandshakeHackin/Nuvio-maxd-releases'
source=os.environ['EXPECTED_SOURCE']
native_controller=os.environ['NATIVE_WORKFLOW_COMMIT']
download_controller=os.environ['DOWNLOAD_CHECK_WORKFLOW_COMMIT']
assert re.fullmatch('[0-9a-f]{40}',source) and re.fullmatch('[0-9a-f]{40}',download_controller) and re.fullmatch('[0-9a-f]{40}',native_controller)
def gh(*args):return subprocess.check_output(['gh',*args],text=True)
required={'Native Nuvio Max\'d checks','Issue adapter and keyboard checks','Isolated PS5 build recovery','Download library metadata regression'}
deadline=time.monotonic()+85*60
while True:
    runs=json.loads(gh('api',f'repos/{repo}/actions/runs?head_sha={source}&event=push&per_page=100'))['workflow_runs']
    chosen={}
    for run in sorted(runs,key=lambda r:r['id'],reverse=True):
        if run['head_sha']==source and run['name'] in required and run['name'] not in chosen:chosen[run['name']]=run
    chosen={k:v for k,v in chosen.items() if v['head_sha']==source and v['event']=='push' and v['head_branch']=='builds/v1.0.1.20'}
    controlled=json.loads(gh('api',f'repos/{repo}/actions/runs?head_sha={download_controller}&event=push&per_page=100'))['workflow_runs']
    downloads=[r for r in controlled if r['head_sha']==download_controller and r['event']=='push' and r['head_branch']=='builds/v1.0.1.20' and r['path']=='.github/workflows/download-library-checks.yml' and r['name']=='Download library metadata regression']
    chosen.pop('Download library metadata regression',None)
    if downloads:chosen['Download library metadata regression']=max(downloads,key=lambda r:r['id'])
    controlled_native=json.loads(gh('api',f'repos/{repo}/actions/runs?head_sha={native_controller}&event=push&per_page=100'))['workflow_runs']
    native_candidates=[r for r in controlled_native if r['head_sha']==native_controller and r['event']=='push' and r['head_branch']=='builds/v1.0.1.20' and r['path']=='.github/workflows/ps5-build-recovery.yml' and r['name']=='Isolated PS5 build recovery']
    chosen.pop('Isolated PS5 build recovery',None)
    if native_candidates:chosen['Isolated PS5 build recovery']=max(native_candidates,key=lambda r:r['id'])
    print('Verification gates: '+json.dumps({k:{'id':v['id'],'status':v['status'],'conclusion':v['conclusion']} for k,v in chosen.items()}),flush=True)
    if len(chosen)==len(required) and all(v['status']=='completed' and v['conclusion']=='success' for v in chosen.values()):break
    if any(v['status']=='completed' and v['conclusion'] in ['failure','cancelled','timed_out','action_required'] for v in chosen.values()):raise SystemExit('A required check failed; test publication stopped.')
    if time.monotonic()>deadline:raise SystemExit('Checks remain pending; no artifacts were published.')
    time.sleep(30)
native=chosen['Isolated PS5 build recovery']
out=Path(os.environ['RUNNER_TEMP'])/'verified-ps5-artifact'
subprocess.run(['gh','run','download',str(native['id']),'--repo',repo,'--name','NuvioMaxd-1.0.1.20-unconfirmed-PS5-test','--dir',str(out)],check=True)
names={'PPSA99288.zip','PPSA99288.ffpfsc','NuvioMaxd-1.0.1.20-source.tar.gz','verification.json','SHA256SUMS'}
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
assert report['sourceCommit']==source and report['version']=='1.0.1.20-native' and report['hardwareVerified'] is False
for field in ['testBuild','nativeAppContentImportsVerified','nativeSelfVerified','nativeImageDeepExtractionMatches','matchingSourceArchiveVerified','zipFilesMatchImage']:assert report[field] is True
for file in out.iterdir():assert file.stat().st_size<100*1024*1024, 'Artifact exceeds GitHub Git-file limit; retain the Actions artifact instead.'
folder=Path('test-builds')/('issues37-38-40-'+source[:7])
assert not folder.exists(), 'Published artifacts already exist; never overwrite them.'
folder.mkdir(parents=True)
for name in names:shutil.copy2(out/name,folder/name)
(folder/'CI_VERIFICATION.json').write_text(json.dumps({'sourceCommit':source,'downloadCheckWorkflowCommit':download_controller,'nativeWorkflowCommit':native_controller,'checks':{k:{'runId':v['id'],'headSha':v['head_sha'],'sourceCommit':source,'sourceBinding':'workflow-checkout-and-explicit-HEAD-check' if k=='Download library metadata regression' else 'workflow-checkout-and-verified-native-source-archive' if k=='Isolated PS5 build recovery' else 'workflow-head','conclusion':v['conclusion'],'url':v['html_url']} for k,v in chosen.items()}},indent=2)+'\n')
(folder/'README.md').write_text("# Nuvio Max'd 1.0.1.20 — unconfirmed PS5 test\n\n"+
    "Retains the #37 native storage lookup fix, requests a 512 MiB default download reservation (#38), and adds per-profile live subtitle positioning (#40).\n\n"+
    "Keep saved data. Existing allocations may remain: there is no automatic shrinking, formatting or expansion. A profile quota does not allocate space. A fresh 512 MiB area retains the 256 MiB reserve: test a direct video under 200 MiB. Larger downloads require more actual app storage.\n\n"+
    "Settings > Subtitles > Subtitle position; player > Subtitle appearance > Position. Test live changes, restart and separate profiles.\n\n"+
    "No physical PS5 confirmation. SHA256SUMS, verification.json and CI_VERIFICATION.json record exact-source host/native package checks. Source: "+source+".\n")
readme=Path('README.md')
if readme.is_file():
    text=readme.read_text().replace('## Test build: 1.0.1.20 candidate','## Test build: 1.0.1.20')
    link=f'https://raw.githubusercontent.com/{repo}/refs/heads/builds/v1.0.1.20/{folder.as_posix()}/PPSA99288.zip'
    text=text.replace('Native packaging and host checks are in progress. Console results are unconfirmed.',
                      '[Download the test ZIP]('+link+'). Host checks and native packaging passed; PS5 confirmation remains pending.')
    readme.write_text(text)
subprocess.run(['git','config','user.name','github-actions[bot]'],check=True)
subprocess.run(['git','config','user.email','41898282+github-actions[bot]@users.noreply.github.com'],check=True)
subprocess.run(['git','add','--sparse','-f','--',str(folder)],check=True)
if readme.is_file():subprocess.run(['git','add','--','README.md'],check=True)
subprocess.run(['git','commit','-m','Deliver verified unconfirmed PS5 test build 1.0.1.20 from '+source[:7]],check=True)
subprocess.run(['git','push','origin','HEAD:refs/heads/builds/v1.0.1.20'],check=True)
published=subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip()
links={}
for name in ['PPSA99288.zip','PPSA99288.ffpfsc','NuvioMaxd-1.0.1.20-source.tar.gz']:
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

# Post concise requests only after every exact-source gate and public-byte check.
requests={
 37:"Unconfirmed storage lookup fix. Keep saved data and retry a small download (under 200 MiB on a fresh install). If it fails, send the updated **Diagnostic summary** screenshot.",
 38:"Requests a **512 MiB** default reservation. Existing allocations may remain; keep saved data. Please check the launch reservation and try a video under 200 MiB. Raising the profile limit does not expand storage.",
 40:"Added **Settings → Subtitles → Subtitle position** and **player → Subtitle appearance → Position**. Please try moving subtitles lower while playing and after restarting; the choice is saved per profile."
}
for number,message in requests.items():
    issue=json.loads(gh('api',f'repos/{repo}/issues/{number}'))
    assert issue['state']=='open', f'Issue #{number} closed before delivery; do not reopen automatically.'
    marker=f'<!-- nuvio-test-1.0.1.20-issue{number}-{source} -->'
    pages=json.loads(gh('api','--paginate','--slurp',f'repos/{repo}/issues/{number}/comments?per_page=100'))
    prior=next((c for page in pages for c in page if marker in c.get('body','')),None)
    if prior:comment=prior
    else:
        body=("Please try **1.0.1.20**: [ZIP]("+links['PPSA99288.zip']['url']+") · [FFPFSC]("+links['PPSA99288.ffpfsc']['url']+").\n\n"+message+"\n\n"+marker)
        request=Path(os.environ['RUNNER_TEMP'])/f'nuvio-issue{number}-comment.json'
        request.write_text(json.dumps({'body':body})+'\n')
        comment=json.loads(gh('api','-X','POST',f'repos/{repo}/issues/{number}/comments','--input',str(request)))
        assert comment['body']==body
    verified=json.loads(gh('api',f"repos/{repo}/issues/comments/{comment['id']}"))
    assert marker in verified['body']
    print('ISSUE TEST COMMENT '+json.dumps({'issue':number,'id':verified['id'],'url':verified['html_url'],'sourceCommit':source}),flush=True)
