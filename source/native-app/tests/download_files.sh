#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
mkdir -p "$R/test-output/download-files"
for target in host native; do
  flags=()
  if [[ "$target" == native ]]; then flags+=(-DPLATFORM_PS5_NATIVE); fi
  ${HOST_CXX:-g++} -std=c++20 -O1 -g -Wall -Wextra -Werror "${flags[@]}" -I"$R/gl" \
    "$R/tests/download_files_host.cpp" "$R/gl/download_files.cpp" -o "$R/test-output/download-files/$target"
  timeout 10 "$R/test-output/download-files/$target"
done
