#!/usr/bin/env bash
# Builds Nuvio Max'd for the PS5 and packs it as one .ffpfsc image. Run inside WSL
# (the top-level build.sh installs what this needs, then calls it):
#
#   gl/build.sh [TITLE_ID] [NAME]     default PPSA99288 "Nuvio Max'd"
#
# Output: <OUT_DIR>/<TITLE_ID>/ (the folder), <TITLE_ID>.zip and <TITLE_ID>.ffpfsc
# (default dist/).
#
# The link has our heap, thread, socket and memory fixes (native/), the boilerplate's
# converter and signer, and the ps5-opengl SDK: its libPS5OpenGL.a group, the two Agc
# stub libraries, and the splash wrap that the toolkit's hide_splash_screen() answers.
# The title is a "game" (app/sce_sys/param.json) so that it gets the console's whole
# direct memory.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
python3 "$ROOT/tools/validate_display_metadata.py" "$ROOT/app/sce_sys/param.json"
python3 "$ROOT/tools/validate_app_version.py"
TITLE="${1:-PPSA99288}"
NAME="${2:-}"
[ -n "$NAME" ] || NAME="Nuvio Max'd"
[[ "$TITLE" =~ ^PPSA[0-9]{5}$ ]] || { echo "Invalid native title ID" >&2; exit 2; }
SDK=${PS5_PAYLOAD_SDK:-/opt/ps5-payload-sdk}
HB=$SDK/target/user/homebrew/lib
BP=${BOILERPLATE_DIR:?Set BOILERPLATE_DIR to the native app toolchain}
KIT=${KIT_DIR:-$ROOT/../.deps/ps5-homebrew-ui}
# Use the app's pinned OpenGL release; validate overrides before linking.
GL=${GL_SDK:-$(bash "$ROOT/tools/fetch_opengl_sdk.sh")}
python3 "$ROOT/tools/validate_build_dependencies.py" "$SDK" "$GL"
TOOL=$BP/build/host/ps5-native-tool
HUI=$ROOT/third_party/hui
NATIVE=$ROOT/native
B=${BUILD_DIR:-$ROOT/build}/app
OUT=${OUT_DIR:-$ROOT/dist}
CXX="$SDK/bin/prospero-clang++"
CC="$SDK/bin/prospero-clang"
# LLVM 23 uses a target-triple resource directory; older distributions use lib/linux.
COMPILER_RT=${COMPILER_RT:-$("$CC" -target x86_64-unknown-linux-gnu -rtlib=compiler-rt --print-libgcc-file-name)}
[[ -f "$COMPILER_RT" ]] || { echo 'Selected compiler builtins archive is missing' >&2; exit 1; }

[ -x "$TOOL" ] || (cd "$BP" && bash tools/build-host-tools.sh)

mkdir -p "$B/obj" "$B/stubs"
export LLVM_NM=${LLVM_NM:-$("${LLVM_CONFIG:-llvm-config}" --bindir)/llvm-nm}
FLAGS=(-std=c++20 -O2 -w -DGL_GLEXT_PROTOTYPES=1 -DHAVE_FRIBIDI -DHAVE_WEBP
	-DNUVIO_HAVE_PROVIDERS -I"$SDK/target/user/homebrew/include/quickjs" -DPLATFORM_PS5=1 -DPLATFORM_PS5_NATIVE=1 -DHAVE_DHT=1 -DHAVE_UPNP=1 -DMINIUPNP_STATICLIB
	-I"$HUI/src" -I"$HUI/third_party/stb" -I"$ROOT/ui" -I"$ROOT/gl" -I"$ROOT/src" -I"$ROOT/third_party"
	-I"$GL/include" -I"$SDK/target/user/homebrew/include")
EVO="$ROOT/third_party/evo"
EVO_INCLUDES=(-I"$EVO/media/include" -I"$EVO/media/src" -I"$EVO/pp/include" -I"$EVO/include")
FLAGS+=("${EVO_INCLUDES[@]}")

