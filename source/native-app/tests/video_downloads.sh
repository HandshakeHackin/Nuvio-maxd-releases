#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
mkdir -p "$R/test-output/downloads"
bash "$R/tests/download_storage.sh"
python3 - "$R" <<'PY'
from pathlib import Path
import sys
r=Path(sys.argv[1]);b=r/'test-output/downloads'
h=(r/'gl/session.hpp').read_text();a=h.index('    void downloads_load(');z=h.index('    void live_load();',a)
(b/'download_session_fields.hpp').write_text(h[a:z])
s=(r/'gl/session_downloads.cpp').read_text().replace('#include "session.hpp"','#include "download_session_boundary.hpp"')
(b/'session_downloads.cpp').write_text(s)
s=(r/'gl/session_browse.cpp').read_text();a=s.index('bool Session::saved_stream(');z=s.index('\nvoid Session::continue_press(',a)
(b/'saved_stream.cpp').write_text('#include "download_session_boundary.hpp"\nnamespace sx {\n'+s[a:z]+'\n}\n')
PY
${HOST_CXX:-g++} -std=c++20 -O1 -g -Wall -Wextra -Werror -pthread \
  -I"$R/test-output/downloads" -I"$R/tests" -I"$R/ui" -I"$R/third_party/hui/src" -I"$R/gl" -I"$R/src" -I"$R/third_party" \
  "$R/tests/video_downloads_host.cpp" "$R/gl/video_downloads.cpp" "$R/gl/download_storage.cpp" \
  "$R/tests/download_session_host.cpp" "$R/test-output/downloads/session_downloads.cpp" "$R/test-output/downloads/saved_stream.cpp" "$R/gl/sports_hub.cpp" \
  "$R/src/http.cpp" "$R/src/feature_http.cpp" "$R/src/util.cpp" \
  $(pkg-config --cflags --libs libcurl openssl libavformat libavcodec libavutil) \
  -o "$R/test-output/downloads/downloads-host"
python3 "$R/tests/video_downloads_test.py" "$R/test-output/downloads/downloads-host"
