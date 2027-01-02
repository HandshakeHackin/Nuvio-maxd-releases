#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/usenet"
mkdir -p "$B"
${HOST_CXX:-g++} -std=c++20 -O1 -g -Wall -Wextra -Werror -pthread -ffunction-sections -fdata-sections -Wl,--gc-sections \
 -I"$R/src" -I"$R/third_party" "$R/tests/usenet_data_host.cpp" \
 "$R/src/"{usenet,usenet_data,usenet_runtime,feature_http,http,util}.cpp "$R/gl/download_files.cpp" \
 $(pkg-config --cflags --libs openssl libcurl expat zlib) -o "$B/data-host"
"$B/data-host"
${HOST_CXX:-g++} -std=c++20 -O1 -g -Wall -Wextra -Werror -pthread -ffunction-sections -fdata-sections -Wl,--gc-sections \
 -I"$R/src" -I"$R/third_party" "$R/tests/usenet_host.cpp" \
 "$R/src/"{usenet,usenet_data,usenet_runtime,feature_http,http,util}.cpp "$R/gl/download_files.cpp" \
 $(pkg-config --cflags --libs openssl libcurl expat zlib) -o "$B/usenet-host"
python3 "$R/tests/usenet_test.py" "$B/usenet-host"
