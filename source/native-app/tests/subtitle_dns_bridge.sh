#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/subtitle-dns-bridge"
mkdir -p "$B"
${HOST_CC:-gcc} -O1 -Wall -Wextra -Werror $(pkg-config --cflags libcurl) -c "$R/native/subtitle_dns.c" -o "$B/bridge.o"
${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -pthread $(pkg-config --cflags libcurl) \
    "$R/tests/subtitle_dns_bridge_host.cpp" "$B/bridge.o" -o "$B/host"
"$B/host"
if [[ -n ${PS5_PAYLOAD_SDK:-} ]]; then
    "$PS5_PAYLOAD_SDK/bin/prospero-clang" -O1 -I"$PS5_PAYLOAD_SDK/target/user/homebrew/include" \
        -c "$R/native/subtitle_dns.c" -o "$B/bridge-ps5.o"
    ${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -pthread $(pkg-config --cflags libcurl) \
        "$R/tests/subtitle_dns_bridge_host.cpp" "$B/bridge-ps5.o" -o "$B/target-abi"
    "$B/target-abi"
fi
