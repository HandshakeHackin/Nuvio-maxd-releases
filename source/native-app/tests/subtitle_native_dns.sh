#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
source "$ROOT/tests/host_curl.sh"
mkdir -p "$ROOT/test-output"
read -r -a curl_libs <<< "$("$NUVIO_TEST_CURL_PREFIX/bin/curl-config" --static-libs)"
${HOST_CXX:-g++} -std=c++20 -O1 -g -Wall -Wextra -Werror -pthread -DPLATFORM_PS5_NATIVE=1 \
    -I"$NUVIO_TEST_CURL_PREFIX/include" -I"$ROOT/src" -I"$ROOT/third_party" \
    "$ROOT/tests/subtitle_native_dns_host.cpp" "${NUVIO_SUBTITLE_HTTP_SOURCE:-$ROOT/src/http.cpp}" "$ROOT/src/util.cpp" \
    "${curl_libs[@]}" -Wl,--wrap=curl_easy_perform,--wrap=pthread_create \
    -o "${NUVIO_SUBTITLE_NATIVE_BINARY:-$ROOT/test-output/subtitle-native-dns-host}"
python3 "$ROOT/tests/subtitle_native_dns_test.py"