VLC_WORK=${VLC_BUILD_ROOT:-$ROOT/build/vlc}
export VLC_BUILD_ROOT=$VLC_WORK
bash "$ROOT/tools/build_vlc.sh"
VLC_BUILD=$VLC_WORK/build-vlc-ps5
VLC_SRC=$VLC_WORK/src/vlc-3.0.24
VLC_STATIC=$VLC_WORK/static-ps5
FLAGS+=(-DNUVIO_HAVE_VLC -DNUVIO_VLC_STATIC -I"$VLC_SRC/include")

python3 "$ROOT/tools/build_locales.py" --check
echo ">> compiling"
sources=("$ROOT"/ui/*.cpp "$ROOT"/gl/*.cpp "$ROOT/update/core.cpp"
	"$ROOT/src/usenet.cpp" "$ROOT/src/usenet_data.cpp" "$ROOT/src/usenet_runtime.cpp" "$ROOT/src/feature_http.cpp" "$ROOT/src/free_tv.cpp" "$ROOT/src/unified_tv.cpp" "$ROOT/src/stalker.cpp" "$ROOT/src/tvdb.cpp" "$ROOT/src/config_backup.cpp" "$ROOT/src/config_drive.cpp" "$ROOT/src/people.cpp" "$ROOT/src/build_integrity.cpp"
	"$ROOT/src/trailers.cpp" "$ROOT/src/live_tv.cpp" "$ROOT/src/live_guide.cpp" "$ROOT/src/iptv_library.cpp" "$ROOT/src/media_server.cpp" "$ROOT/src/plex.cpp" "$ROOT/src/nuvio_account.cpp" "$ROOT/src/watch_sync.cpp" "$ROOT/src/tracking.cpp" "$ROOT/src/connected_services.cpp" "$ROOT/src/connected_preparer.cpp" "$ROOT/src/bidi.cpp" "$ROOT/src/stremio.cpp" "$ROOT/src/providers.cpp" "$ROOT/src/http.cpp" "$ROOT/src/util.cpp" "$ROOT/src/tasks.cpp"
	"$ROOT/src/live_timeshift.cpp" "$ROOT/src/connection_health.cpp" "$ROOT/src/packet_storage.cpp" "$ROOT/src/diagnostics.cpp" "$ROOT/src/player.cpp" "$ROOT/src/vlc_backend.cpp" "$ROOT/src/vlc_cancel.cpp" "$ROOT/src/netstream.cpp" "$ROOT/src/hwdec_ps5.cpp" "$ROOT/src/yuv_convert.cpp" "$ROOT/src/video_frame.cpp" "$ROOT/src/display_output.cpp"
	"$ROOT/src/evo_backend.cpp" "$ROOT/src/evo_runtime.cpp"
	"$ROOT/src/subtitle_renderer.cpp" "$ROOT/src/subtitles.cpp" "$ROOT/src/pcm_out.cpp" "$ROOT/src/bitstream.cpp" "$ROOT"/src/torrent/*.cpp
	"$HUI"/src/gfx/*.cpp "$HUI"/src/audio/{mixer,cues,wav}.cpp "$HUI/src/platform/ps5/audio_out.cpp" "$HUI/src/core/save_file.cpp" "$HUI/src/core/input.cpp" "$HUI/src/ui/glyphs.cpp"
	"$HUI/src/platform/ps5/display_egl.cpp" "$HUI/src/platform/ps5/system.cpp" "$HUI/src/platform/ps5/pad.cpp")
objs=()
compile_pids=()
flags_key=$(printf '%s\0' "$CXX" "${FLAGS[@]}" | sha256sum | cut -d' ' -f1)
for f in "${sources[@]}"; do
	o="$B/obj/$(echo "${f#"$ROOT/"}" | tr '/' '_').o"
    if [ -f "$o" ] && [ ! -f "$o.d" ]; then
        "$CXX" "${FLAGS[@]}" -MM -MT "$o" -MF "$o.d" "$f"
    fi
    if python3 "$ROOT/tools/object_needs_rebuild.py" "$o" "$o.d" "$o.flags" "$flags_key"; then
		compile_flags=("${FLAGS[@]}")
		if [ "$f" = "$ROOT/gl/main.cpp" ]; then
			compile_flags=()
			for flag in "${FLAGS[@]}"; do
				[ "$flag" = "-w" ] || compile_flags+=("$flag")
			done
			compile_flags+=(-Werror=misleading-indentation)
		fi
		( "$CXX" "${compile_flags[@]}" -MMD -MT "$o" -MF "$o.d" -c "$f" -o "$o" && printf '%s\n' "$flags_key" > "$o.flags" ) &
		compile_pids+=("$!")
	fi
	objs+=("$o")
	while [ "$(jobs -r | wc -l)" -ge "${JOBS:-4}" ]; do sleep 0.2; done
done
compile_failed=0
for pid in "${compile_pids[@]}"; do
	if ! wait "$pid"; then compile_failed=1; fi
done
[ "$compile_failed" -eq 0 ] || { echo "compilation failed; refusing to link stale objects" >&2; exit 1; }
python3 "$ROOT/tools/validate_evo_source.py"
for f in "$EVO/media/src/evo_vdec_ffmpeg.c" "$EVO/media/src/evo_vdec_native.c" \
         "$EVO/pp/src/pp_clock.c" "$EVO/pp/src/pp_playback.c"; do
    o="$B/obj/evo_$(basename "$f").o"
    "$CC" -std=gnu11 -O2 -DEVO_APP_MODULE=1 "${EVO_INCLUDES[@]}" \
        -I"$SDK/target/user/homebrew/include" -c "$f" -o "$o"
    objs+=("$o")
done
# VLC's private C bridge and static module table share the exact core headers.
vlc_flags=(-O2 -fPIC -DHAVE_CONFIG_H -I"$VLC_BUILD" -I"$VLC_SRC/include" -I"$VLC_SRC/lib" -I"$SDK/target/user/homebrew/include" -I"$ROOT/src")
for f in "$ROOT/src/vlc_picture_memory.c" "$ROOT/src/vlc_colour.c" "$ROOT/src/vlc_subtitle_position.c" "$ROOT/third_party/vlc/modules/ps5vdec.c" \
         "$ROOT/third_party/vlc/compat/vlc_missing.c" "$ROOT/third_party/vlc/compat/vlc_search.c" "$VLC_STATIC/static_modules.c"; do
    o="$B/obj/vlc_$(basename "$f").o"
    "$CC" -std=gnu11 "${vlc_flags[@]}" -c "$f" -o "$o"
    objs+=("$o")
done
"$CXX" -std=c++20 -DNUVIO_VLC_STATIC "${vlc_flags[@]}" -c "$ROOT/src/vlc_http.cpp" -o "$B/obj/vlc_http.o"
objs+=("$B/obj/vlc_http.o")
# gen-static-modules emits compiler-driver flags; this link calls lld directly.
sed '/^-Wl,--start-group$/d; /^-Wl,--end-group$/d; s/^-Wl,//' "$VLC_STATIC/link.rsp" > "$B/vlc-link.rsp"

for o in "${objs[@]}"; do [ -f "$o" ] || { echo "compile failed ($o)"; exit 1; }; done

"$CXX" -std=c++20 -O2 -fno-exceptions -fno-rtti -c "$BP/tooling/native/app_crt.cpp" -o "$B/app_crt.o"
for f in shims console_curl subtitle_dns ps5_modules heap posix_fixes kernel_mem hui_runtime_shims; do
	"$CC" -O2 -w -I"$SDK/target/user/homebrew/include" -c "$NATIVE/$f.c" -o "$B/$f.o"
done
"$CC" -shared -nostdlib -fPIC -Wl,-soname,libSceVideodec2.sprx "$NATIVE/stubs/videodec2.c" -o "$B/stubs/libSceVideodec2.so"
"$CC" -shared -nostdlib -fPIC -Wl,-soname,libSceAppContent.sprx "$NATIVE/stubs/app_content.c" -o "$B/stubs/libSceAppContent.so"

"$CC" -O2 -c "$ROOT/third_party/qrcodegen.c" -o "$B/qrcodegen.o"
objs+=("$B/qrcodegen.o")
python3 "$ROOT/tools/build_hdr_driver.py" "$GL" "$SDK" "$B"
objs+=("$B/hdr_driver.o")
echo ">> linking"
read -r -a DEPS <<< "$("$SDK/bin/prospero-pkg-config" --static --libs libcurl libwebp \
	libavformat libavcodec libavutil libswresample libswscale libass expat |
	tr ' ' '\n' | grep -E '^-[lL]' | grep -v -E '^(-lm|-lc)$' | tr '\n' ' ')"
"$SDK/bin/prospero-lld" -T "$NATIVE/ps5-app.ld" --eh-frame-hdr \
	--version-script "$BP/tooling/native/app-symbols.map" -e _start -o "$B/pie.elf" \
	--wrap=fcntl --wrap=curlx_nonblock -L "$SDK/target/lib" -L "$HB" \
	--wrap=pthread_create --wrap=pipe --wrap=mmap --wrap=mprotect \
	--wrap=malloc --wrap=free --wrap=calloc --wrap=realloc --wrap=reallocf \
	--wrap=posix_memalign --wrap=memalign --wrap=aligned_alloc --wrap=valloc --wrap=malloc_usable_size \
	--wrap=sceSystemServiceHideSplashScreen \
	--wrap=sceVideoOutRegisterBuffers2 --wrap=sceVideoOutClose \
	--wrap=sceAgcDcbSetFlip --wrap=sceVideoOutSubmitFlip \
	--defsym=vlc_ps5_copy_plane=0 --defsym=vlc_ps5_copy_plane_shift=0 --defsym=vlc_ps5_split_plane16=0 \
	--allow-multiple-definition --exclude-libs=ALL --defsym=__isthreaded=vlc_ps5_isthreaded \
	--defsym=__cxa_thread_atexit_impl=0 --defsym=__syscall=0 \
	-u ps5_agc_gate2_run \
	"$B/app_crt.o" "$B/shims.o" "$B/console_curl.o" "$B/subtitle_dns.o" "$B/ps5_modules.o" "$B/heap.o" "$B/posix_fixes.o" "$B/kernel_mem.o" "$B/hui_runtime_shims.o" \
	"${objs[@]}" \
	--start-group \
	@"$B/vlc-link.rsp" "$HB/quickjs/libquickjs.a" "$GL/lib/libPS5OpenGL.a" "$HB/libdht.a" "$HB/libminiupnpc.a" "$HB/libfribidi.a" "${DEPS[@]}" \
	"$SDK/target/lib/libc++.a" "$SDK/target/lib/libc++abi.a" "$SDK/target/lib/libunwind.a" "$SDK/target/lib/libc.a" \
	"$COMPILER_RT" \
	--end-group \
	--as-needed "$SDK"/target/lib/*.so "$B"/stubs/*.so "$GL/lib/libSceAgc.so" "$GL/lib/libSceAgcDriver.so"

python3 "$ROOT/tools/verify_curl_socket.py" "$B/pie.elf" "$B/subtitle_dns.o"
python3 "$ROOT/tools/verify_vlc_picture_hooks.py" "$B/pie.elf"

python3 "$NATIVE/check_imports.py" "$B/pie.elf" "$SDK/target/lib" "$B/stubs" "$GL/lib"
python3 "$NATIVE/check_app_storage_imports.py" "$B/pie.elf" "$B/stubs/libSceAppContent.so"

"$TOOL" link --in "$B/pie.elf" --out "$B/eboot.elf" --stub-dir "$SDK/target/lib" \
	--stub "$B/stubs/libSceVideodec2.so" --stub "$B/stubs/libSceAppContent.so" --stub "$GL/lib/libSceAgc.so" --stub "$GL/lib/libSceAgcDriver.so" \
	--module-sdk 0x02000009 --companion-sdk 0x08050001 --file-name eboot.elf >/dev/null

echo ">> packaging $TITLE"
APP=$B/$TITLE
rm -rf "$APP"
mkdir -p "$APP/sce_sys" "$APP/sce_module"
"$TOOL" self --sign --in "$B/eboot.elf" --out "$APP/eboot.bin" --magic 0x1D3D154F >/dev/null
cp "$BP/runtime/libc.prx" "$APP/sce_module/libc.prx"
python3 - "$ROOT/app/sce_sys/param.json" "$APP/sce_sys/param.json" "$TITLE" "$NAME" <<'PY'
import json, sys
p = json.load(open(sys.argv[1]))
title = sys.argv[3]
p["titleId"] = title
p["conceptId"] = title[4:]
p["contentId"] = "UP9000-%s_00-NUVIOPS5NAT00001" % title
p["localizedParameters"]["en-US"]["titleName"] = sys.argv[4]
json.dump(p, open(sys.argv[2], "w"), indent=2)
PY
cp "$ROOT/app/sce_sys/icon0.png" "$APP/sce_sys/"
bash "$BP/tools/validate-assets.sh" "$APP/sce_sys" >/dev/null
mkdir -p "$APP/providers"
cp "$ROOT/third_party/provider-runtime/runtime.js" "$APP/providers/"
python3 "$ROOT/tools/verify_cloudstream_ports.py"
mkdir -p "$APP/providers/cloudstream" "$APP/licenses/cloudstream-ports"
cp "$ROOT"/third_party/cloudstream-ports/providers/*.js "$APP/providers/cloudstream/"
cp "$ROOT"/third_party/cloudstream-ports/{LICENSE,UPSTREAM.json,PORTS.json} "$APP/licenses/cloudstream-ports/"
cp -r "$ROOT/third_party/cloudstream-ports-patches" "$APP/licenses/cloudstream-ports/patches"
python3 "$ROOT/tools/validate_provider_applications.py" \
    "${NUVIO_PROVIDER_APPLICATIONS:-$ROOT/app/provider-applications.json}" "$APP/providers/applications.json"
python3 - "$APP/providers/applications.json" "${NUVIO_ALLOW_UNCONFIGURED_PROVIDERS:-0}" <<'PY'
import json, sys
config = json.load(open(sys.argv[1]))
if not config.get('tmdb', {}).get('api_key') and sys.argv[2] != '1':
    raise SystemExit('Provider metadata is not configured. Set NUVIO_PROVIDER_APPLICATIONS to the private owner registration file. Development-only opt-out: NUVIO_ALLOW_UNCONFIGURED_PROVIDERS=1.')
PY
mkdir -p "$APP/licenses/provider-runtime"
cp "$ROOT/third_party/provider-runtime/LICENSES.txt" "$APP/licenses/provider-runtime/"
mkdir -p "$APP/fonts" "$APP/hui-fonts" "$APP/icons"
cp "$ROOT"/app/fonts/{Inter-Regular,Inter-SemiBold,Montserrat-Medium,NotoSans-Regular,NotoSans-Bold,NotoSansHebrew-Regular,NotoSansHebrew-Bold,NotoNaskhArabicUI-Regular,NotoNaskhArabicUI-Bold,NotoSansThai-Regular,NotoSansCJKsc-Regular,NuvioSubtitleFallback-Regular}.ttf "$APP/fonts/"
# Every pinned fallback must actually ship, not only exist in the source tree.
python3 - "$ROOT/dependencies.json" "$APP/fonts" <<'PYFONTS'
import hashlib,json,sys
from pathlib import Path
for name,digest in json.load(open(sys.argv[1]))['subtitleStack']['newFonts'].items():
    assert hashlib.sha256((Path(sys.argv[2])/name).read_bytes()).hexdigest()==digest,name
PYFONTS
# the fonts' license texts travel with them
cp "$ROOT"/app/fonts/*.txt "$APP/fonts/" 2>/dev/null || true
cp "$HUI"/assets/fonts/*.huifont "$HUI"/assets/fonts/*LICENSE*.txt "$APP/hui-fonts/"
cp "$ROOT"/app/assets/icons_4k/*.png "$APP/icons/"
cp -r "$ROOT/app/sounds" "$APP/sounds"
cp -r "$ROOT/app/sports" "$APP/sports"
cp "$ROOT/app/ca-bundle.crt" "$APP/"
echo ">> building bundled image update helper"
make -C "$ROOT/update" PS5_PAYLOAD_SDK="$SDK" OUTPUT="$B/nuvio-updater.elf"
cp "$B/nuvio-updater.elf" "$APP/"
echo ">> building bounded USB reader helper"
make -C "$ROOT/usb" PS5_PAYLOAD_SDK="$SDK" OUTPUT="$B/nuvio-usb-reader.elf"
cp "$B/nuvio-usb-reader.elf" "$APP/"
make -C "$ROOT/cache" PS5_PAYLOAD_SDK="$SDK" OUTPUT="$B/nuvio-usb-cache.elf"
cp "$B/nuvio-usb-cache.elf" "$APP/"
cp "$ROOT/../ps5/account-config.json" "$APP/"
# Public owner registrations enable pairing without developer setup on each
# console. Overrides are validated too; secrets/account backups are forbidden.
python3 "$ROOT/tools/validate_tracker_applications.py" \
    "${NUVIO_TRACKER_APPLICATIONS:-$ROOT/app/tracker-applications.json}" "$APP/tracker-applications.json"
# License notices travel with the app: the GPL, the component list, the license text of everything it
# contains (app/licenses/README.txt), and the notices of the toolkit and the OpenGL SDK.
cp -r "$ROOT/app/licenses" "$APP/"
mkdir -p "$APP/licenses/usenet-reference"
cp "$ROOT"/third_party/usenet-reference/{LICENSE,UPSTREAM.json,README.md,AltMount-MIT.txt,rardecode-BSD.txt} "$APP/licenses/usenet-reference/"
cp "$ROOT/LICENSE" "$ROOT/THIRD_PARTY.md" "$APP/"
cp "$ROOT/app/CREDITS.txt" "$APP/"
mkdir -p "$APP/licenses/libass"
cp "$ROOT/third_party/libass/"{LICENSE,README.md} "$APP/licenses/libass/"
mkdir -p "$APP/licenses/vlc"
cp "$ROOT/third_party/vlc/"{COPYING,COPYING.LIB,COPYING.dvbpsi,COPYING.ebml,COPYING.matroska,COPYING.utf8cpp,UPSTREAM.json,README.md} "$APP/licenses/vlc/"
mkdir -p "$APP/licenses/evo-player"
cp "$EVO/LICENSE" "$EVO/UPSTREAM.json" "$EVO/INTEGRATION.md" "$APP/licenses/evo-player/"
cp "$EVO/LOCAL_CHANGES.md" "$APP/licenses/evo-player/"
cp -r "$EVO/patches" "$APP/licenses/evo-player/"
cp "$ROOT/third_party/qrcodegen.h" "$APP/licenses/"
cp "$BP/LICENSE" "$APP/licenses/native-app-boilerplate-GPL-3.0.txt"
mkdir -p "$APP/licenses/ps5-homebrew-ui" "$APP/licenses/ps5-opengl"
cp "$HUI/LICENSE" "$HUI/THIRD_PARTY_NOTICES.md" "$APP/licenses/ps5-homebrew-ui/"
SDK_DIR="$(dirname "$GL")"
for f in LICENSE LICENSES THIRD_PARTY_NOTICES.md; do [ -e "$SDK_DIR/$f" ] && cp -r "$SDK_DIR/$f" "$APP/licenses/ps5-opengl/"; done
chmod -R 0777 "$APP"
python3 "$ROOT/tools/build_info.py" "$APP/build-info.json" "$TITLE" "$B/hdr_driver.o"
chmod 0777 "$APP/build-info.json"
python3 "$ROOT/tools/create_release_manifest.py" "$APP"
chmod 0777 "$APP/release-manifest.json"
[ ! -f "$APP/release-manifest.sig" ] || chmod 0777 "$APP/release-manifest.sig"

mkdir -p "$OUT"
if [ -n "${MKPFS:-}" ]; then PACKER=("$MKPFS"); else PACKER=(python3 -m mkpfs); fi
"${PACKER[@]}" -V | grep -Eq "MkPFS[[:space:]]+1\.1\.0" || { echo "MkPFS 1.1.0 is required" >&2; exit 1; }
rm -rf "$OUT/$TITLE" "$OUT/$TITLE.zip" "$OUT/$TITLE.ffpfsc"
cp -Rp "$APP" "$OUT/$TITLE"
# One compressed container wrapping exFAT, matching ShadowMountPlus nested-image loading.
"${PACKER[@]}" pack folder --no-adjust-output-file-extension --version PS5 --verify "$APP" "$OUT/$TITLE.ffpfsc"
if command -v zip >/dev/null; then (cd "$OUT" && zip -qr "$TITLE.zip" "$TITLE"); fi
ls -la "$OUT"
