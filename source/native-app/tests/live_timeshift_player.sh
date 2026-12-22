#!/usr/bin/env bash
set -euo pipefail
R=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
bash "$R/tests/build_player_host.sh" live-timeshift-player-host tests/live_timeshift_player_host.cpp network none
python3 "$R/tests/live_timeshift_player_test.py" "$R"
