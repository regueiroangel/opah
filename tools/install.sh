#!/bin/sh
# Installs the built program for one user, or for all with PREFIX=/usr/local; DESTDIR is for packages.
# usage: tools/install.sh [--remove]
set -e
cd "$(dirname "$0")/.."
root=${DESTDIR:-}${PREFIX:-$HOME/.local}
files="bin/opah lib/opah/opah lib/opah/libwgpu_native.so share/applications/opah.desktop share/icons/hicolor/scalable/apps/opah.svg
share/metainfo/io.github.regueiroangel.opah.metainfo.xml share/licenses/opah/LICENSE share/licenses/opah/THIRD-PARTY-NOTICES.md
share/licenses/opah/LICENSE-blood share/licenses/opah/LICENSE-lucide share/licenses/opah/LICENSE-unicode"
if [ "${1:-}" = --remove ]; then
    for f in $files; do rm -f "$root/$f"; done
    rmdir "$root/lib/opah" "$root/share/licenses/opah" 2>/dev/null || true
    echo "removed from $root"
    exit 0
fi
[ -x build/opah ] || { echo "nothing built yet: run tools/build.sh" >&2; exit 1; }
# The program looks for its library beside itself, so both go into a folder of their own.
install -Dm755 build/opah "$root/lib/opah/opah"
install -Dm755 build/libwgpu_native.so "$root/lib/opah/libwgpu_native.so"
mkdir -p "$root/bin"
ln -sf ../lib/opah/opah "$root/bin/opah"
install -Dm644 data/opah.desktop "$root/share/applications/opah.desktop"
install -Dm644 assets/opah.svg "$root/share/icons/hicolor/scalable/apps/opah.svg"
install -Dm644 -t "$root/share/metainfo" data/io.github.regueiroangel.opah.metainfo.xml
install -Dm644 -t "$root/share/licenses/opah" LICENSE THIRD-PARTY-NOTICES.md pkg/LICENSE-blood pkg/LICENSE-lucide pkg/LICENSE-unicode
if [ -z "${DESTDIR:-}" ]; then
    if command -v update-desktop-database >/dev/null; then update-desktop-database -q "$root/share/applications" || true; fi
    if command -v gtk-update-icon-cache >/dev/null; then gtk-update-icon-cache -qtf "$root/share/icons/hicolor" 2>/dev/null || true; fi
fi
echo "installed in $root"
case ":$PATH:" in *":$root/bin:"*) ;; *) [ -n "${DESTDIR:-}" ] || echo "$root/bin is not in PATH" ;; esac
