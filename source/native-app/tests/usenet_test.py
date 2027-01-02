"""Actual NNTP + Newznab + HTTP range playback; no public accounts/content."""
import contextlib,hashlib,http.client,http.server,json,os,socket,socketserver,ssl,struct,subprocess,sys,tempfile,threading,time,unittest,urllib.parse,zlib
from pathlib import Path
binary=Path(sys.argv.pop(1)).resolve()
VIDEO=(bytes(range(256))*4096)+b'end-of-video'
ARTICLES={}
REQUESTS=[]
def yenc(data,name,part,begin,total):
    encoded=bytearray()
    for c in data:
        c=(c+42)&255
        if c in (0,9,10,13,61):encoded.append(61);c=(c+64)&255
        encoded.append(c)
    lines=[]
    # Wrap on decoded-byte boundaries so an escape is never split.
    line=bytearray();i=0
    while i<len(encoded):
        n=2 if encoded[i]==61 else 1
        if len(line)+n>128:
            lines.append(bytes(line));line.clear()
        line.extend(encoded[i:i+n]);i+=n
    if line:lines.append(bytes(line))
    lines=[b'.'+s if s.startswith(b'.') else s for s in lines]
    start=f'=ybegin part={part} line=128 size={total} name={name}\r\n=ypart begin={begin+1} end={begin+len(data)}\r\n'.encode()
    return start+b'\r\n'.join(lines)+f'\r\n=yend size={len(data)} part={part} pcrc32={zlib.crc32(data):08x}\r\n'.encode()
def fixture(files):
    ARTICLES.clear();rows=[]
    from xml.sax.saxutils import escape
    for i,(name,data) in enumerate(files):
        segments=[]
        for n,at in enumerate(range(0,len(data),65536),1):
            key=f'{i}-{n}@fixture';ARTICLES[key]=yenc(data[at:at+65536],name,n,at,len(data))
            segments.append(f'<segment bytes="65536" number="{n}">{key}</segment>')
        rows.append(f'<file subject="&quot;{escape(name)}&quot;"><segments>'+''.join(segments)+'</segments></file>')
    return ('<!DOCTYPE nzb PUBLIC "-//newzBin//DTD NZB 1.1//EN" "https://example.invalid/nzb.dtd"><nzb xmlns="http://www.newzbin.com/DTD/2003/nzb">'+''.join(rows)+'</nzb>').encode()
class NNTP(socketserver.StreamRequestHandler):
    def handle(self):
        self.request.settimeout(5)
        self.wfile.write(b'200 fixture\r\n');authorized=False;user=False
        while True:
            try:line=self.rfile.readline(4096).decode().strip()
            except (OSError,UnicodeError):return
            if not line:return
            if line.startswith('AUTHINFO USER '):
                user=line=='AUTHINFO USER fixture';self.wfile.write(b'381 password\r\n')
            elif line.startswith('AUTHINFO PASS '):
                authorized=user and line=='AUTHINFO PASS fixture-secret'
                self.wfile.write(b'281 accepted\r\n' if authorized else b'481 rejected\r\n')
            elif line.startswith('BODY <') and line.endswith('>'):
                if not authorized:self.wfile.write(b'480 authenticate\r\n');continue
                key=line[6:-1];REQUESTS.append((self.server.missing,key))
                if self.server.slow:time.sleep(3)
                if self.server.missing or key not in ARTICLES:self.wfile.write(b'430 missing\r\n')
                else:self.wfile.write(b'222 body\r\n'+ARTICLES[key]+b'.\r\n')
            else:self.wfile.write(b'500 unsupported\r\n')
class TCP(socketserver.ThreadingTCPServer):
    allow_reuse_address=True
    daemon_threads=True
class Indexer(http.server.BaseHTTPRequestHandler):
    def log_message(self,*args):pass
    def do_GET(self):
        q=urllib.parse.urlsplit(self.path)
        if q.path=='/api':
            params=urllib.parse.parse_qs(q.query)
            assert params.get('apikey')==['indexer-secret']
            if params.get('t')==['caps']:body=b'<caps/>'
            else:
                assert params.get('imdbid')==['1234567']
                body=b'<rss><channel><item><title>Fixture film</title><enclosure type="application/x-nzb" url="/nzb" length="1000"/></item></channel></rss>'
        elif q.path=='/nzb':body=self.server.nzb
        else:self.send_error(404);return
        self.send_response(200);self.send_header('Content-Length',str(len(body)));self.end_headers();self.wfile.write(body)
