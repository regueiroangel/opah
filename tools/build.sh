#!/bin/sh
# Builds the program into build/, with the graphics library beside it: that folder runs from anywhere.
# WGPU_DIR is an unpacked wgpu-native v29 release (include/ and lib/). Without it, tools/fetch.sh gets one into .deps/wgpu.
set -e
cd "$(dirname "$0")/.."
: "${WGPU_DIR:=$PWD/.deps/wgpu}"
export WGPU_DIR
[ -f "$WGPU_DIR/lib/libwgpu_native.so" ] || { echo "no wgpu-native in $WGPU_DIR: run tools/fetch.sh, or set WGPU_DIR" >&2; exit 1; }
export BLOOD_CC="$PWD/tools/cc" LD_LIBRARY_PATH="$WGPU_DIR/lib"
mkdir -p build
blood build opah.main -o build/opah
cp -u "$WGPU_DIR/lib/libwgpu_native.so" build/
