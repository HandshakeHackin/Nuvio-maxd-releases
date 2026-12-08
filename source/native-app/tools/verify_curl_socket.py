"""Verify the native curl socket-open path actually reaches the PS5 shim."""
from pathlib import Path
import os,re,subprocess,sys
binary=Path(sys.argv[1])
objdump=str(Path(os.environ['LLVM_NM']).with_name('llvm-objdump'))
caller=subprocess.check_output([objdump,'-d','--disassemble-symbols=cf_socket_open',str(binary)],text=True)
shim=subprocess.check_output([objdump,'-d','--disassemble-symbols=__wrap_curlx_nonblock',str(binary)],text=True)
assert '<__wrap_curlx_nonblock>' in caller,'curl socket-open bypasses the PS5 nonblocking shim'
assert '<__wrap_curlx_nonblock>:' in shim,'PS5 nonblocking shim missing'
assert '<__wrap_fcntl>' not in shim,'PS5 shim still depends on fcntl'
print('Native curl socket-open uses the direct PS5 nonblocking shim')
dns_object=Path(sys.argv[2])
# SDK imports use indirect GOT calls in the linked image. Verify the matching
# object's named relocations, then require its live caller in the final image.
dns=subprocess.check_output([objdump,'-dr','--disassemble-symbols=console_curl_resolve_ipv4',str(dns_object)],text=True)
assert 'sceNetResolverStartNtoa' in dns,'Native subtitle DNS bypasses the console resolver'
assert 'pthread_create' not in dns and 'getaddrinfo' not in dns,'Subtitle DNS still allocates a resolver worker'
calls=subprocess.check_output([objdump,'-d',str(binary)],text=True)
assert re.search(r'\bcall\w*\s+[^\n]*<console_curl_resolve_ipv4>',calls),'Subtitle HTTP does not call the console DNS route'
print('Native subtitle HTTP calls the bounded console resolver without a curl DNS worker')
