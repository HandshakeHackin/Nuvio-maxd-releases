#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
mkdir -p "$R/test-output"
${HOST_CXX:-g++} -std=c++20 -O1 -g -Wall -Wextra -Werror -pthread -I"$R/src" -I"$R/third_party" \
 "$R/tests/live_reliability_host.cpp" "$R/src/live_timeshift.cpp" "$R/src/connection_health.cpp" "$R/src/feature_http.cpp" "$R/src/live_tv.cpp" "$R/src/http.cpp" "$R/src/util.cpp" \
 $(pkg-config --cflags --libs libavcodec libavutil libcurl openssl) -o "$R/test-output/live-reliability-host"
python3 "$R/tests/live_reliability_test.py" "$R/test-output/live-reliability-host"