@contextlib.contextmanager
def running(server):
    thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
    try:yield server
    finally:server.shutdown();server.server_close();thread.join()
def rar4(data,name='film.mkv',method=0x30,flags=0,unpacked=None):
    name=name.encode()
    body=bytes([0x74])+struct.pack('<HHII',0x8000|flags,32+len(name),len(data),len(data) if unpacked is None else unpacked)+b'\x03'+struct.pack('<II',zlib.crc32(data),0)+b'\x14'+bytes([method])+struct.pack('<H',len(name))+struct.pack('<I',0)+name
    return b'Rar!\x1a\x07\x00'+struct.pack('<H',zlib.crc32(body)&65535)+body+data
def vint(n):
    out=bytearray()
    while True:
        c=n&127;n>>=7;out.append(c|(128 if n else 0))
        if not n:return bytes(out)
def rar5(data,name='film.mkv'):
    # File block with stored compression method.
    body=vint(2)+vint(2)+vint(len(data))+vint(4)+vint(len(data))+vint(0)+struct.pack('<I',zlib.crc32(data))+vint(0)+vint(0)+vint(len(name))+name.encode()
    header=vint(len(body))+body
    return b'Rar!\x1a\x07\x01\x00'+struct.pack('<I',zlib.crc32(header))+header+data
