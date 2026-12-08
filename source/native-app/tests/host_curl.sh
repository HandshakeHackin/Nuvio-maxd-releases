#!/usr/bin/env bash
# A real threaded curl, pinned to the app source, so pthread-create failure is
# exercised in curl itself rather than replacing its transfer result in a mock.
set -euo pipefail
curl_test_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
mapfile -t curl_test_pin < <(python3 - "$curl_test_root" <<'PY'
import hashlib,json,sys
from pathlib import Path
r=Path(sys.argv[1]);p=json.loads((r/'dependencies.json').read_text())['maintenanceLibraries']['sources']['curl']
print(p['archive']);print(p['url']);print(p['sha256'])
print(hashlib.sha256((r/'tests/host_curl.sh').read_bytes()+json.dumps(p,sort_keys=True).encode()).hexdigest()[:20])
PY
)
curl_test_cache=${NUVIO_HOST_CURL_CACHE:-$curl_test_root/test-output/host-curl}/${curl_test_pin[3]}
curl_test_prefix=$curl_test_cache/install
mkdir -p "$curl_test_cache"
curl_test_archive=$curl_test_cache/${curl_test_pin[0]}
if [[ ! -f "$curl_test_archive" ]]; then
    if [[ -n ${NUVIO_HOST_CURL_ARCHIVE:-} ]]; then
        cp "$NUVIO_HOST_CURL_ARCHIVE" "$curl_test_archive"
    else
        curl --fail --location --proto '=https' --tlsv1.2 --max-time 120 "${curl_test_pin[1]}" -o "$curl_test_archive"
    fi
fi
python3 - "$curl_test_archive" "${curl_test_pin[2]}" <<'PY'
import hashlib,sys
assert hashlib.sha256(open(sys.argv[1],'rb').read()).hexdigest()==sys.argv[2],'Host curl archive checksum mismatch'
PY
if [[ ! -f "$curl_test_prefix/lib/libcurl.a" ]]; then
    mkdir -p "$curl_test_cache/source" "$curl_test_cache/build"
    tar -xf "$curl_test_archive" -C "$curl_test_cache/source" --strip-components=1
    (
        cd "$curl_test_cache/build"
        env -u PKG_CONFIG_SYSROOT_DIR CC="${HOST_CC:-gcc}" CXX="${HOST_CXX:-g++}" CFLAGS=-O1 CPPFLAGS= LDFLAGS= \
            "$curl_test_cache/source/configure" --prefix="$curl_test_prefix" --disable-shared --enable-static \
            --disable-docs --disable-manual --with-openssl --with-zlib --enable-threaded-resolver \
            --without-libpsl --without-libidn2 --without-brotli --without-zstd --without-libssh2 \
            --without-libssh --without-librtmp --without-nghttp2 --without-nghttp3 --disable-ldap --disable-ldaps
        make -j"${JOBS:-3}"
        make install
    )
fi
python3 - "$curl_test_cache/build/lib/curl_config.h" <<'PY'
from pathlib import Path
import sys
assert '#define USE_RESOLV_THREADED 1' in Path(sys.argv[1]).read_text(),'Host curl is not using the real threaded resolver'
PY
export NUVIO_TEST_CURL_PREFIX=$curl_test_prefix
