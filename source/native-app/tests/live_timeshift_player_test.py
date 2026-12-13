import http.server
from pathlib import Path
import subprocess
import sys
import threading
import time

root = Path(sys.argv[1])
fixture = root/'test-output/timeshift-live.ts'
subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-f', 'lavfi', '-i',
                'testsrc2=size=320x180:rate=12', '-f', 'lavfi', '-i', 'sine=frequency=440:sample_rate=48000',
                '-t', '50', '-c:v', 'libx264', '-preset', 'ultrafast', '-bf', '0', '-g', '12',
                '-b:v', '500k', '-minrate', '500k', '-maxrate', '500k', '-bufsize', '1000k',
                '-c:a', 'aac', '-muxrate', '800k', '-f', 'mpegts', str(fixture)], check=True)
body = fixture.read_bytes()
connections = []
class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass
    def do_GET(self):
        connections.append(self.path)
        self.send_response(200)
        self.send_header('Content-Type', 'video/mp2t')
        self.end_headers()
        start = time.monotonic()
        # No Content-Length/Range support: a genuinely unseekable live input.
        try:
            for offset in range(0, len(body), 188*50):
                self.wfile.write(body[offset:offset+188*50])
                self.wfile.flush()
                delay = (offset+188*50)/100000 - (time.monotonic()-start)
                if delay > 0:
                    time.sleep(delay)
        except (BrokenPipeError, ConnectionResetError):
            pass
server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
threading.Thread(target=server.serve_forever, daemon=True).start()
try:
    subprocess.run([str(root/'test-output/live-timeshift-player-host'), f'http://127.0.0.1:{server.server_port}'], check=True, timeout=65)
    assert connections == ['/live.ts'], connections
    print('HTTP fixture confirms one upstream connection across pause, rewind and go-live')
finally:
    server.shutdown()
    server.server_close()
