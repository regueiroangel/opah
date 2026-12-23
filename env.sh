# shellcheck shell=sh
# For blood check, test and build by hand: . ./env.sh
export WGPU_DIR="${WGPU_DIR:-$PWD/.deps/wgpu}"
export BLOOD_CC="$PWD/tools/cc" LD_LIBRARY_PATH="$WGPU_DIR/lib"
