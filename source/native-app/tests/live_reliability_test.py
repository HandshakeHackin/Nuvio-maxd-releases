import http.server
import subprocess
import sys
import threading

requests = []
class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass
    def do_HEAD(self):
        requests.append(self.path)
        status = int(self.path.split('/')[1].split('?')[0])
        self.send_response(status)
        if status == 302:
            self.send_header('Location', '/unexpected-redirect')
        self.send_header('Content-Length', '999999999')
        self.end_headers()
    def do_GET(self):
        raise AssertionError('Health checks must not download content')

server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
thread = threading.Thread(target=server.serve_forever, daemon=True)
thread.start()
try:
    subprocess.run([sys.argv[1], f'http://127.0.0.1:{server.server_port}'], check=True, timeout=30)
    assert len(requests) == 6 and not any('unexpected' in path for path in requests)
    print('Real HEAD transport: 6 statuses, no response downloads or redirect requests passed')
finally:
    server.shutdown()
    server.server_close()
