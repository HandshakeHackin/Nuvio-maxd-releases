#!/usr/bin/env bash
# Keep fake console functions in a DSO to exercise real JUMP_SLOT relocations.
${HOST_CXX:-g++} -std=c++20 -O1 -fPIC -shared -I"$R/gl" \
 "$R/tests/app_storage_platform.cpp" -o "$R/test-output/downloads/libapp-storage-platform.so"
