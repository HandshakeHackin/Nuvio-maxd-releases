#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/downloads"
mkdir -p "$B"
${HOST_CXX:-g++} -std=c++20 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined \
 "$R/tests/checked_plt_host.cpp" -o "$B/checked-plt-host"
"$B/checked-plt-host"
bash "$R/tests/download_storage.sh"
readelf -rW "$B/storage-host" > "$B/host-relocations.txt"
python3 - "$B/host-relocations.txt" <<'PY'
from pathlib import Path
import sys
lines=Path(sys.argv[1]).read_text().splitlines()
for name in ('sceAppContentInitialize','sceAppContentDownloadDataGetAvailableSpaceKb'):
    assert any(name in l and 'R_X86_64_JUMP_SLOT' in l for l in lines),name
    assert not any(name in l and 'R_X86_64_GLOB_DAT' in l for l in lines),name
print('Production adapter: resolved imports run against a real host DSO; null/unresolved/corrupt PLT slots fail closed')
PY
