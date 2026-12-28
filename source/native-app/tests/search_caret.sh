#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
mkdir -p "$R/test-output/search-caret"
${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -DHAVE_FRIBIDI \
 -I"$R/ui" -I"$R/src" -I"$R/third_party/hui/src" $(pkg-config --cflags fribidi) \
 "$R/tests/search_caret_host.cpp" "$R/src/bidi.cpp" $(pkg-config --libs fribidi) -o "$R/test-output/search-caret/host"
"$R/test-output/search-caret/host"
