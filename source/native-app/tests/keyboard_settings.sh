#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/keyboard-settings"
mkdir -p "$B"
python3 - "$R" "$B" <<'PY'
from pathlib import Path
import sys
r,b=map(Path,sys.argv[1:])
(b/'session.cpp').write_text((r/'gl/session_keyboard.cpp').read_text().replace('#include "session.hpp"','#include "keyboard_settings_boundary.hpp"'))
PY
${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -Wno-misleading-indentation -ffunction-sections -fdata-sections -I"$R/tests" -I"$R/ui" -I"$R/src" -I"$R/third_party" -I"$R/third_party/hui/src" "$R/tests/keyboard_settings_host.cpp" "$B/session.cpp" "$R/src/util.cpp" -Wl,--gc-sections -o "$B/host"
"$B/host"