class Integration(unittest.TestCase):
    def setUp(self):
        REQUESTS.clear()
        self.dir=tempfile.TemporaryDirectory();self.addCleanup(self.dir.cleanup);self.root=Path(self.dir.name)
    def run_media(self,files,expected=VIDEO,failover=False,error=None,profile=False,cancel=False,decode=False):
        nzb=fixture(files)
        first=TCP(('127.0.0.1',0),NNTP);first.missing=failover;first.slow=cancel
        second=TCP(('127.0.0.1',0),NNTP);second.missing=False;second.slow=False
        web=http.server.ThreadingHTTPServer(('127.0.0.1',0),Indexer);web.nzb=nzb
        with running(first),running(second),running(web):
            providers=[dict(host='127.0.0.1',port=first.server_address[1],tls=False,user='fixture',password='fixture-secret')]
            if failover:providers.append(dict(providers[0],port=second.server_address[1],priority=2))
            config=dict(enabled=True,accepted=True,providers=providers,indexers=[dict(url=f'http://127.0.0.1:{web.server_port}',key='indexer-secret')])
            path=self.root/'usenet.json';path.write_text(json.dumps(config))
            proc=subprocess.Popen([str(binary),str(path),'cancel-open' if cancel else 'play'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
            try:
                line=proc.stdout.readline().strip()
                while line.startswith('[nuvio]'):line=proc.stdout.readline().strip()
                if error:
                    self.assertIn(error,line);self.assertEqual(proc.wait(timeout=15),0);return
                self.assertTrue(line.startswith('http://127.0.0.1:'),line)
                url,size=line.split();self.assertEqual(int(size),len(expected));u=urllib.parse.urlsplit(url)
                def req(method='GET',range=None,path=None):
                    c=http.client.HTTPConnection(u.hostname,u.port,timeout=20)
                    c.request(method,path or u.path,headers={'Range':range} if range else {})
                    r=c.getresponse();status=r.status;headers=dict(r.getheaders());body=r.read();c.close();return status,headers,body
                self.assertEqual(req('HEAD')[0],200)
                status,headers,body=req(range='bytes=65520-131100')
                self.assertEqual(status,206);self.assertEqual(body,expected[65520:131101])
                self.assertEqual(headers['Content-Range'],f'bytes 65520-131100/{len(expected)}')
                self.assertEqual(req(range='bytes=-17')[2],expected[-17:])
                self.assertEqual(req(range=f'bytes={len(expected)}-')[0],416)
                self.assertEqual(req(range='bytes=1-3,8-9')[0],416)
                self.assertEqual(req(path='/wrong-token')[0],404)
                self.assertEqual(req()[2],expected)
                if decode:
                    decoded=subprocess.run(['ffmpeg','-v','error','-i',url,'-map','0:v:0','-f','null','-'],capture_output=True,timeout=30)
                    self.assertEqual(decoded.returncode,0,decoded.stderr.decode())
                if failover:
                    self.assertTrue(any(m for m,_ in REQUESTS));self.assertTrue(any(not m for m,_ in REQUESTS))
                proc.stdin.write('profile\n' if profile else 'stop\n');proc.stdin.flush()
                self.assertEqual(proc.stdout.readline().strip(),'STOPPED');self.assertEqual(proc.wait(timeout=15),0)
                with self.assertRaises(OSError):
                    socket.create_connection((u.hostname,u.port),timeout=1)
                saved=(self.root/'usenet.json.saved')
                self.assertEqual(saved.stat().st_mode&0o777,0o600)
            finally:
                if proc.poll() is None:proc.kill()
                proc.communicate(timeout=5)
    def test_direct_seek_crc_dot_unstuff_and_profile_stop(self):
        self.run_media([('film.mkv',VIDEO)],profile=True)
    def test_missing_article_fails_over_to_second_provider(self):
        self.run_media([('film.mkv',VIDEO)],failover=True)
    def test_cancellation_stops_article_read(self):
        self.run_media([('film.mkv',VIDEO)],cancel=True,error='cancelled')
    def test_real_video_decodes_through_nntp_and_loopback(self):
        video=self.root/'fixture.mp4'
        subprocess.run(['ffmpeg','-v','error','-f','lavfi','-i','testsrc2=size=320x180:rate=24','-t','5','-an','-c:v','libx264','-preset','ultrafast','-b:v','1M','-pix_fmt','yuv420p','-movflags','+faststart','-y',str(video)],check=True)
        data=video.read_bytes();self.assertGreater(len(data),131101)
        self.run_media([('film.mp4',data)],expected=data,decode=True)
    def test_stored_rar4(self):
        self.run_media([('film.rar',rar4(VIDEO))])
    def test_stored_rar5(self):
        self.run_media([('film.rar',rar5(VIDEO))])
    def test_split_stored_rar4(self):
        mid=700000
        self.run_media([('film.part1.rar',rar4(VIDEO[:mid],flags=2,unpacked=len(VIDEO))),('film.part2.rar',rar4(VIDEO[mid:],flags=1,unpacked=len(VIDEO)))])
    def test_classic_rar4_volume_order(self):
        mid=700000
        self.run_media([('film.rar',rar4(VIDEO[:mid],flags=2,unpacked=len(VIDEO))),('film.r00',rar4(VIDEO[mid:],flags=1,unpacked=len(VIDEO)))])
    def test_incomplete_volume_rejected(self):
        self.run_media([('film.part1.rar',rar4(VIDEO[:500000],flags=2,unpacked=len(VIDEO)))],error='incomplete')
    def test_compressed_archive_explained(self):
        self.run_media([('film.rar',rar4(VIDEO,method=0x33))],error='Compressed RAR')
    def test_password_archive_explained(self):
        self.run_media([('film.rar',rar4(VIDEO,flags=4))],error='Password-protected')
    def test_tls_certificate_verified(self):
        cert=self.root/'cert.pem';key=self.root/'key.pem'
        subprocess.run(['openssl','req','-x509','-newkey','rsa:2048','-nodes','-keyout',str(key),'-out',str(cert),'-days','1','-subj','/CN=localhost','-addext','subjectAltName=DNS:localhost'],check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
        server=TCP(('127.0.0.1',0),NNTP);server.missing=False;server.slow=False
        ctx=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER);ctx.load_cert_chain(cert,key);server.socket=ctx.wrap_socket(server.socket,server_side=True)
        with running(server):
            cfg=dict(enabled=True,accepted=True,providers=[dict(host='localhost',port=server.server_address[1],tls=True,user='fixture',password='fixture-secret')],indexers=[dict(url='https://unused.test',key='unused')])
            path=self.root/'tls.json';path.write_text(json.dumps(cfg))
            bad=subprocess.check_output([str(binary),str(path),'test-provider'],text=True)
            self.assertIn('TLS verification failed',bad)
            good=subprocess.check_output([str(binary),str(path),'test-provider',str(cert)],text=True)
            self.assertEqual(good.strip().splitlines()[-1],'OK')
if __name__=='__main__':unittest.main()
