# Building

Opah is one Blood package. [Blood](https://github.com/anomalyco/blood) **0.0.19** is the version it is built and tested with; the language is
young, and another version may not accept the code.

## Linux

You need clang 19 or later, a Vulkan driver, and the development files of Wayland, xkbcommon, xcb, FreeType, HarfBuzz and Fontconfig. The
[README](../README.md#install) has the package names for Fedora and Debian.

```sh
tools/fetch.sh      # Blood's packages, and wgpu-native v29.0.0.0 into .deps/wgpu, refused if its SHA-256 is another one
tools/build.sh      # build/opah, with libwgpu_native.so beside it
```

Set `CLANG` when your clang has another name, such as `clang-19`. Set `WGPU_DIR` to use a copy of wgpu-native you already have (a folder with `include/` and `lib/`). Its headers must be those of v29.

The program looks for `libwgpu_native.so` in its own folder, then in `../lib`, then where it was built. Keep the two files together.

A build takes a minute or two and, at its peak, somewhat over 2 GB of memory.

### Installing and packaging

`tools/install.sh` copies the program to `~/.local`, with the menu entry, the icon and the licences. It obeys `PREFIX` and `DESTDIR`:

```sh
sudo PREFIX=/usr/local tools/install.sh
DESTDIR=$PWD/package PREFIX=/usr tools/install.sh     # for a package
PREFIX=/usr/local tools/install.sh --remove
```

The program and its library go to `lib/opah/`, with a link in `bin/`.

To make Opah the program that opens folders: `xdg-mime default opah.desktop inode/directory`.

## Windows

The Windows program is built on Linux, from the intermediate code that Blood writes for that target.

```sh
sudo dnf install clang lld ucrt64-headers ucrt64-crt ucrt64-winpthreads-static mingw64-gcc   # Fedora
tools/fetch.sh --packages
tools/windows/cross.sh
```

It leaves two programs in `build/windows/`: `opah.exe` with the window, and `opah-cli.exe`, the same with a console for the command line. They
draw with Direct3D 12 and need no other files. The head of the script lists its settings. `WINE=1` adds a call that Wine lacks, to try the
program there.

On Windows, `tools/windows/try.ps1 opah-cli.exe` runs the file commands on files of its own and stops at the first wrong answer.

## macOS

```sh
tools/fetch.sh && mkdir -p build && blood build opah.main -o build/opah
```

It builds and passes the unit tests in CI on `macos-15`, though the window itself has not been tried by hand yet: see [status.md](status.md). It draws with Metal, so wgpu-native is not needed.

## Checking your build

```sh
. ./env.sh          # so that blood finds the graphics library
blood check         # types and effects, in seconds
blood test          # the unit tests
tools/check_files.sh build/opah /tmp/opah-work /dev/shm
```

The last one runs the built program on real files: copies, moves, the trash, renames and archives, with odd names, links, dates and
permissions, and archives made to escape their folder. The first folder is for its work and is emptied; the second should be on another disk
or file system, to try moves between the two.

## Files that are made by scripts

| File | Made by | From |
|---|---|---|
| `app/word_tables.blood` | `tools/gen_words.py` | rustyfiles' translations and `tools/words/` |
| `app/lines.blood` | `tools/gen_lines.py` | Lucide's SVG files |
| `core/tables.blood` | `tools/gen_tables.py` | the Unicode data of Python |

`pkg/ui` is Blood's own package with changes; `pkg/ui-changes.patch` holds them against Blood 0.0.19, for moving to a newer one.
