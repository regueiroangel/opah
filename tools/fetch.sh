#!/bin/sh
# Fetches what the build needs and the repository does not hold: Blood's packages, as package.lock names them, and on Linux wgpu-native, the
# graphics library, into .deps/wgpu, if it is the release this program is made for.
# usage: tools/fetch.sh [--packages]      with --packages no graphics library: for Windows and macOS, which draw without it
set -e
cd "$(dirname "$0")/.."
blood pkg fetch
if [ "${1:-}" = --packages ] || [ "$(uname)" != Linux ] || [ -n "${WGPU_DIR:-}" ]; then exit 0; fi
if [ -f .deps/wgpu/lib/libwgpu_native.so ]; then exit 0; fi
case $(uname -m) in
    x86_64) sum=cf614af80f23c6364a13f6569e7ae4ca7367ebf6062e3d3d6e80e205264636b4 ;;
    *) echo "no known wgpu-native for $(uname -m): build v29.0.0.0 yourself and set WGPU_DIR" >&2; exit 1 ;;
esac
mkdir -p .deps/wgpu
zip=.deps/wgpu.zip
curl -fL --proto '=https' -o "$zip" "https://github.com/gfx-rs/wgpu-native/releases/download/v29.0.0.0/wgpu-linux-$(uname -m)-release.zip"
echo "$sum  $zip" | sha256sum -c -
unzip -qo "$zip" -d .deps/wgpu
rm "$zip"
