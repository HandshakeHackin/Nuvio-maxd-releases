"""Publish only verified test artifacts to the delivery branch; never create a release."""
import hashlib,json,os,re,shutil,subprocess,time,urllib.request,zipfile,stat
from pathlib import Path
repo='HandshakeHackin/Nuvio-maxd-releases'
source=os.environ['EXPECTED_SOURCE']
native_controller=os.environ['NATIVE_WORKFLOW_COMMIT']
assert re.fullmatch('[0-9a-f]{40}',source) and re.fullmatch('[0-9a-f]{40}',native_controller)
def gh(*args):return subprocess.check_output(['gh',*args],text=True)
required={'Native Nuvio Max\'d checks','Issue adapter and keyboard checks','Isolated PS5 build recovery','Download library metadata regression'}
deadline=time.monotonic()+85*60
while True:
    runs=json.loads(gh('api',f'repos/{repo}/actions/runs?head_sha={source}&event=push&per_page=100'))['workflow_runs']
    chosen={}
    for run in sorted(runs,key=lambda r:r['id'],reverse=True):
        if run['head_sha']==source and run['name'] in required and run['name'] not in chosen:chosen[run['name']]=run
    chosen={k:v for k,v in chosen.items() if v['head_sha']==source and v['event']=='push' and v['head_branch']=='builds/v1.0.1.21'}
    controlled=json.loads(gh('api',f'repos/{repo}/actions/runs?head_sha={native_controller}&event=push&per_page=100'))['workflow_runs']
    candidates=[r for r in controlled if r['head_sha']==native_controller and r['event']=='push' and r['head_branch']=='builds/v1.0.1.21' and r['path']=='.github/workflows/ps5-build-recovery.yml' and r['name']=='Isolated PS5 build recovery']
    chosen.pop('Isolated PS5 build recovery',None)
    if candidates:chosen['Isolated PS5 build recovery']=max(candidates,key=lambda r:r['id'])
    print('Verification gates: '+json.dumps({k:{'id':v['id'],'status':v['status'],'conclusion':v['conclusion']} for k,v in chosen.items()}),flush=True)
    if len(chosen)==len(required) and all(v['status']=='completed' and v['conclusion']=='success' for v in chosen.values()):break
    if any(v['status']=='completed' and v['conclusion'] in ['failure','cancelled','timed_out','action_required'] for v in chosen.values()):raise SystemExit('A required check failed; test publication stopped.')
    if time.monotonic()>deadline:raise SystemExit('Checks remain pending; no artifacts were published.')
    time.sleep(30)
native=chosen['Isolated PS5 build recovery']
out=Path(os.environ['RUNNER_TEMP'])/'verified-ps5-artifact'
artifact_name='NuvioMaxd-1.0.1.21-unconfirmed-PS5-test'
artifacts=json.loads(gh('api',f"repos/{repo}/actions/runs/{native['id']}/artifacts"))['artifacts']
matches=[a for a in artifacts if a['name']==artifact_name and not a['expired']]
assert len(matches)==1, 'Expected one complete native artifact'
artifact=matches[0]
assert re.fullmatch(r'sha256:[0-9a-f]{64}',artifact['digest'])
archive=Path(os.environ['RUNNER_TEMP'])/'nuvio-verified-native-artifact.zip'
with archive.open('wb') as stream:
    subprocess.run(['gh','api',f"repos/{repo}/actions/artifacts/{artifact['id']}/zip"],stdout=stream,check=True)
assert archive.stat().st_size==artifact['size_in_bytes']
with archive.open('rb') as stream:
    assert 'sha256:'+hashlib.file_digest(stream,'sha256').hexdigest()==artifact['digest'], 'Actions artifact digest mismatch'
names={'PPSA99288.zip','PPSA99288.ffpfsc','NuvioMaxd-1.0.1.21-source.tar.gz','verification.json','SHA256SUMS'}
out.mkdir()
with zipfile.ZipFile(archive) as package:
    entries=package.infolist()
    assert {i.filename for i in entries}==names and len(entries)==len(names)
    assert all(i.file_size<100*1024*1024 and not i.is_dir() and not stat.S_ISLNK(i.external_attr>>16) for i in entries)
    for item in entries:
        with package.open(item) as src,(out/item.filename).open('wb') as dst:shutil.copyfileobj(src,dst)
