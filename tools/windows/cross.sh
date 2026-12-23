#!/bin/bash
# Builds the Windows program on Linux: the IR that Blood writes, clang, and the headers and import libraries of mingw-w64 (UCRT).
# build/windows/opah.exe has the window, opah-cli.exe is the same program with a console for the command line.
#
# Needs clang and lld 21 or later, and on Fedora: ucrt64-headers ucrt64-crt ucrt64-winpthreads-static mingw64-gcc (for libgcc).
#   SYSROOT   the mingw folder with include/ and lib/   (default /usr/x86_64-w64-mingw32ucrt/sys-root/mingw)
#   GCC_LIB   the folder with libgcc.a and crtbegin.o   (default the newest in /usr/lib/gcc/x86_64-w64-mingw32)
#   LLD       the linker                                (default ld.lld)
#   JOBS      how many compilers at once                (default half of the processors)
#   WINE=1    adds a call that Wine's kernel32 lacks and Windows has, to try the program there
set -euo pipefail
cd "$(dirname "$0")/../.."
P=$PWD O=$PWD/build/windows; I=$O/ir
SYSROOT=${SYSROOT:-/usr/x86_64-w64-mingw32ucrt/sys-root/mingw}
GCC_LIB=${GCC_LIB:-$(ls -d /usr/lib/gcc/x86_64-w64-mingw32/* | sort -V | tail -1)}
JOBS=${JOBS:-$(( ($(nproc) + 1) / 2 ))}
mkdir -p "$O/cache"
rm -rf "$I"
blood build opah.main --emit-ir --target x86_64-pc-windows-msvc -o "$I" | grep -v '^emit-ir' || true
[ -f "$I/MANIFEST.txt" ] || { echo "blood wrote no IR" >&2; exit 1; }

# The code of Blood. An object is kept under the hash of its IR, so a second build compiles only what changed.
# (No links: Blood reads every folder of the project and refuses links in it.)
mkdir "$I/o"; cd "$I"
for f in *.ll; do
    h=$(md5sum < "$f" | cut -c1-32)
    echo "../cache/$h.o" >> objects
    [ -f "$O/cache/$h.o" ] || echo "$f $h"
done > todo
xargs -r -P "$JOBS" -L1 -a todo sh -c 'clang -c -O2 -march=x86-64-v2 -ffunction-sections -w --target=x86_64-pc-windows-msvc -fms-runtime-lib=dll "$1" -o "$0/$2.tmp" && mv "$0/$2.tmp" "$0/$2.o"' "$O/cache"

# The window's host, in C.
N=(--target=x86_64-w64-windows-gnu "--sysroot=$SYSROOT" -isystem "$SYSROOT/include")
host() { clang -c "$@" -O2 -std=c23 "${N[@]}" -DWIN32_LEAN_AND_MEAN -DNOMINMAX -DUNICODE -D_UNICODE -DCOBJMACROS -D_WIN32_WINNT=0x0A00 -Wno-everything -I native/p0000 -I native/p0000/win -I native/p0000/mac; }
for c in text_win shell_win uia_win; do host native/p0000/win/$c.c -o o/$c.o; done
host -include "$P/tools/windows/mingw_d3d12.h" native/p0000/win/d3d12_win.c -o o/d3d12_win.o

# What the C runtime of Microsoft has under other names in mingw-w64. Its start code also hands main a copy of the arguments;
# Blood knows by the pointer of the UCRT that it may read the wide command line, so main gets that one.
cat > shim.c <<'C'
int _fltused = 0x9875;
__asm__(".globl __chkstk\n__chkstk: jmp ___chkstk_ms\n");
char ***__p___argv(void);
int __real_main(int argc, char **argv, char **env);
int __wrap_main(int argc, char **argv, char **env) { (void)argv; return __real_main(argc, *__p___argv(), env); }
#ifdef FOR_WINE
#include <windows.h>
BOOL WINAPI opah_local_time(const void *zone, const SYSTEMTIME *from, SYSTEMTIME *to) { (void)zone; return SystemTimeToTzSpecificLocalTime(NULL, from, to); }
void *__imp_SystemTimeToTzSpecificLocalTimeEx = (void *)opah_local_time;
__asm__(".globl SystemTimeToTzSpecificLocalTimeEx\nSystemTimeToTzSpecificLocalTimeEx: jmp opah_local_time\n");
#endif
C
clang -c "${N[@]}" ${WINE:+-DFOR_WINE} shim.c -o o/shim.o

ls o/*.o >> objects
begin=$(ls "$SYSROOT/lib/crtbegin.o" "$GCC_LIB/crtbegin.o" 2>/dev/null | head -1)
link() {
    "${LLD:-ld.lld}" --wrap=main -m i386pep --stack 8388608 --gc-sections --subsystem "$1" -o "$O/$2" "$SYSROOT/lib/crt2.o" "$begin" @objects \
        -L"$SYSROOT/lib" -L"$GCC_LIB" --start-group -lmingw32 -lgcc -lgcc_eh -lmoldname -lmingwex -lucrt -lkernel32 -lsynchronization -lbcrypt \
        -lws2_32 -ld3d12 -ldxgi -ldwrite -ldcomp -ldwmapi -limm32 -lole32 -loleaut32 -ldxguid -luuid -luser32 -lgdi32 -lshell32 -ladvapi32 --end-group
}
link windows opah.exe
link console opah-cli.exe
ls -l "$O"/*.exe
