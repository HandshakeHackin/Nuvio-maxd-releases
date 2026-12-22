#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/controller-mappings"
mkdir -p "$B"
${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -I"$R/gl" -I"$R/third_party" -I"$R/third_party/hui/src" "$R/tests/controller_bindings_host.cpp" "$R/third_party/hui/src/core/input.cpp" -o "$B/core"
"$B/core"
python3 - "$R" "$B" <<'PY'
from pathlib import Path
import sys
r,b=map(Path,sys.argv[1:])
(b/'session.cpp').write_text((r/'gl/session_controls.cpp').read_text().replace('#include "session.hpp"','#include "controller_session_boundary.hpp"'))
PY
${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -I"$R/tests" -I"$R/gl" -I"$R/ui" -I"$R/third_party" -I"$R/third_party/hui/src" "$R/tests/controller_session_host.cpp" "$B/session.cpp" -o "$B/session"
"$B/session" "$B/previews.json"
python3 - "$R" "$B" <<'PY'
from pathlib import Path
import sys
r,b=map(Path,sys.argv[1:]);s=(r/'gl/main.cpp').read_text()
start=s.index('        const std::size_t count = pad.read(samples);');end=s.index('        const auto light = shell.logo_light_bar();',start)
(b/'controller_main_frame.hpp').write_text(s[start:end])
s=(r/'gl/media_remote.cpp').read_text();start=s.index('hui::InputFrame merge_remote(');end=s.rindex('} // namespace sx')
(b/'controller_frame_merge.hpp').write_text('#include "media_remote.hpp"\nnamespace sx {\n'+s[start:end]+'}\n')
PY
${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -I"$B" -I"$R/tests" -I"$R/gl" -I"$R/ui" -I"$R/third_party" -I"$R/third_party/hui/src" "$R/tests/controller_frame_host.cpp" "$B/session.cpp" "$R/third_party/hui/src/core/input.cpp" -o "$B/frame"
"$B/frame"
