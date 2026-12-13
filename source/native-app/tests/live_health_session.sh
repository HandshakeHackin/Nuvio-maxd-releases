#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/live-health-session"
mkdir -p "$B/profile"
python3 - "$R" "$B" <<'PY'
from pathlib import Path
import sys
r,b=map(Path,sys.argv[1:]);s=(r/'gl/session_live_health.cpp').read_text()
(b/'session.cpp').write_text(s.replace('#include "session.hpp"','#include "live_health_session_boundary.hpp"'))
PY
${HOST_CXX:-g++} -std=c++20 -O1 -g -Wall -Wextra -Werror -pthread -ffunction-sections -fdata-sections -Wl,--gc-sections \
 -I"$R/tests" -I"$R/gl" -I"$R/src" -I"$R/ui" -I"$R/third_party" -I"$R/third_party/hui/src" \
 "$B/session.cpp" "$R/tests/live_health_session_host.cpp" "$R/src/connection_health.cpp" "$R/src/config_backup.cpp" "$R/src/diagnostics.cpp" "$R/src/feature_http.cpp" "$R/src/live_tv.cpp" "$R/src/http.cpp" "$R/src/util.cpp" \
 $(pkg-config --cflags --libs libcurl openssl) -o "$B/session-host"
"$B/session-host" "$B/profile"
