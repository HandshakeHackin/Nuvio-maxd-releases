"""Run the production private SDK view against relocated libtool metadata."""
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / 'tools/build_vlc.sh').read_text()
code = source.split("<<'PREFIX_PY'\n", 1)[1].split('\nPREFIX_PY\n', 1)[0]
with tempfile.TemporaryDirectory() as scratch:
    sdk = Path(scratch) / 'new-sdk'
    hb = sdk / 'target/user/homebrew'
    private = Path(scratch) / 'vlc-private'
    for base in [hb, private]:
        for directory in ['include', 'lib/pkgconfig']:
            (base / directory).mkdir(parents=True)
    (hb / 'include/probe.h').write_text('/* fixture */\n')
    (hb / 'lib/libprobe.a').write_bytes(b'fixture archive')
    paths = ['/retired/sdk/target//user/homebrew',
             '/retired/sdk/target/user/homebrew',
             str(sdk) + '/target//user/homebrew',
             '/opt/ps5-payload-sdk/target/user/homebrew',
             '/user/homebrew']
    metadata = "dependency_libs='" + ' '.join(p + '/lib/libprobe.a' for p in paths) + "'\n"
    (hb / 'lib/libprobe.la').write_text(metadata)
    (hb / 'lib/pkgconfig/probe.pc').write_text('prefix=' + paths[0] + '\n')
    subprocess.run([sys.executable, '-', str(sdk), str(private)], input=code,
                   text=True, check=True)
    expected = "dependency_libs='" + ' '.join(str(private) + '/lib/libprobe.a'
                                              for _ in paths) + "'\n"
    assert (private / 'lib/libprobe.la').read_text() == expected
    assert (private / 'lib/pkgconfig/probe.pc').read_text() == 'prefix=' + str(private) + '\n'
    assert (hb / 'lib/libprobe.la').read_text() == metadata
    assert (private / 'lib/libprobe.a').resolve() == hb / 'lib/libprobe.a'
print('VLC dependency view: relocated/current SDK prefixes, double separators, private linking and unchanged source metadata passed')
