"""Check that declared build-lock changes preserve the original provider source."""
from pathlib import Path
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as directory:
    fixture = Path(directory)
    for name in ['third_party/cloudstream-ports', 'third_party/cloudstream-ports-patches']:
        shutil.copytree(root / name, fixture / name)
    (fixture / 'tools').mkdir()
    (fixture / 'src').mkdir()
    shutil.copy2(root / 'tools/verify_cloudstream_ports.py', fixture / 'tools')
    shutil.copy2(root / 'src/cloudstream_ports.inc', fixture / 'src')
    def check(expected):
        result = subprocess.run([sys.executable, str(fixture / 'tools/verify_cloudstream_ports.py')],
                                capture_output=True, text=True)
        assert (result.returncode == 0) == expected, result.stdout + result.stderr
    check(True)
    vendor = fixture / 'third_party/cloudstream-ports'
    lock = vendor / 'package-lock.json'
    original = lock.read_bytes()
    lock.write_bytes(original + b'\n')
    check(False)
    # Updating only the current hash cannot legitimize a change absent from the patch.
    provenance = vendor / 'UPSTREAM.json'
    original_provenance = provenance.read_bytes()
    data = json.loads(original_provenance)
    data['localChanges'][0]['sha256'] = hashlib.sha256(lock.read_bytes()).hexdigest()
    provenance.write_text(json.dumps(data))
    check(False)
    lock.write_bytes(original)
    provenance.write_bytes(original_provenance)
    script = vendor / 'providers/kellerkino.js'
    script.write_bytes(script.read_bytes() + b'\n')
    check(False)
print('Provider provenance: valid local patch accepted; altered lock, rehashed undeclared change and altered bundle rejected')
