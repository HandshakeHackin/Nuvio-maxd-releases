"""Complete-file downloads through real HTTP, disk persistence and offline decoding."""
import http.server
import json
import os
from pathlib import Path
import ssl
import subprocess
import sys
import tempfile
import threading
import time
import unittest

BINARY = sys.argv.pop(1)
REQUESTS = []
LOCK = threading.Lock()
VIDEO = b''
OTHER = ''
COUNTS = {}
SRT = '1\n00:00:00,000 --> 00:00:01,500\nSaved subtitle — مرحبا 日本語\n'


class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'

    def handle(self):
        try:
            super().handle()
        except (ConnectionResetError, BrokenPipeError):
            pass  # Expected when a probe stops after 512 bytes or a job is cancelled.

    def log_message(self, *args):
        pass

    def do_HEAD(self):
        self.serve(True)

    def do_GET(self):
        self.serve(False)

    def serve(self, head):
        route = self.path.split('?')[0]
        with LOCK:
            REQUESTS.append((self.command, self.path, dict(self.headers)))
        if route.startswith('/subtitles/movie/'):
            body = json.dumps({'subtitles': [{'id': 'fixture-caption', 'lang': 'eng',
                 'url': 'http://' + self.headers['Host'] + '/captions'}]}).encode()
            self.send_response(200)
            self.send_header('Content-Type', 'application/json')
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            if not head:
                self.wfile.write(body)
            return
        if route == '/captions':
            body = SRT.encode()
            self.send_response(200)
            self.send_header('Content-Type', 'application/x-subrip; charset=utf-8')
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            if not head:
                self.wfile.write(body)
            return
        if route.startswith('/range-'):
            self.range_file(route, head)
            return
        if route == '/head405' and head:
            self.send_response(405)
            self.send_header('Content-Length', '0')
            self.end_headers()
            return
        if route.startswith('/redirect') or route == '/downgrade':
            location = OTHER + '/file' if route == '/redirect-other' else '/redirect-loop'
            if route == '/downgrade':
                location = OTHER + '/file'
            self.send_response(302)
            self.send_header('Location', location)
            self.send_header('Content-Length', '0')
            self.end_headers()
            return
        body = VIDEO
        status, mime = 200, 'video/mp4'
        if route == '/html':
            body = b'<html>not a video</html>' * 100
        if route in ('/manifest', '/file.m3u8'):
            body, mime = b'#EXTM3U\n#EXTINF:10\nfile.ts\n', 'application/vnd.apple.mpegurl'
        if route == '/slow':
            body = VIDEO * 100
        if route == '/deny':
            status, body = 403, b'Access denied'
        length = len(body)
        if route == '/capacity300':
            length = 300 * (1 << 20)
        if route == '/oversize':
            length = 101 * (1 << 30)
        if route == '/changed' and head:
            length += 1024
        if not head and route == '/head405' and self.headers.get('Range') == 'bytes=0-511':
            status = 206
            original = len(body)
            body = body[:512]
            length = len(body)
        self.send_response(status)
        self.send_header('Content-Type', mime)
        if route != '/unknown-size':
            self.send_header('Content-Length', str(length))
        else:
            self.send_header('Connection', 'close')
            self.close_connection = True
        if status == 206:
            self.send_header('Content-Range', f'bytes 0-511/{original}')
        self.end_headers()
        if head:
            return
        if route == '/short':
            body = body[:len(body)//2]
            self.close_connection = True
        try:
            if route == '/slow':
                for offset in range(0, len(body), 4096):
                    self.wfile.write(body[offset:offset+4096])
                    self.wfile.flush()
                    time.sleep(.005)
            else:
                self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError, ssl.SSLError):
            pass

    def range_file(self, route, head):
        with LOCK:
            previous = COUNTS.get(route, 0)
            if not head:
                COUNTS[route] = previous + 1
        body = VIDEO * 100
        etag = '"fixture-v1"'
        if route == '/range-new-etag' and previous:
            etag = '"fixture-v2"'
            body = body[:-1] + bytes([body[-1] ^ 1])
        if route == '/range-weak':
            etag = 'W/' + etag
        offset = 0
        range_header = self.headers.get('Range', '')
        status = 200
        if range_header and route != '/range-ignore':
            offset = int(range_header.removeprefix('bytes=').split('-')[0])
            status = 206
        total = len(body)
        payload = body[offset:]
        self.send_response(status)
        self.send_header('Content-Type', 'video/mp4')
        self.send_header('Content-Length', str(len(payload)))
        self.send_header('Accept-Ranges', 'bytes')
        if route != '/range-no-etag':
            self.send_header('ETag', etag)
        if status == 206:
            start = offset + (1 if route == '/range-bad' else 0)
            self.send_header('Content-Range', f'bytes {start}-{total-1}/{total}')
        self.end_headers()
        if head:
            return
        drop = route in ('/range-drop', '/range-ignore', '/range-bad', '/range-new-etag', '/range-no-etag', '/range-weak') and previous == 0
        if route == '/range-twice':
            drop = previous < 2
        if drop:
            payload = payload[:len(payload)//3]
            self.close_connection = True
        try:
            if route == '/range-slow':
                for start in range(0, len(payload), 4096):
                    self.wfile.write(payload[start:start+4096])
                    self.wfile.flush()
                    time.sleep(.005)
            else:
                self.wfile.write(payload)
        except (BrokenPipeError, ConnectionResetError, ssl.SSLError):
            pass


def server(tls=None):
    s = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    s.daemon_threads = True
    s.block_on_close = False
    if tls:
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.load_cert_chain(*tls)
        s.socket = context.wrap_socket(s.socket, server_side=True)
    threading.Thread(target=s.serve_forever, daemon=True).start()
    return s


class Downloads(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        global VIDEO, OTHER
        cls.root = tempfile.TemporaryDirectory(prefix='nuvio-download-fixtures-')
        p = Path(cls.root.name)
        fixture = p/'fixture.mp4'
        subprocess.run(['ffmpeg', '-v', 'error', '-threads', '1', '-f', 'lavfi',
                        '-i', 'testsrc2=size=128x96:rate=8', '-t', '2',
                        '-c:v', 'mpeg4', '-bf', '2', '-y', str(fixture)], check=True)
        VIDEO = fixture.read_bytes()
        cls.a, cls.b = server(), server()
        cls.base = f'http://127.0.0.1:{cls.a.server_port}'
        OTHER = f'http://127.0.0.1:{cls.b.server_port}'
        cert, key = p/'cert.pem', p/'key.pem'
        subprocess.run(['openssl', 'req', '-x509', '-newkey', 'rsa:2048', '-nodes',
                        '-keyout', str(key), '-out', str(cert), '-days', '1',
                        '-subj', '/CN=localhost', '-addext',
                        'subjectAltName=IP:127.0.0.1,DNS:localhost'], check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        cls.cert = cert
        cls.tls = server((str(cert), str(key)))

    @classmethod
    def tearDownClass(cls):
        for s in (cls.a, cls.b, cls.tls):
            s.shutdown()
            s.server_close()
        cls.root.cleanup()

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='nuvio-offline-test-',dir=os.environ.get('NUVIO_TEST_APP_STORAGE_ROOT'))
        self.profile = Path(self.temp.name)
        with LOCK:
            REQUESTS.clear()
            COUNTS.clear()

    def tearDown(self):
        self.temp.cleanup()

    def args(self, action='download', route='/file', **extra):
        value = dict(action=action, profile=str(self.profile), url=self.base+route)
        value.update(extra)
        return value

    def call(self, **args):
        p = subprocess.run([BINARY], input=json.dumps(args)+'\n', text=True,
                           capture_output=True, timeout=20)
        self.assertEqual(p.returncode, 0, p.stderr)
        return json.loads(p.stdout.splitlines()[-1])

    @property
    def library(self):
        return self.profile/'video-downloads'


    @unittest.skipUnless(os.environ.get('NUVIO_TEST_APP_STORAGE') == '1', 'native AppContent integration only')
    def test_app_storage_unknown_zero_and_diagnostic_restart(self):
        self.assertTrue(self.call(**self.args())['ok'])
        saved = (self.library/('a'*32+'.video')).read_bytes()
        for mode, key, stage in [('unknown','b','app-query'),('untouched','c','app-output'),('zero','d','storage-insufficient')]:
            env = dict(os.environ, NUVIO_TEST_APP_SPACE=mode)
            p = subprocess.run([BINARY], input=json.dumps(self.args(id=key*32))+'\n',
                               text=True,capture_output=True,timeout=20,env=env)
            self.assertEqual(p.returncode,0,p.stderr)
            r=json.loads(p.stdout.splitlines()[-1])
            self.assertFalse(r['ok'])
            self.assertIn('DLS1/'+stage+'/',r['diagnostic'])
            self.assertIn('method=app-content',r['diagnostic'])
            self.assertNotIn(str(self.profile),r['diagnostic'])
            self.assertNotIn(self.base,r['diagnostic'])
            rows=self.call(**self.args(action='list'))['items']
            self.assertIn('DLS1/'+stage+'/',next(x for x in rows if x['id']==key*32)['diagnostic'])
            self.assertEqual((self.library/('a'*32+'.video')).read_bytes(),saved)
            self.assertFalse((self.library/(key*32+'.video')).exists())

    def test_file_failure_stages_persist_without_destroying_saved_video(self):
        self.assertTrue(self.call(**self.args())['ok'])
        saved=(self.library/('a'*32+'.video')).read_bytes()
        for stage,key in zip(['file-write','file-flush','file-sync','file-close','file-rename'],'bcdef'):
            env=dict(os.environ,NUVIO_TEST_FILE_FAULT=stage)
            p=subprocess.run([BINARY],input=json.dumps(self.args(id=key*32))+'\n',text=True,capture_output=True,timeout=20,env=env)
            self.assertEqual(p.returncode,0,p.stderr)
            r=json.loads(p.stdout.splitlines()[-1])
            self.assertFalse(r['ok'])
            self.assertIn('DLS1/'+stage+'/',r['diagnostic'])
            rows=self.call(**self.args(action='list'))['items']
            self.assertIn('DLS1/'+stage+'/',next(x for x in rows if x['id']==key*32)['diagnostic'])
            self.assertEqual((self.library/('a'*32+'.video')).read_bytes(),saved)
            self.assertFalse((self.library/(key*32+'.video')).exists())

    def test_diagnostics_schema_whitelists_and_preserves_existing_entries(self):
        self.assertTrue(self.call(**self.args())['ok'])
        index=self.library/'library.json'
        raw=json.loads(index.read_text())
        raw['items'][0]['diagnostic']={'schema':1,'step':'https://private/token','method':'private-profile','result':0,'errno':0,'known':False,'available':0,'required':0,'policy':0}
        index.write_text(json.dumps(raw))
        row=self.call(**self.args(action='list'))['items'][0]
        self.assertIn('DLS1/none/',row['diagnostic'])
        self.assertNotIn('private',row['diagnostic'])
        self.assertTrue(self.call(**self.args(action='decode'))['ok'])

    @unittest.skipUnless(os.environ.get('NUVIO_TEST_EXPECT_LEGACY') == '1', 'baseline reproduction only')
    def test_legacy_metadata_failure_reproduces_reported_error(self):
        r = self.call(**self.args())
        self.assertTrue(r['probe_ok'])
        self.assertFalse(r['ok'])
        self.assertEqual(r['error'], 'The download library could not be read. Keep your saved files.')
        self.assertFalse(self.library.exists())

    def call_storage(self, mode, uid=1001, **args):
        env = dict(os.environ, NUVIO_TEST_STORAGE_MODE=mode, NUVIO_TEST_STORAGE_UID=str(uid))
        p = subprocess.run([BINARY], input=json.dumps(args)+'\n', text=True,
                           capture_output=True, timeout=20, env=env)
        self.assertEqual(p.returncode, 0, p.stderr)
        return json.loads(p.stdout.splitlines()[-1]), p.stderr

    @unittest.skipUnless(os.environ.get('NUVIO_TEST_EXPECT_STORAGE_LEGACY') == '1', 'baseline reproduction only')
    def test_legacy_privileged_space_error(self):
        r, _ = self.call_storage('reserved', 0, **self.args())
        self.assertFalse(r['ok'])
        self.assertEqual(r['error'], "Not enough space in the app's download storage. Choose a smaller video; raising the profile limit does not allocate more space.")

    def test_privileged_free_blocks_allow_download_without_ignoring_real_limits(self):
        r, _ = self.call_storage('reserved', 0, **self.args())
        self.assertTrue(r['ok'])
        self.assertTrue(r['available'])
        self.assertEqual((self.library/('a'*32+'.video')).read_bytes(), VIDEO)
        r, log = self.call_storage('reserved', 1001, **self.args(id='b'*32))
        self.assertFalse(r['ok'])
        self.assertEqual(r['error'], "Not enough space in the app's download storage. Choose a smaller video; raising the profile limit does not allocate more space.")
        self.assertIn('storage_check stage=insufficient', log)
        self.assertEqual((self.library/('a'*32+'.video')).read_bytes(), VIDEO)

    def test_unknown_space_is_distinct_from_full_disk_and_preserves_saved_video(self):
        self.assertTrue(self.call(**self.args())['ok'])
        saved = (self.library/('a'*32+'.video')).read_bytes()
        for mode, name in [('unknown', 'b'), ('full', 'c')]:
            r, log = self.call_storage(mode, 0, **self.args(id=name*32))
            self.assertFalse(r['ok'])
            self.assertFalse(list(self.library.glob('*.part')))
            self.assertEqual((self.library/('a'*32+'.video')).read_bytes(), saved)
            self.assertNotIn(str(self.profile), log)
            self.assertNotIn(self.base, log)
            if mode == 'unknown':
                self.assertNotIn('Not enough free storage', r['error'])
                self.assertIn('[downloads] storage_query stage=query errno=1', log)
            else:
                self.assertEqual(r['error'], "Not enough space in the app's download storage. Choose a smaller video; raising the profile limit does not allocate more space.")
                self.assertIn('storage_check stage=insufficient available_bytes=0', log)
        self.assertTrue(self.call(**self.args(action='decode'))['ok'])

    def test_metadata_error_preserves_existing_index_and_video_and_logs_only_stage(self):
        self.assertTrue(self.call(**self.args())['ok'])
        index = self.library/'library.json'
        video = self.library/('a'*32+'.video')
        original = index.read_bytes(), video.read_bytes()
        env = dict(os.environ, NUVIO_TEST_FAIL_DOWNLOAD_FSTAT='1')
        p = subprocess.run([BINARY], input=json.dumps(self.args(id='b'*32))+'\n',
                           text=True, capture_output=True, timeout=20, env=env)
        self.assertEqual(p.returncode, 0, p.stderr)
        self.assertFalse(json.loads(p.stdout.splitlines()[-1])['ok'])
        self.assertEqual((index.read_bytes(), video.read_bytes()), original)
        diagnostics = [line for line in p.stderr.splitlines() if '[downloads]' in line]
        self.assertEqual(diagnostics, ['[downloads] library_read stage=directory_metadata errno=13'])
        self.assertNotIn(str(self.profile), p.stderr)
        self.assertNotIn(self.base, p.stderr)

    def test_index_symlink_fifo_oversize_and_corruption_preserve_saved_files(self):
        self.library.mkdir(mode=0o700)
        index = self.library/'library.json'
        keep = self.profile/'keep-private'
        keep.write_bytes(b'unchanged saved file')
        video = self.library/('a'*32+'.video')
        video.write_bytes(VIDEO)
        for kind in ['symlink', 'dangling', 'fifo', 'oversize', 'corrupt']:
            with self.subTest(kind=kind):
                if kind == 'symlink':
                    index.symlink_to(keep)
                elif kind == 'dangling':
                    index.symlink_to(self.profile/'missing')
                elif kind == 'fifo':
                    os.mkfifo(index, 0o600)
                else:
                    index.write_bytes(b'x'*(1024*1024+1) if kind == 'oversize' else b'{broken')
                before = index.read_bytes() if kind in ['oversize', 'corrupt'] else None
                result = self.call(**self.args())
                self.assertFalse(result['ok'])
                self.assertEqual(video.read_bytes(), VIDEO)
                self.assertEqual(keep.read_bytes(), b'unchanged saved file')
                if before is not None:
                    self.assertEqual(index.read_bytes(), before)
                index.unlink()

    def test_existing_library_with_public_modes_is_reused_and_made_private(self):
        self.assertTrue(self.call(**self.args())['ok'])
        self.library.chmod(0o777)
        (self.library/'library.json').chmod(0o777)
        before = (self.library/('a'*32+'.video')).read_bytes()
        self.assertTrue(self.call(**self.args(id='b'*32))['ok'])
        self.assertEqual((self.library/('a'*32+'.video')).read_bytes(), before)
        self.assertEqual(self.library.stat().st_mode & 0o777, 0o700)
        self.assertEqual((self.library/'library.json').stat().st_mode & 0o777, 0o600)
        self.assertEqual(len(self.call(**self.args(action='list'))['items']), 2)

    def test_complete_bytes_private_modes_and_offline_decode_after_restart(self):
        source = server()
        try:
            r = self.call(**self.args(url=f'http://127.0.0.1:{source.server_port}/file',
                                     headers=['Authorization: fixture-secret', 'Cookie: fixture-cookie']))
        finally:
            source.shutdown()
            source.server_close()
        self.assertTrue(r['ok'])
        self.assertTrue(r['available'])
        self.assertEqual((self.library/('a'*32+'.video')).read_bytes(), VIDEO)
        raw = (self.library/'library.json').read_text()
        self.assertNotIn(self.base, raw)
        self.assertNotIn('fixture-secret', raw)
        self.assertNotIn('fixture-cookie', raw)
        self.assertEqual(self.library.stat().st_mode & 0o777, 0o700)
        for name in ['library.json', 'a'*32+'.video']:
            self.assertEqual((self.library/name).stat().st_mode & 0o777, 0o600)
        self.assertTrue(self.call(**self.args(action='decode', url=''))['ok'])
        self.assertEqual(self.call(**self.args(action='list'))['items'][0]['status'], 'ready')

    def test_production_session_confirmation_cancel_offline_episode_and_profile_handoff(self):
        r = self.call(**self.args(action='session'))
        self.assertTrue(r['ok'])
        self.assertEqual(r['sessionChecks'], 8)
        self.assertEqual(r['offlineStartupChecks'], 9)
        self.assertEqual(r['offlineProgressChecks'], 3)
        self.assertEqual(r['reconnectProgressChecks'], 6)
        self.assertEqual(r['queueChecks'], 9)
        self.assertEqual(r['savedSubtitleSessionChecks'], 7)

    def test_fallback_range_probe_uses_total_length(self):
        r = self.call(**self.args(route='/head405'))
        self.assertTrue(r['ok'])
        self.assertEqual(r['bytes'], len(VIDEO))

    def test_cross_origin_redirect_drops_all_provider_headers(self):
        r = self.call(**self.args(route='/redirect-other', headers=[
            'Authorization: fixture-secret', 'Cookie: fixture-cookie', 'X-Provider: fixture-private']))
        self.assertTrue(r['ok'])
        with LOCK:
            original = [h for _, route, h in REQUESTS if route == '/redirect-other']
            redirected = [h for _, route, h in REQUESTS if route == '/file']
        self.assertTrue(any(h.get('Authorization') == 'fixture-secret' for h in original))
        self.assertTrue(redirected)
        for h in redirected:
            self.assertNotIn('Authorization', h)
            self.assertNotIn('Cookie', h)
            self.assertNotIn('X-Provider', h)

    def test_tls_downgrade_is_rejected_before_http_target(self):
        url = f'https://127.0.0.1:{self.tls.server_port}/downgrade'
        r = self.call(**self.args(action='probe', url=url, ca=str(self.cert)))
        self.assertFalse(r['probe_ok'])
        with LOCK:
            self.assertFalse(any(route == '/file' for _, route, _ in REQUESTS))

    def test_live_manifests_and_unknown_lengths_are_rejected(self):
        for route in ['/manifest', '/file.m3u8', '/unknown-size']:
            with self.subTest(route=route):
                r = self.call(**self.args(route=route))
                self.assertFalse(r['probe_ok'])
        self.assertFalse(list(self.profile.rglob('*.video')))

    def test_oversize_is_rejected_before_creating_files(self):
        r = self.call(**self.args(route='/oversize'))
        self.assertFalse(r['probe_ok'])
        self.assertFalse(self.library.exists())

    def test_fake_video_html_is_not_published(self):
        r = self.call(**self.args(route='/html'))
        self.assertFalse(r['ok'])
        self.assertFalse(r['available'])
        self.assertFalse(list(self.profile.rglob('*.part')))
        self.assertFalse(list(self.profile.rglob('*.video')))

    def test_truncated_download_is_never_ready(self):
        r = self.call(**self.args(route='/short'))
        self.assertFalse(r['ok'])
        self.assertEqual(r['items'][0]['status'], 'interrupted')
        self.assertFalse(list(self.library.glob('*.video')))

    def test_size_change_between_probe_and_get_is_rejected(self):
        r = self.call(**self.args(route='/changed'))
        self.assertFalse(r['ok'])
        self.assertFalse(r['available'])

    def test_cancel_removes_partial_and_keeps_persistent_state(self):
        r = self.call(**self.args(route='/slow', cancel_after=8192))
        self.assertFalse(r['ok'])
        self.assertTrue(r['done'])
        self.assertEqual(r['items'][0]['status'], 'cancelled')
        self.assertFalse(list(self.library.glob('*.part')))
        self.assertFalse(list(self.library.glob('*.video')))

    def test_process_interruption_recovers_without_exposing_partial(self):
        p = subprocess.Popen([BINARY], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                             stderr=subprocess.PIPE, text=True)
        p.stdin.write(json.dumps(self.args(route='/slow'))+'\n')
        p.stdin.close()
        try:
            until = time.monotonic()+8
            while time.monotonic() < until:
                if any(f.stat().st_size > 0 for f in self.library.glob('*.part')):
                    break
                time.sleep(.01)
            else:
                self.fail('Download never started')
        finally:
            p.kill()
            p.wait(timeout=5)
            p.stdout.close()
            p.stderr.close()
        r = self.call(**self.args(action='list'))
        self.assertEqual(r['items'][0]['status'], 'interrupted')
        self.assertFalse(r['available'])
        self.assertTrue(list(self.library.glob('*.part')))

    def test_profiles_do_not_share_files_or_library(self):
        self.assertTrue(self.call(**self.args())['ok'])
        other = self.profile/'other-profile'
        other.mkdir()
        r = self.call(**self.args(action='list', profile=str(other)))
        self.assertEqual(r['items'], [])
        self.assertFalse(r['available'])

    @unittest.skipUnless(os.environ.get('NUVIO_TEST_APP_STORAGE') == '1', 'native AppContent boundary only')
    def test_512mib_allocation_respects_reserve_despite_large_profile_quota(self):
        env=dict(os.environ, NUVIO_TEST_APP_SPACE='512mib')
        def call(**changes):
            p=subprocess.run([BINARY], input=json.dumps(self.args(**changes))+'\n',
                             text=True,capture_output=True,timeout=20,env=env)
            self.assertEqual(p.returncode,0,p.stderr)
            return json.loads(p.stdout.splitlines()[-1])
        small=call(quota=100*(1<<30))
        self.assertTrue(small['ok'],small)
        saved=(self.library/('a'*32+'.video')).read_bytes()
        too_big=call(route='/capacity300',id='b'*32,quota=100*(1<<30))
        self.assertTrue(too_big['probe_ok'])
        self.assertFalse(too_big['ok'])
        self.assertIn('DLS1/storage-insufficient/',too_big['diagnostic'])
        self.assertIn('available_bytes=536870912',too_big['diagnostic'])
        self.assertEqual((self.library/('a'*32+'.video')).read_bytes(),saved)
        self.assertFalse((self.library/('b'*32+'.video')).exists())
        self.assertFalse((self.library/('b'*32+'.part')).exists())

    def test_quota_keeps_existing_downloads(self):
        self.assertTrue(self.call(**self.args())['ok'])
        r = self.call(**self.args(id='b'*32, quota=len(VIDEO)*2-1))
        self.assertFalse(r['ok'])
        self.assertEqual(len(r['items']), 1)
        self.assertEqual((self.library/('a'*32+'.video')).read_bytes(), VIDEO)

    def test_corrupt_metadata_is_not_silently_overwritten(self):
        self.library.mkdir()
        target = self.library/'library.json'
        target.write_text('{broken')
        r = self.call(**self.args())
        self.assertFalse(r['ok'])
        self.assertEqual(target.read_text(), '{broken')

    def test_existing_partial_file_is_preserved_when_exclusive_create_fails(self):
        self.library.mkdir()
        original = self.library/('a'*32+'.part')
        original.write_bytes(b'KEEP ORIGINAL')
        r = self.call(**self.args())
        self.assertFalse(r['ok'])
        self.assertEqual(original.read_bytes(), b'KEEP ORIGINAL')

    def test_symlink_destinations_and_traversal_ids_are_rejected(self):
        target = self.profile/'untouched'
        target.mkdir()
        self.library.symlink_to(target, target_is_directory=True)
        r = self.call(**self.args())
        self.assertFalse(r['ok'])
        self.assertEqual(list(target.iterdir()), [])
        self.library.unlink()
        r = self.call(**self.args(id='../untouched'))
        self.assertFalse(r['ok'])
        self.assertEqual(list(target.iterdir()), [])

    def test_modified_or_removed_file_is_not_playable(self):
        self.assertTrue(self.call(**self.args())['ok'])
        f = self.library/('a'*32+'.video')
        f.write_bytes(b'X'*len(VIDEO))
        self.assertFalse(self.call(**self.args(action='list'))['available'])
        f.unlink()
        self.assertFalse(self.call(**self.args(action='list'))['available'])

    def test_delete_only_removes_selected_owned_video(self):
        self.assertTrue(self.call(**self.args())['ok'])
        unrelated = self.library/'notes.txt'
        unrelated.write_text('keep')
        r = self.call(**self.args(action='erase'))
        self.assertTrue(r['ok'])
        self.assertEqual(r['items'], [])
        self.assertEqual(unrelated.read_text(), 'keep')

    def test_http_failures_and_redirect_loops_are_bounded(self):
        for route in ['/deny', '/redirect-loop']:
            with self.subTest(route=route):
                self.assertFalse(self.call(**self.args(route=route))['probe_ok'])
        with LOCK:
            self.assertLessEqual(sum(route == '/redirect-loop' for _, route, _ in REQUESTS), 18)


    def range_requests(self):
        with LOCK:
            return [h for method, route, h in REQUESTS if method == 'GET' and route.startswith('/range-')]

    def test_disconnect_resumes_with_validated_range_and_exact_video(self):
        r = self.call(**self.args(route='/range-drop'))
        self.assertTrue(r['ok'])
        rows = self.range_requests()
        self.assertEqual(len(rows), 2)
        self.assertEqual(rows[1]['If-Range'], '"fixture-v1"')
        self.assertTrue(rows[1]['Range'].startswith('bytes='))
        self.assertEqual((self.library/('a'*32+'.video')).read_bytes(), VIDEO*100)

    def test_multiple_disconnects_are_bounded_and_keep_exact_bytes(self):
        r = self.call(**self.args(route='/range-twice'))
        self.assertTrue(r['ok'])
        self.assertEqual(len(self.range_requests()), 3)
        self.assertEqual((self.library/('a'*32+'.video')).read_bytes(), VIDEO*100)

    def test_ignored_range_restarts_without_appending_a_second_file(self):
        r = self.call(**self.args(route='/range-ignore'))
        self.assertTrue(r['ok'])
        rows = self.range_requests()
        self.assertEqual(len(rows), 3)
        self.assertIn('Range', rows[1])
        self.assertNotIn('Range', rows[2])
        self.assertEqual((self.library/('a'*32+'.video')).read_bytes(), VIDEO*100)

    def test_invalid_content_range_never_publishes_or_changes_partial(self):
        r = self.call(**self.args(route='/range-bad'))
        self.assertFalse(r['ok'])
        partial = (self.library/('a'*32+'.part')).read_bytes()
        self.assertEqual(partial, (VIDEO*100)[:len(partial)])
        self.assertEqual(len(self.range_requests()), 2)
        self.assertFalse(r['available'])

    def test_changed_etag_discards_owned_partial_and_restarts(self):
        r = self.call(**self.args(route='/range-new-etag'))
        self.assertTrue(r['ok'])
        self.assertTrue(all('Range' not in h for h in self.range_requests()))
        body = VIDEO*100
        self.assertEqual((self.library/('a'*32+'.video')).read_bytes(), body[:-1]+bytes([body[-1]^1]))

    def test_absent_or_weak_validator_restarts_without_range(self):
        for route in ['/range-no-etag', '/range-weak']:
            with self.subTest(route=route):
                self.temp.cleanup()
                self.temp = tempfile.TemporaryDirectory(prefix='nuvio-range-no-validator-')
                self.profile = Path(self.temp.name)
                with LOCK:
                    REQUESTS.clear()
                r = self.call(**self.args(route=route))
                self.assertTrue(r['ok'])
                self.assertTrue(all('Range' not in h for h in self.range_requests()))

    def test_paused_download_survives_process_restart_and_resumes(self):
        url = self.base + '/range-slow?token=private-fixture-token'
        first = self.call(**self.args(url=url, pause_after=8192))
        self.assertFalse(first['ok'])
        self.assertEqual(first['items'][0]['status'], 'interrupted')
        saved = (self.library/('a'*32+'.part')).stat().st_size
        self.assertGreater(saved, 0)
        self.assertFalse(first['available'])
        raw = (self.library/'library.json').read_text()
        self.assertNotIn('private-fixture-token', raw)
        self.assertNotIn(self.base, raw)
        with LOCK:
            REQUESTS.clear()
        second = self.call(**self.args(url=url))
        self.assertTrue(second['ok'])
        rows = self.range_requests()
        self.assertEqual(rows[0]['Range'], f'bytes={saved}-')
        self.assertEqual((self.library/('a'*32+'.video')).read_bytes(), VIDEO*100)

    def test_different_source_query_never_appends_to_old_partial(self):
        first = self.call(**self.args(route='/range-slow?asset=one', pause_after=8192))
        self.assertFalse(first['ok'])
        with LOCK:
            REQUESTS.clear()
        self.assertTrue(self.call(**self.args(route='/range-slow?asset=two'))['ok'])
        self.assertNotIn('Range', self.range_requests()[0])

    def test_queue_reserves_quota_and_keeps_source_secrets_out_of_metadata(self):
        a = self.call(**self.args(action='enqueue', route='/file?token=queue-secret'))
        self.assertTrue(a['ok'])
        self.assertEqual(a['items'][0]['status'], 'queued')
        b = self.call(**self.args(action='enqueue', id='b'*32, quota=len(VIDEO)*2-1))
        self.assertFalse(b['ok'])
        self.assertEqual(len(b['items']), 1)
        self.assertNotIn('queue-secret', (self.library/'library.json').read_text())
        self.assertFalse(list(self.library.glob('*.part')))

    def test_saved_subtitles_reload_offline_private_and_profile_scoped(self):
        self.assertTrue(self.call(**self.args())['ok'])
        result = self.call(**self.args(action='save-subtitle', text=SRT))
        self.assertTrue(result['ok'])
        files = list(self.library.glob('*.subtitle'))
        self.assertEqual(len(files), 1)
        self.assertEqual(files[0].stat().st_mode & 0o777, 0o600)
        self.assertEqual(files[0].read_text(), SRT)
        offline = self.call(**self.args(action='subtitles', url=''))
        self.assertEqual(offline['subtitles'][0]['text'], SRT)
        other = self.profile/'another-profile'
        other.mkdir()
        self.assertEqual(self.call(**self.args(action='subtitles', profile=str(other), url=''))['subtitles'], [])
        self.assertNotIn(self.base, (self.library/'library.json').read_text())

    def test_subtitle_validation_size_quota_and_video_preservation(self):
        self.assertTrue(self.call(**self.args())['ok'])
        for text in ['<html>denied</html>', '', 'x'*(8*1024*1024+1)]:
            self.assertFalse(self.call(**self.args(action='save-subtitle', text=text))['ok'])
        self.assertFalse(self.call(**self.args(action='save-subtitle', text=SRT, quota=len(VIDEO)))['ok'])
        self.assertTrue(self.call(**self.args(action='decode'))['ok'])
        self.assertFalse(list(self.library.glob('*.subtitle')))

    def test_subtitle_corruption_and_symlinks_are_rejected_before_video_delete(self):
        self.assertTrue(self.call(**self.args())['ok'])
        self.assertTrue(self.call(**self.args(action='save-subtitle', text=SRT))['ok'])
        file = next(self.library.glob('*.subtitle'))
        file.write_text('X'*file.stat().st_size)
        self.assertEqual(self.call(**self.args(action='subtitles'))['subtitles'], [])
        file.unlink()
        keep = self.profile/'keep.txt'
        keep.write_text('untouched')
        file.symlink_to(keep)
        self.assertFalse(self.call(**self.args(action='erase'))['ok'])
        self.assertEqual(keep.read_text(), 'untouched')
        self.assertTrue((self.library/('a'*32+'.video')).exists())

    def test_subtitle_limit_and_delete_remove_only_owned_files(self):
        self.assertTrue(self.call(**self.args())['ok'])
        for i in range(4):
            self.assertTrue(self.call(**self.args(action='save-subtitle', text=SRT+str(i)))['ok'])
        self.assertFalse(self.call(**self.args(action='save-subtitle', text=SRT+'fifth'))['ok'])
        self.assertTrue(self.call(**self.args(action='erase'))['ok'])
        self.assertFalse(list(self.library.glob('*.subtitle')))
        self.assertFalse(list(self.library.glob('*.video')))


if __name__ == '__main__':
    unittest.main(verbosity=2)
