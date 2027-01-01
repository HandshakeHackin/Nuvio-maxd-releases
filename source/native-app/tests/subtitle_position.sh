#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/subtitle-position"
mkdir -p "$B"
python3 - "$R" "$B" <<'PY'
from pathlib import Path
import sys
r,b=map(Path,sys.argv[1:])
(b/'session.cpp').write_text((r/'gl/session_subtitle_position.cpp').read_text().replace('#include "session.hpp"','#include "subtitle_position_boundary.hpp"'))
PY
${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -I"$R/tests" -I"$R/gl" -I"$R/ui" -I"$R/src" -I"$R/third_party" "$R/tests/subtitle_position_host.cpp" "$B/session.cpp" -o "$B/host"
"$B/host"
${HOST_CC:-cc} -std=c11 -O1 -Wall -Wextra -Werror -DNUVIO_TEST_VLC_SUBTITLE_BOUNDARY=1 -I"$R/tests" -c "$R/src/vlc_subtitle_position.c" -o "$B/vlc-position.o"
${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -I"$R/tests" "$R/tests/vlc_subtitle_position_host.cpp" "$B/vlc-position.o" -o "$B/vlc-host"
"$B/vlc-host"
