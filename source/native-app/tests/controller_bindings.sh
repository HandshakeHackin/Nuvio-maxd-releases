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
