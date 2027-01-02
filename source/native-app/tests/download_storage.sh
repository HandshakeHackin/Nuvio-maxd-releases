#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
B="$R/test-output/downloads"
mkdir -p "$B"
source "$R/tests/app_storage_fixture.sh"
${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -DPLATFORM_PS5_NATIVE=1 -I"$R/gl" \
  "$R/tests/download_storage_host.cpp" "$R/gl/download_storage.cpp" "$R/gl/download_app_storage.cpp" -L"$B" -lapp-storage-platform -Wl,-rpath,"$B" -o LD_BIND_NOW=1 "$B/storage-host"
"$B/storage-host"
${HOST_CXX:-g++} -std=c++20 -O1 -Wall -Wextra -Werror -I"$R/gl" \
  "$R/tests/download_app_storage_host.cpp" "${APP_STORAGE_IMPL:-$R/gl/download_app_storage.cpp}" -o "$B/app-storage-host"
"$B/app-storage-host"
if [[ -n "${PS5_PAYLOAD_SDK:-}" ]];then
  "$PS5_PAYLOAD_SDK/bin/prospero-clang++" -std=c++20 -O2 -DPLATFORM_PS5_NATIVE=1 -I"$R/gl" -c "$R/gl/download_storage.cpp" -o "$B/storage-ps5.o"
  "$PS5_PAYLOAD_SDK/bin/prospero-clang++" -std=c++20 -O2 -DPLATFORM_PS5_NATIVE=1 -I"$R/gl" -c "$R/gl/download_app_storage.cpp" -o "$B/app-storage-ps5.o"
  "${LLVM_NM:-llvm-nm}" -u "$B/app-storage-ps5.o" > "$B/app-storage-imports.txt"
  python3 - "$B/app-storage-imports.txt" <<'PY'
from pathlib import Path
import sys
symbols={line.split()[-1] for line in Path(sys.argv[1]).read_text().splitlines() if line.split()}
assert {'sceAppContentDownloadDataGetAvailableSpaceKb','sceAppContentInitialize','sceSysmoduleLoadModule','sceSysmoduleIsLoaded'}.issubset(symbols),symbols
assert not symbols.intersection({'sceKernelGetModuleList','sceKernelLoadStartModule','sceKernelDlsym'}),symbols
assert not symbols.intersection({'__syscall','statfs','fstatfs','dup','openat','fstatat','dlopen','sceAppContentDownloadDataFormat','sceAppContentDownloadDataExpand'}),symbols
print('AppContent uses normal read-only imports and checked Sysmodule readiness; no runtime symbol lookup, raw filesystem calls or storage resizing')
PY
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
