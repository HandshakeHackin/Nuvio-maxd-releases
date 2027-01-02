"""Exact-byte year metadata recovery; never accept any other dependency drift."""
import hashlib,json,os,shutil,subprocess,sys,tempfile,unittest
from pathlib import Path
root=Path(__file__).resolve().parents[1]
class Recovery(unittest.TestCase):
    def test_only_full_pin_match_is_restored_and_originals_preserved(self):
        with tempfile.TemporaryDirectory() as directory:
            base=Path(directory);tools=base/'tools';tools.mkdir()
            script=tools/'restore_pinned_generated_headers.py'
            shutil.copyfile(root/'tools/restore_pinned_generated_headers.py',script)
            header='target/user/homebrew/include/openssl/opensslv.h'
            library='target/user/homebrew/lib/libavcodec.a'
            wanted=b'/* Copyright 2026 OpenSSL */\n#define V 1\n'
            generated=wanted.replace(b'2026',b'2027')
            (base/'dependencies.json').write_text(json.dumps({'maintenanceLibraries':{'targetFileSha256':{header:hashlib.sha256(wanted).hexdigest(),library:hashlib.sha256(b'final-ffmpeg').hexdigest()}}}))
            roots=[base/'base-sdk',base/'final-sdk']
            for sdk in roots:
                (sdk/header).parent.mkdir(parents=True)
                (sdk/header).write_bytes(generated)
                (sdk/library).parent.mkdir(parents=True)
                (sdk/library).write_bytes(b'final-ffmpeg' if sdk==roots[-1] else b'original-ffmpeg')
            env=dict(os.environ,RUNNER_TEMP=str(base/'runner'),GITHUB_RUN_ID='fixture')
            subprocess.run([sys.executable,str(script),*map(str,roots)],check=True,env=env)
            for i,sdk in enumerate(roots):
                self.assertEqual((sdk/header).read_bytes(),wanted)
                self.assertEqual((base/'runner/nuvio-generated-header-backup-fixture'/str(i)/header).read_bytes(),generated)
            (roots[-1]/header).write_bytes(generated.replace(b'#define V 1',b'#define V 2'))
            result=subprocess.run([sys.executable,str(script),*map(str,roots)],env=env,capture_output=True)
            self.assertNotEqual(result.returncode,0)
            self.assertEqual((roots[-1]/header).read_bytes(),generated.replace(b'#define V 1',b'#define V 2'))
            self.assertEqual((base/'runner/nuvio-generated-header-backup-fixture/1'/header).read_bytes(),generated)
if __name__=='__main__':unittest.main()
