#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/usenet"
mkdir -p "$B"
${HOST_CXX:-g++} -std=c++20 -O1 -DPLATFORM_PS5_NATIVE=1 -I"$R/gl" -c "$R/gl/download_files.cpp" -o "$B/native-settings-files.o"
${HOST_CXX:-g++} -std=c++20 -O1 -g -pthread -ffunction-sections -fdata-sections \
 -I"$R/src" -I"$R/third_party" "$R/tests/usenet_settings_host.cpp" "$R/src/usenet.cpp" \
 "$R/src/feature_http.cpp" "$R/src/util.cpp" "$B/native-settings-files.o" \
 -Wl,--gc-sections -Wl,--wrap=fstat -Wl,--wrap=lstat \
 $(pkg-config --cflags --libs libcurl) -o "$B/settings-host"
"$B/settings-host"
