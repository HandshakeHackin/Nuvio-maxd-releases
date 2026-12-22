"""Real TLS with curl's actual resolver threads unavailable, including a cold CDN."""
import gzip
import http.server
import os
from pathlib import Path
import ssl
import subprocess
import tempfile
import threading
import time

ROOT = Path(__file__).resolve().parents[1]
BINARY = Path(os.environ.get('NUVIO_SUBTITLE_NATIVE_BINARY', ROOT / 'test-output/subtitle-native-dns-host'))
CAPTION = b'1\n00:00:01,000 --> 00:00:03,000\nCaption\n'
SOURCE, CDN = 'subtitles.private.invalid', 'cdn.private.invalid'


class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def do_GET(self):
        path = self.path.split('?', 1)[0]
        if path == '/media':
            self.send_response(206)
            self.send_header('Content-Length', '1638400')
            self.send_header('Content-Range', 'bytes 0-1638399/1638400')
            self.end_headers()
            for _ in range(100):
                self.wfile.write(b'v' * 16384)
                self.wfile.flush()
                time.sleep(.02)
            return
        if path in ('/cross-host', '/auth-redirect', '/relative', '/unsafe-redirect', '/redirect-limit'):
            if path == '/auth-redirect' and not self.headers.get('Authorization'):
                self.send_response(401)
                self.send_header('Content-Length', '0')
                self.end_headers()
                return
            target = f'https://{CDN}:{self.server.server_port}/caption?private=do-not-log'
            if path == '/relative':
                target = '/caption?private=do-not-log'
            elif path == '/unsafe-redirect':
                target = 'file:///private-subtitle-fixture'
            elif path == '/redirect-limit':
                target = '/redirect-limit?private=do-not-log'
            self.send_response(302)
            self.send_header('Location', target)
            self.send_header('Content-Length', '0')
            self.end_headers()
            return
        # Credentials from the original source must not follow it to the CDN.
        status = 403 if self.headers.get('Host', '').startswith(CDN) and self.headers.get('Authorization') else 200
        if path == '/error':
            status = 503
        if path == '/stall':
            time.sleep(3)
        raw = b'x' * (9 * 1024 * 1024) if path == '/oversized' else CAPTION
        body = gzip.compress(raw)
        self.send_response(status)
        self.send_header('Content-Encoding', 'gzip')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        try:
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError, ssl.SSLError):
            pass


class Server(http.server.ThreadingHTTPServer):
    daemon_threads = True

    def get_request(self):
        sock, addr = super().get_request()
        return self.context.wrap_socket(sock, server_side=True), addr

    def handle_error(self, *_):
        pass  # Deliberately untrusted certificates and cancelled transfers.


with tempfile.TemporaryDirectory(prefix='nuvio-native-subtitles-') as directory:
    temp = Path(directory)
    cert, key, wrong_ca = temp / 'ca.pem', temp / 'key.pem', temp / 'wrong.pem'
    for output, private in [(cert, key), (wrong_ca, temp / 'wrong-key.pem')]:
        subprocess.run(['openssl', 'req', '-x509', '-newkey', 'rsa:2048', '-nodes', '-days', '1',
                        '-keyout', str(private), '-out', str(output), '-subj', f'/CN={SOURCE}',
                        '-addext', f'subjectAltName=DNS:{SOURCE},DNS:{CDN}'],
                       check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    server = Server(('127.0.0.1', 0), Handler)
    server.context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    server.context.load_cert_chain(cert, key)
    names = []
    server.context.set_servername_callback(lambda _, name, __: names.append(name))
    worker = threading.Thread(target=server.serve_forever, daemon=True)
    worker.start()
    env = dict(os.environ, NO_PROXY='*', no_proxy='*')
    cases = [('blocked-worker', '/caption'), ('busy-playback', '/caption'), ('cross-host', '/cross-host'), ('relative', '/relative'),
             ('auth-redirect', '/auth-redirect'), ('dns-retry', '/caption'), ('connect-retry', '/caption'),
             ('dns-failure', '/caption'), ('pre-cancel', '/caption'), ('cancel-dns', '/caption'),
             ('cancel-transfer', '/stall'), ('bad-ca', '/caption'), ('bad-host', '/caption'),
             ('http-error', '/error'), ('unsafe-redirect', '/unsafe-redirect'),
             ('redirect-limit', '/redirect-limit'), ('oversized', '/oversized')]
    if os.environ.get('NUVIO_SUBTITLE_BASELINE_ONLY'):
        cases = cases[:1]
    try:
        for mode, path in cases:
            host = 'wrong.private.invalid' if mode == 'bad-host' else SOURCE
            auth = 'user:private-credential@' if mode == 'auth-redirect' else ''
            url = f'https://{auth}{host}:{server.server_port}{path}?private=do-not-log'
            try:
                result = subprocess.run([str(BINARY), mode, url, str(wrong_ca if mode == 'bad-ca' else cert)],
                                        env=env, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=10)
            except subprocess.TimeoutExpired as error:
                if os.environ.get('NUVIO_SUBTITLE_BASELINE_ONLY'):
                    print((error.stdout or b'').decode(), end='', flush=True)
                    print('BASELINE: subtitle request blocked beyond 10 seconds after curl resolver pthread creation was denied', flush=True)
                    raise SystemExit(1)
                raise
            print(result.stdout, end='', flush=True)
            assert all(secret not in result.stdout for secret in [SOURCE, CDN, 'private-credential', 'do-not-log']), 'Private subtitle data in diagnostics'
            assert result.returncode == 0, f'Native DNS case failed: {mode}'
        if not os.environ.get('NUVIO_SUBTITLE_BASELINE_ONLY'):
            assert SOURCE in names and CDN in names and '127.0.0.1' not in names, 'Original hostname was not retained for TLS SNI'
            print('Native subtitle HTTPS: 17 cases passed; six playback transfers, original-host SNI and private diagnostics verified')
    finally:
        server.shutdown()
        server.server_close()
        worker.join(timeout=2)
