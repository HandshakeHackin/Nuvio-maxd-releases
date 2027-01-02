#!/usr/bin/env bash
# Recover the pinned toolchain only on a new, disposable GitHub-hosted runner.
set -euo pipefail
[[ ${GITHUB_ACTIONS:-} == true && ${RUNNER_ENVIRONMENT:-} == github-hosted ]] || {
  echo 'This bootstrap is restricted to a fresh GitHub-hosted runner.' >&2; exit 2;
}
ROOT=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
# Original 1.0.1.4 build root, confirmed in its committed instructions/receipt.
W4=/workspace/nuvio-upgrade-toolchain
W5=/workspace/nuvio-1.0.1.5-toolchain
export NUVIO_SDK_CACHE=/workspace/nuvio-opengl-1.0.2
export GL_SDK
GL_SDK=$(bash "$ROOT/tools/fetch_opengl_sdk.sh")
export PATH="$W4/host-tools/bin:$W4/llvm23/bin:$W4/host-venv/bin:$PATH"
export LLVM_CONFIG="$W4/llvm23/bin/llvm-config"
export JOBS=4
trap 'python3 "$ROOT/tools/ps5_sdk_diagnostics.py" "$W5/sdk" "$W4" "$RUNNER_TEMP/ps5-sdk-diagnostics" || true' ERR
if [[ ! -f "$W5/verified-sdk.json" ]]; then
  if [[ -d "$W4/sdk" && -d "$W5/sdk" ]]; then
    python3 "$ROOT/tools/restore_pinned_generated_headers.py" "$W4/sdk" "$W5/sdk"
    python3 "$ROOT/tools/prepare_dependency_refresh.py" "$W4" --verify-only
  else
    [[ ! -e "$W4/sdk" && ! -e "$W5/sdk" ]] || { echo 'Incomplete SDK pair; refusing to overwrite it.' >&2; exit 2; }
  mkdir -p "$W4"
  python3 -m venv "$W4/host-venv"
  "$W4/host-venv/bin/python" -m pip install --disable-pip-version-check -r "$ROOT/tools/dependency-refresh-host-requirements.txt"
  hash -r
  python3 "$ROOT/tools/prepare_dependency_refresh.py" "$W4"
  mkdir -p "$W4/build-gperf"
  (cd "$W4/build-gperf"
   CC="$W4/llvm23/bin/clang" CXX="$W4/llvm23/bin/clang++" "$W4/gperf-3.3/configure" --prefix="$W4/host-tools"
   make -j4
   make install)
  export REFRESH_COMPONENTS=zlib,zstd,xz,libiconv,libpsl,miniupnpc,dht,openssl,expat,libpng,freetype,harfbuzz,fribidi,fontconfig,libass,libxml2,libwebp,curl
  bash "$ROOT/tools/build_dependency_refresh.sh" "$W4"
  mkdir -p "$W5"
  cp -al "$W4/sdk" "$W5/sdk"
  ln -s "$W4/downloads" "$W5/downloads"
  cp -a "$W4/FFmpeg-n9.1" "$W5/FFmpeg-n9.1"
  export REFRESH_COMPONENTS=ffmpeg
  bash "$ROOT/tools/build_dependency_refresh.sh" "$W5"
  unset REFRESH_COMPONENTS
  fi
  python3 "$ROOT/tools/restore_pinned_generated_headers.py" "$W4/sdk" "$W5/sdk"
  bash "$ROOT/tools/rebuild_sdk_cli.sh" "$W4" "$W5/sdk"
  python3 "$ROOT/tools/validate_build_dependencies.py" "$W5/sdk" "$GL_SDK"
  python3 - "$ROOT/dependencies.json" "$W5/verified-sdk.json" <<'PY'
import hashlib,json,sys
from pathlib import Path
Path(sys.argv[2]).write_text(json.dumps({'dependenciesSha256':hashlib.sha256(Path(sys.argv[1]).read_bytes()).hexdigest(),'isolatedGitHubRunner':True})+'\n')
PY
fi
python3 - "$ROOT/dependencies.json" "$W5/verified-sdk.json" <<'PY'
import hashlib,json,sys
from pathlib import Path
assert json.loads(Path(sys.argv[2]).read_text())['dependenciesSha256']==hashlib.sha256(Path(sys.argv[1]).read_bytes()).hexdigest()
PY
python3 "$ROOT/tools/prepare_dependency_refresh.py" "$W4" --verify-only
python3 "$ROOT/tools/validate_build_dependencies.py" "$W5/sdk" "$GL_SDK"
{
  echo "PS5_PAYLOAD_SDK=$W5/sdk"
  echo "GL_SDK=$GL_SDK"
  echo "LLVM_CONFIG=$LLVM_CONFIG"
  echo "MKPFS=$W4/host-venv/bin/mkpfs"
} >> "$GITHUB_ENV"
printf '%s\n' "$W4/host-tools/bin" "$W4/llvm23/bin" "$W4/host-venv/bin" >> "$GITHUB_PATH"
