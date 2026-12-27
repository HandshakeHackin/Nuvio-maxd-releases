#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/trailer-options"
mkdir -p "$B"
python3 - "$R" "$B" <<'PY'
from pathlib import Path
import sys
r,b=map(Path,sys.argv[1:])
(b/'session.cpp').write_text((r/'gl/session_trailer_options.cpp').read_text().replace('#include "session.hpp"','#include "trailer_options_boundary.hpp"'))
PY
${HOST_CC:-gcc} -O2 -c "$R/third_party/qrcodegen.c" -o "$B/qr.o"
${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -ffunction-sections -fdata-sections -I"$R/tests" -I"$R/ui" -I"$R/src" -I"$R/third_party" -I"$R/third_party/hui/src" "$R/tests/trailer_options_host.cpp" "$B/session.cpp" "$R/src/trailers.cpp" "$R/src/util.cpp" "$B/qr.o" -Wl,--gc-sections -o "$B/host"
"$B/host" "$B/scenes.json"
