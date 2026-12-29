[![BloodPkg](https://bloodpkg.org/badge/regueiroangel/opah.svg)](https://bloodpkg.org/pkg/regueiroangel/opah/)

<p align="center">
  <img src="assets/opah.svg" alt="" width="128">
</p>
<h1 align="center">Opah</h1>
<p align="center">
  A fast file manager with previews, tags and a dock, written in <a href="https://github.com/anomalyco/blood">Blood</a>.
  <br><br>
  <a href="#install">Install</a> ·
  <a href="docs/usage.md">Using it</a> ·
  <a href="docs/command-line.md">Command line</a> ·
  <a href="docs/benchmarks.md">Benchmarks</a> ·
  <a href="docs/architecture.md">How it works</a> ·
  <a href="CONTRIBUTING.md">Contributing</a>
</p>

![A folder of pictures with the preview of one](docs/images/window.png)

File managers have long been named after the sea: Nautilus, Dolphin, Nemo. The [opah](https://www.fisheries.noaa.gov/feature-story/warm-blood-makes-opah-agile-predator)
is the first fish known to keep its whole body warm, and that makes it fast. It has warm blood; so has this program.

Opah is a port of [rustyfiles](https://github.com/gelenmedya/rustyfiles) by Özer Güzel: its design and its way of doing things, written
again from Rust in Blood, with a window that is drawn on the graphics card and no toolkit behind it.

## Features

- **Files.** Tabs, two panes, list and grid. Copy and move with undo, and a question when a name is taken. The trash your desktop uses.
- **Many names at once.** Rename by a pattern such as `{date} {name} {n:03}`, by find and replace, or by letter case, with a preview.
- **Finding.** A filter as you type (`*.pdf`, `ext:jpg,png`, `re:^img_\d+`), search in subfolders, duplicates, disk usage.
- **Previews.** Text and code, photos (JPEG XL, AVIF, HEIC and SVG too), PDF, office documents, fonts, archives. Films and sound play in the
  pane. The same pictures are the thumbnails of the grid, in the cache that Linux file managers share.
- **Archives open like folders.** zip, 7z, RAR 4 and 5, ISO, and tar with gz, zst, xz or bz2. Locked zip, 7z and RAR ask for the password.
- **Converters.** Photos, films, sound, documents, tables and PDF pages, from the context menu.
- **Order.** Seven colour tags, and a comparison of two folders that marks what is newer, different or missing.
- **Network.** SFTP over the `ssh` you have, with its keys and known hosts. SMB, FTP, WebDAV, NFS and MTP through the desktop.
- **A desktop and a dock of its own**, if you want them: `opah desktop` and `opah dock`.
- **49 languages**, and light, dark and black themes.
- **Everything on the command line too**: `opah --help`.

| | |
|---|---|
| ![Two folders compared](docs/images/compare.png) | ![The first page of a PDF beside the list](docs/images/preview.png) |
| Two folders side by side, compared | PDF, office documents, films and code in the pane |
| ![The light theme with a context menu](docs/images/light.png) | ![The settings in Japanese](docs/images/japanese.png) |
| Light theme, tags in the menu | One of 49 languages |

![Desktop icons and the dock](docs/images/desktop.png)

## Status

**0.1.1, an early version.** Expect rough edges, and keep a backup of what you cannot lose, as with any young program that moves files.

| System | How far it is |
|---|---|
| Linux | Its home. Unit tests, file checks and every page of the window, on Fedora 45 with GNOME (Wayland and Xwayland). Other desktops: not tried. |
| Windows | Builds, and file commands, archives and the Recycle Bin pass on Windows (`windows-latest`). The window itself was only tried in Wine 11. |
| macOS | Builds and passes the 24 unit tests on macOS arm64 (`macos-15`). The window has not been tried by hand yet. |

What each of them lacks, and what rustyfiles does that Opah does not, is in [docs/status.md](docs/status.md).

## Install

**Windows** (x86_64): download [opah-windows-x86_64-setup.exe](https://github.com/regueiroangel/opah/releases/latest/download/opah-windows-x86_64-setup.exe) and open it, or paste this into PowerShell:

```powershell
irm https://raw.githubusercontent.com/regueiroangel/opah/main/install.ps1 | iex
```

**Linux** (x86_64) and **macOS** (Apple silicon): paste this into a terminal:

```sh
curl -fsSL https://raw.githubusercontent.com/regueiroangel/opah/main/install.sh | sh
```

On Linux it goes into `~/.local` and into the applications menu; it needs a Vulkan driver and the Wayland or X11, FreeType, HarfBuzz and Fontconfig libraries that a desktop has. On macOS it makes `Opah.app` in the Applications folder of your home.

The files themselves are on the [Releases](https://github.com/regueiroangel/opah/releases/latest) page, with `SHA256SUMS.txt`. The programs are not signed, so Windows SmartScreen may ask you to confirm the first run of the installer.

To uninstall: **Settings → Apps → Installed apps** on Windows; on Linux remove `~/.local/lib/opah`, `~/.local/bin/opah` and `~/.local/share/applications/opah.desktop`; on macOS delete `Opah.app`.

### Build from source

Building takes a minute or two. On Linux you need
[Blood 0.0.19](https://github.com/anomalyco/blood), clang 19 or later, a Vulkan driver, and a few development packages:

```sh
# Blood itself, into ~/.blood
curl -fsSL https://github.com/anomalyco/blood/raw/v0.0.19/tools/install/install.sh | BLOOD_VERSION=0.0.19 sh
# Fedora
sudo dnf install git clang unzip wayland-devel wayland-protocols-devel libxkbcommon-devel libxkbcommon-x11-devel libxcb-devel \
    freetype-devel harfbuzz-devel fontconfig-devel
# Debian, Ubuntu (on Ubuntu 24.04, whose clang is older, also: export CLANG=clang-19)
sudo apt install git clang-19 unzip libwayland-dev wayland-protocols libxkbcommon-dev libxkbcommon-x11-dev libxcb1-dev libxcb-randr0-dev \
    libxcb-xkb-dev libfreetype-dev libharfbuzz-dev libfontconfig-dev
```

```sh
git clone https://github.com/regueiroangel/opah && cd opah
tools/fetch.sh         # once: Blood's packages and the graphics library, checked against known hashes
tools/build.sh         # makes build/opah
tools/install.sh       # into ~/.local, with a menu entry; --remove takes it away again
```

`build/opah` also runs from where it is. Windows, macOS, packaging and all options are in [docs/building.md](docs/building.md).

Some work is left to programs you may already have. Without one, only what needs it is missing:

| Program | For |
|---|---|
| `ffmpeg`, `ffprobe` | films, sound, JPEG XL |
| `pdftoppm`, `pdfinfo` (poppler) | PDF |
| `soffice` (LibreOffice) | office documents |
| `magick` (ImageMagick) | rarer kinds of photos |
| `ssh` | SFTP |
| `gio` | SMB, FTP, WebDAV, NFS, MTP |

## Speed

Against rustyfiles' own Rust code on the same machine, medians in milliseconds, with the same answers from both:

| | rustyfiles | Opah |
|---|--:|--:|
| List a folder of 97,369 items | 182.4 | **42.2** |
| Sort 100,000 names | 80.0 | **17.7** |
| Search `readme` in `/usr` | 85.9 | **39.7** |
| Sizes of `/usr` | 88.0 | 91.6 |
| Copy 10,000 small files | 17,153 | **674** |
| Filter by a regular expression | **2.9** | 9.9 |
| Window with 97,369 items on the screen | 344 | **293** |

It is not faster at everything, and the copy depends on the disk and has a reason you should know. The whole table, the method and the script are in
[docs/benchmarks.md](docs/benchmarks.md).

## Contributing

Reports, translations and code are welcome; [CONTRIBUTING.md](CONTRIBUTING.md) says how. Two things would help most: someone who runs it on
**Windows** or **macOS**, and the missing texts of 34 [languages](docs/translating.md). Please report security problems
[privately](SECURITY.md).

## Thanks

- **[rustyfiles](https://github.com/gelenmedya/rustyfiles)** by Özer Güzel (gelenmedya), which Opah is a port of: the design, the
  behaviour, most of the translations, and [rarchive](https://github.com/gelenmedya/rarchive), which the RAR reader follows.
- **[Blood](https://github.com/anomalyco/blood)**, the language, whose `ui` package Opah carries with changes.
- **[wgpu-native](https://github.com/gfx-rs/wgpu-native)** for the graphics and **[Lucide](https://lucide.dev)** for the line icons.

## Licence

[MIT](LICENSE). Parts made by others are listed in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
