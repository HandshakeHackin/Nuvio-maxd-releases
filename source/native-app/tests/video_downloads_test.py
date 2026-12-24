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
        self.temp = tempfile.TemporaryDirectory(prefix='nuvio-offline-test-')
        self.profile = Path(self.temp.name)
        with LOCK:
            REQUESTS.clear()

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
        self.assertEqual(r['items'][0]['status'], 'failed')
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
        self.assertFalse(list(self.library.glob('*.part')))

    def test_profiles_do_not_share_files_or_library(self):
        self.assertTrue(self.call(**self.args())['ok'])
        other = self.profile/'other-profile'
        other.mkdir()
        r = self.call(**self.args(action='list', profile=str(other)))
        self.assertEqual(r['items'], [])
        self.assertFalse(r['available'])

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


if __name__ == '__main__':
    unittest.main(verbosity=2)
