#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/usenet"
mkdir -p "$B"
python3 - "$R" "$B" <<'PY'
from pathlib import Path
import sys
r,b=map(Path,sys.argv[1:])
(b/'session_usenet.cpp').write_text((r/'gl/session_usenet.cpp').read_text().replace('#include "session.hpp"','#include "usenet_session_boundary.hpp"'))
PY
${HOST_CXX:-g++} -std=c++20 -O1 -g -pthread -ffunction-sections -fdata-sections -Wl,--gc-sections \
 -I"$R/tests" -I"$R/ui" -I"$R/src" -I"$R/third_party" \
 "$R/tests/usenet_session_host.cpp" "$B/session_usenet.cpp" \
 "$R/src/"{usenet,usenet_data,usenet_runtime,feature_http,http,util}.cpp "$R/gl/download_files.cpp" \
 $(pkg-config --cflags --libs openssl libcurl expat zlib) -o "$B/session-host"
"$B/session-host"
