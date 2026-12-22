#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/movie-picker"
mkdir -p "$B"
${HOST_CXX:-g++} -std=c++20 -O1 -g -Wall -Wextra -Werror -pthread \
 -I"$R/gl" -I"$R/src" -I"$R/third_party" "$R/tests/movie_picker_host.cpp" "$R/gl/movie_picker.cpp" \
 "$R/src/feature_http.cpp" "$R/src/http.cpp" "$R/src/util.cpp" $(pkg-config --cflags --libs openssl libcurl) -o "$B/movie-picker-host"
"$B/movie-picker-host"

python3 - "$R" "$B" <<'PYGEN'
from pathlib import Path
import sys
r,b=map(Path,sys.argv[1:]);s=(r/'gl/session_picker.cpp').read_text();(b/'session_picker.cpp').write_text(s.replace('#include "session.hpp"','#include "picker_session_boundary.hpp"'))
h=(r/'gl/session.hpp').read_text();a=h.index('    struct PickerSource');z=h.index('    // discover',a);(b/'picker_fields.hpp').write_text(h[a:z])
(b/'providers.h').write_text('#pragma once\n#include "util.h"\nnamespace providers {extern int requests;extern bool second,fail;json movie_metadata(const std::string&,const std::atomic<bool>*,long); }\n')
PYGEN
${HOST_CXX:-g++} -std=c++20 -O1 -g -Wall -Wextra -Werror -pthread \
 -I"$B" -I"$R/tests" -I"$R/gl" -I"$R/ui" -I"$R/src" -I"$R/third_party" -I"$R/third_party/hui/src" \
 "$R/tests/picker_session_host.cpp" "$B/session_picker.cpp" "$R/gl/movie_picker.cpp" "$R/src/stremio.cpp" "$R/src/feature_http.cpp" "$R/src/http.cpp" "$R/src/util.cpp" \
 $(pkg-config --cflags --libs openssl libcurl) -o "$B/picker-session-host"
"$B/picker-session-host" "$B/profile"
