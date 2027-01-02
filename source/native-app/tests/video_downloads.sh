#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
mkdir -p "$R/test-output/downloads"
bash "$R/tests/download_storage.sh"
python3 - "$R" <<'PY'
from pathlib import Path
import re,sys
r=Path(sys.argv[1]);b=r/'test-output/downloads'
h=(r/'gl/session.hpp').read_text();a=h.index('    void downloads_load(');z=h.index('    void live_load();',a)
(b/'download_session_fields.hpp').write_text(h[a:z])
wa=h.index('    struct WatchSub');wz=h.index('    void play_stream(',wa)
(b/'download_watchsub_fields.hpp').write_text(h[wa:wz])
s=(r/'gl/session_downloads.cpp').read_text().replace('#include "session.hpp"','#include "download_session_boundary.hpp"')
(b/'session_downloads.cpp').write_text(s)
profiles=(r/'gl/session_profiles.cpp').read_text()
a=profiles.index('void Session::profiles_menu(bool startup)')
z=profiles.index('void Session::refresh_watched_views()',a)
with (b/'session_downloads.cpp').open('a') as f:
 f.write('\nnamespace sx {\n'+profiles[a:z]+'\n}\n')
session=(r/'gl/session.cpp').read_text();a=session.index('void Session::save_progress()');z=session.index('\n// ---',a)
la=session.index('void Session::load_library()');lz=session.index('void Session::addons_reload()',la)
with (b/'session_downloads.cpp').open('a') as f:
 f.write('\nnamespace sx {\n'+session[la:lz]+'\n}\n')
watch=(r/'gl/session_watch.cpp').read_text();wa=watch.index('void Session::watch_save_progress(');wz=watch.index('\n// ---',wa)
sa=watch.index('void Session::watch_load_saved_subtitles()');sz=watch.index('void Session::watch_load_addon_subtitles()',sa)
with (b/'session_downloads.cpp').open('a') as f:
 f.write('\nnamespace sx {\n'+watch[sa:sz]+'\n}\n')
constant=re.search(r'constexpr double kSaveEvery = [^;]+;',watch).group()
with (b/'session_downloads.cpp').open('a') as f:
 f.write('\nnamespace sx {\n'+constant+'\n'+session[a:z]+'\n'+watch[wa:wz]+'\n}\n')
s=(r/'gl/session_browse.cpp').read_text();a=s.index('bool Session::saved_stream(');z=s.index('\nvoid Session::continue_press(',a)
(b/'saved_stream.cpp').write_text('#include "download_session_boundary.hpp"\nnamespace sx {\n'+s[a:z]+'\n}\n')
PY
storage_sources=("${DOWNLOAD_STORAGE_IMPL:-$R/gl/download_storage.cpp}" "$R/gl/download_app_storage.cpp")
if [[ -n "${DOWNLOAD_STORAGE_IMPL:-}" ]];then
 storage_sources+=("$R/tests/download_legacy_report.cpp")
elif [[ "${NUVIO_TEST_APP_STORAGE:-}" == 1 ]];then
 ${HOST_CXX:-g++} -std=c++20 -O1 -DPLATFORM_PS5_NATIVE=1 -I"$R/gl" -c "$R/gl/download_storage.cpp" -o "$R/test-output/downloads/app-capacity.o"
 ${HOST_CXX:-g++} -std=c++20 -O1 -DPLATFORM_PS5_NATIVE=1 -I"$R/gl" -c "$R/gl/download_app_storage.cpp" -o "$R/test-output/downloads/app-service.o"
 storage_sources=("$R/test-output/downloads/app-capacity.o" "$R/test-output/downloads/app-service.o" "-L$R/test-output/downloads" "-lapp-storage-platform" "-Wl,-rpath,$R/test-output/downloads")
fi
${HOST_CXX:-g++} -std=c++20 -O1 -g -ffunction-sections -fdata-sections -DHAVE_FRIBIDI -Wall -Wextra -Werror -pthread \
  -I"$R/test-output/downloads" -I"$R/tests" -I"$R/ui" -I"$R/third_party/hui/src" -I"$R/gl" -I"$R/src" -I"$R/third_party" \
  "$R/tests/video_downloads_host.cpp" "${VIDEO_DOWNLOADS_IMPL:-$R/gl/video_downloads.cpp}" "${storage_sources[@]}" "$R/gl/download_files.cpp" "$R/tests/download_metadata_faults.cpp" \
  "$R/tests/download_session_host.cpp" "$R/test-output/downloads/session_downloads.cpp" "$R/test-output/downloads/saved_stream.cpp" "$R/gl/sports_hub.cpp" \
  "$R/src/http.cpp" "$R/src/feature_http.cpp" "$R/src/util.cpp" "$R/src/subtitles.cpp" "$R/src/bidi.cpp" "$R/src/stremio.cpp" \
  $(pkg-config --cflags --libs libcurl openssl libavformat libavcodec libavutil fribidi) \
  -Wl,--gc-sections -Wl,--wrap=lstat -Wl,--wrap=fstat -Wl,--wrap=statvfs -Wl,--wrap=geteuid -Wl,--wrap=fwrite -Wl,--wrap=fflush -Wl,--wrap=fsync -Wl,--wrap=fclose -Wl,--wrap=rename -o "$R/test-output/downloads/downloads-host"
if [[ "${NUVIO_TEST_APP_STORAGE:-}" == 1 ]];then
 LD_BIND_NOW=1 NUVIO_TEST_BLOCK_LSTAT=1 python3 "$R/tests/video_downloads_test.py" "$R/test-output/downloads/downloads-host" \
 Downloads.test_complete_bytes_private_modes_and_offline_decode_after_restart Downloads.test_disconnect_resumes_with_validated_range_and_exact_video Downloads.test_profiles_do_not_share_files_or_library Downloads.test_saved_subtitles_reload_offline_private_and_profile_scoped Downloads.test_app_storage_unknown_zero_and_diagnostic_restart Downloads.test_file_failure_stages_persist_without_destroying_saved_video Downloads.test_512mib_allocation_respects_reserve_despite_large_profile_quota
elif [[ "${NUVIO_TEST_EXPECT_LEGACY:-}" == 1 ]]; then
  NUVIO_TEST_BLOCK_LSTAT=1 python3 "$R/tests/video_downloads_test.py" "$R/test-output/downloads/downloads-host" Downloads.test_legacy_metadata_failure_reproduces_reported_error
elif [[ "${NUVIO_TEST_EXPECT_STORAGE_LEGACY:-}" == 1 ]]; then
  python3 "$R/tests/video_downloads_test.py" "$R/test-output/downloads/downloads-host" Downloads.test_legacy_privileged_space_error
else
  NUVIO_TEST_BLOCK_LSTAT=1 python3 "$R/tests/video_downloads_test.py" "$R/test-output/downloads/downloads-host"
fi
