#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/downloads"
mkdir -p "$B"
${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -DPLATFORM_PS5_NATIVE=1 -I"$R/gl" \
  "$R/tests/download_storage_host.cpp" "$R/gl/download_storage.cpp" -o "$B/storage-host"
"$B/storage-host"
if [[ -n "${PS5_PAYLOAD_SDK:-}" ]];then
  "$PS5_PAYLOAD_SDK/bin/prospero-clang++" -std=c++20 -O2 -DPLATFORM_PS5_NATIVE=1 -I"$R/gl" -c "$R/gl/download_storage.cpp" -o "$B/storage-ps5.o"
  "${LLVM_NM:-llvm-nm}" -u "$B/storage-ps5.o" > "$B/storage-imports.txt"
  python3 - "$B/storage-imports.txt" <<'PY'
from pathlib import Path
import sys
symbols={line.split()[-1] for line in Path(sys.argv[1]).read_text().splitlines() if line.split()}
assert {'_fstatfs','geteuid'}.issubset(symbols)
assert not symbols.intersection({'__syscall','statfs','fstatfs','statvfs','fstatvfs','dup','openat','fstatat'}), symbols
print('PS5 download storage object imports libkernel _fstatfs without raw SDK filesystem syscall wrappers')
PY
fi
