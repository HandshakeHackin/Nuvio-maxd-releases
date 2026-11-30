#!/usr/bin/env bash
# Real, checksum-pinned libass + ASan regression, independent of the installed SDK.
# Usage: tests/libass_hardening.sh /path/to/libass-0.17.5.tar.xz
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
ARCHIVE=$(realpath "${1:?Pass the pinned libass source archive}")
B=$(mktemp -d)
trap 'rm -rf "$B"' EXIT
python3 - "$R" "$ARCHIVE" <<'PY'
from pathlib import Path
import hashlib,json,sys
r,archive=map(Path,sys.argv[1:]);m=json.loads((r/'dependencies.json').read_text())['maintenanceLibraries']
assert hashlib.sha256(archive.read_bytes()).hexdigest()==m['sources']['libass']['sha256']
for patch in m['libassPatches']:assert hashlib.sha256((r/patch['path']).read_bytes()).hexdigest()==patch['sha256']
PY
tar xf "$ARCHIVE" --strip-components=1 -C "$B"
cd "$B"
mkdir baseline
cp libass/ass_shaper.c libass/ass_fontselect.c baseline/
for patch_file in "$R"/third_party/libass/*.patch; do patch --batch --fuzz=0 -p1 < "$patch_file"; done
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}
./configure --prefix="$B/install" --enable-static --enable-shared --disable-fontconfig --disable-require-system-font-provider --disable-asm --disable-libunibreak CFLAGS='-O1 -g0 -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined'
make -j"${JOBS:-2}"
mkdir "$B/include"
ln -s "$B/libass" "$B/include/ass"
${CC:-cc} -O1 -g -fsanitize=address,undefined -I"$B/include" "$R/tests/subtitle_input_host.c" -L"$B/libass/.libs" -Wl,-rpath,"$B/libass/.libs" -lass -o "$B/input-test"
LD_LIBRARY_PATH="$B/libass/.libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
  "$B/input-test" "$R/app/fonts/Inter-Regular.ttf"

# Both new regressions must expose the original double free and pass after the
# upstream patches. Compile the actual helpers, not copies of their logic.
ulimit -c 0
read -r -a ownership_cflags <<< "$(pkg-config --cflags freetype2 harfbuzz fribidi)"
read -r -a ownership_libs <<< "$(pkg-config --libs freetype2 harfbuzz fribidi)"
for fixture in shaper embedded; do
  for variant in baseline fixed; do
    source_dir="$B/libass"
    [[ "$variant" != baseline ]] || source_dir="$B/baseline"
    ${CC:-cc} -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
      -ffunction-sections -fdata-sections -I"$source_dir" -I"$B/libass" -I"$B" \
      "${ownership_cflags[@]}" "$R/tests/libass_${fixture}_ownership_host.c" \
      "$B/libass/.libs/libass.a" "${ownership_libs[@]}" -lm -Wl,--gc-sections \
      -o "$B/$fixture-$variant"
  done
  if "$B/$fixture-baseline" "$R/app/fonts/Inter-Regular.ttf" > "$B/$fixture-baseline.log" 2>&1; then
    echo "Unpatched $fixture ownership regression unexpectedly passed" >&2
    exit 1
  fi
  grep -q 'AddressSanitizer: attempting double-free' "$B/$fixture-baseline.log"
  echo "Unpatched $fixture fixture reproduced the double free"
  "$B/$fixture-fixed" "$R/app/fonts/Inter-Regular.ttf"
done
