#!/usr/bin/env bash
# Host build of the same FFmpeg release used by the PS5 overlay.
# Keep built-in codecs, muxers and protocols for the full playback fixtures.
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
W=$(realpath "${1:?Pass the maintenance directory containing downloads}")
version=$(python3 -c 'import json,sys;print(json.load(open(sys.argv[1]))["maintenanceLibraries"]["sources"]["ffmpeg"]["version"])' "$R/dependencies.json")
B=${2:-$R/test-output/ffmpeg-$version-host}
mkdir -p "$B"
B=$(realpath "$B")
python3 - "$R" "$W" <<'PY'
import hashlib,json,sys
from pathlib import Path
r,w=map(Path,sys.argv[1:]);p=json.loads((r/'dependencies.json').read_text())['maintenanceLibraries']['sources']['ffmpeg']
assert hashlib.sha256((w/'downloads'/p['archive']).read_bytes()).hexdigest()==p['sha256']
PY
[ -d "$B/FFmpeg-n$version" ] || tar xf "$W/downloads/FFmpeg-n$version.tar.gz" -C "$B"
cp "$B/FFmpeg-n$version/RELEASE" "$B/FFmpeg-n$version/VERSION"
cd "$B/FFmpeg-n$version"
./configure --prefix="$B/install" --cc="${HOST_CC:-gcc}" --cxx="${HOST_CXX:-g++}" \
 --enable-shared --disable-static --enable-pic --disable-programs --disable-doc --disable-debug \
 --disable-avfilter --disable-avdevice --disable-autodetect \
 --enable-zlib --enable-openssl --enable-version3 --enable-gpl \
 --enable-swscale --enable-swresample
make -j"${JOBS:-2}"
make install