print('Verified Actions artifact '+json.dumps({'id':artifact['id'],'digest':artifact['digest'],'bytes':artifact['size_in_bytes']}),flush=True)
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
assert report['sourceCommit']==source and report['version']=='1.0.1.21-native' and report['hardwareVerified'] is False
for field in ['testBuild','nativeAppContentImportsVerified','nativeAppContentPltImportsVerified','usenetMetadataVerified','nativeSelfVerified','nativeImageDeepExtractionMatches','matchingSourceArchiveVerified','zipFilesMatchImage']:assert report[field] is True
for file in out.iterdir():assert file.stat().st_size<100*1024*1024, 'Artifact exceeds GitHub Git-file limit; retain the Actions artifact instead.'
folder=Path('test-builds')/('issues37-42-'+source[:7])
assert not folder.exists(), 'Published artifacts already exist; never overwrite them.'
folder.mkdir(parents=True)
for name in names:shutil.copy2(out/name,folder/name)
(folder/'CI_VERIFICATION.json').write_text(json.dumps({'sourceCommit':source,'nativeWorkflowCommit':native_controller,'nativeArtifact':{'id':artifact['id'],'digest':artifact['digest'],'bytes':artifact['size_in_bytes']},'checks':{k:{'runId':v['id'],'headSha':v['head_sha'],'sourceCommit':source,'sourceBinding':'workflow-checkout-and-verified-native-source-archive' if k=='Isolated PS5 build recovery' else 'workflow-head','conclusion':v['conclusion'],'url':v['html_url']} for k,v in chosen.items()}},indent=2)+'\n')
(folder/'README.md').write_text("# Nuvio Max'd 1.0.1.21 — unconfirmed PS5 test\n\n"+
    "Another possible fix for #37 storage API lookup: checked loader-managed PLT imports. Keep saved data and retry a small download under 200 MiB; send Settings > Diagnostic summary if it fails.\n\n"+
    "Adds #42 standalone Usenet: Settings > Account & Services > Usenet streaming. Add your own NNTP provider and Newznab indexer, test both, then enable streaming. Try movie/episode search, playback and seeking. Direct yEnc videos and stored RAR4/5 are supported; compressed, password-protected, nested and 7z/disc archives and PAR2 repair are unsupported in this initial test. Credentials stay private to the profile. No companion server or video disk reservation is needed.\n\n"+
    "Retains the smaller storage reservation confirmed in #38 and existing subtitle position controls. There is no automatic shrinking, formatting or expansion. A profile quota does not allocate disk space.\n\n"+
    "No physical PS5 confirmation. SHA256SUMS, verification.json and CI_VERIFICATION.json record exact-source host/native package checks. Source: "+source+".\n")
readme=Path('README.md')
if readme.is_file():
    text=readme.read_text().replace('## Test build: 1.0.1.21 candidate','## Test build: 1.0.1.21')
    link=f'https://raw.githubusercontent.com/{repo}/refs/heads/builds/v1.0.1.21/{folder.as_posix()}/PPSA99288.zip'
    text=text.replace('Native packaging and host checks are in progress. Console results are unconfirmed.',
                      '[Download the test ZIP]('+link+'). Host checks and native packaging passed; PS5 confirmation remains pending.')
    readme.write_text(text)
subprocess.run(['git','config','user.name','github-actions[bot]'],check=True)
subprocess.run(['git','config','user.email','41898282+github-actions[bot]@users.noreply.github.com'],check=True)
subprocess.run(['git','add','--sparse','-f','--',str(folder)],check=True)
if readme.is_file():subprocess.run(['git','add','--','README.md'],check=True)
subprocess.run(['git','commit','-m','Deliver verified unconfirmed PS5 test build 1.0.1.21 from '+source[:7]],check=True)
subprocess.run(['git','push','origin','HEAD:refs/heads/builds/v1.0.1.21'],check=True)
published=subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip()
links={}
for name in ['PPSA99288.zip','PPSA99288.ffpfsc','NuvioMaxd-1.0.1.21-source.tar.gz']:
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
 37:"Unconfirmed storage API lookup fix. Keep saved data and retry a small download (under 200 MiB). If it fails, send the updated **Diagnostic summary** screenshot.",
 42:"Added **Settings → Account & Services → Usenet streaming**. Use your own NNTP provider and Newznab indexer, then try playback and seeking. This initial test supports direct video/stored RAR4/5; compressed/password-protected archives are unsupported. Please confirm the results."
}
for number,message in requests.items():
    issue=json.loads(gh('api',f'repos/{repo}/issues/{number}'))
    assert issue['state']=='open', f'Issue #{number} closed before delivery; do not reopen automatically.'
    marker=f'<!-- nuvio-test-1.0.1.21-issue{number}-{source} -->'
    pages=json.loads(gh('api','--paginate','--slurp',f'repos/{repo}/issues/{number}/comments?per_page=100'))
    prior=next((c for page in pages for c in page if marker in c.get('body','')),None)
    if prior:comment=prior
    else:
        body=("Please try **1.0.1.21 test build**: [ZIP]("+links['PPSA99288.zip']['url']+") · [FFPFSC]("+links['PPSA99288.ffpfsc']['url']+").\n\n"+message+"\n\n"+marker)
        request=Path(os.environ['RUNNER_TEMP'])/f'nuvio-issue{number}-comment.json'
        request.write_text(json.dumps({'body':body})+'\n')
        comment=json.loads(gh('api','-X','POST',f'repos/{repo}/issues/{number}/comments','--input',str(request)))
        assert comment['body']==body
    verified=json.loads(gh('api',f"repos/{repo}/issues/comments/{comment['id']}"))
    assert marker in verified['body']
    print('ISSUE TEST COMMENT '+json.dumps({'issue':number,'id':verified['id'],'url':verified['html_url'],'sourceCommit':source}),flush=True)
