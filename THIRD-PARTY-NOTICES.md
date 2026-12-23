# Third-party notices

Opah is released under the [MIT licence](LICENSE). It holds or derives from these works:

| Work | Where in Opah | Licence |
|---|---|---|
| [rustyfiles](https://github.com/gelenmedya/rustyfiles), © 2026 Özer Güzel (gelenmedya) | The whole program is a port of it. The colours, and most texts in `app/word_tables.blood`, are its own. | MIT, [LICENSE](LICENSE) |
| [rarchive](https://github.com/gelenmedya/rarchive), © 2026 Özer Güzel | `arc/rar.blood`, `codecs/rar*.blood`, `codecs/ppmd.blood` follow it | MIT, [LICENSE](LICENSE) |
| [Blood](https://github.com/anomalyco/blood) | `pkg/ui` and `pkg/abi`, changed as `pkg/ui-changes.patch` shows; its packages `tar`, `xz`, `regex`, `image`, `svg`, `syntax` and its standard library are built into the program | MIT, [pkg/LICENSE-blood](pkg/LICENSE-blood) |
| [Lucide](https://lucide.dev), in part from Feather, © 2013 Cole Bemis | The shapes in `app/lines.blood` | ISC and MIT, [pkg/LICENSE-lucide](pkg/LICENSE-lucide) |
| [wayland-protocols](https://gitlab.freedesktop.org/wayland/wayland-protocols) | `pkg/ui/linux/third_party` | MIT, at the head of each file |
| The [Unicode](https://www.unicode.org) character data | The tables in `core/tables.blood`, and those in Blood's standard library | Unicode License V3, [pkg/LICENSE-unicode](pkg/LICENSE-unicode) |

Blood itself holds works of others; its own
[THIRD-PARTY-NOTICES.md](https://github.com/anomalyco/blood/blob/v0.0.19/THIRD-PARTY-NOTICES.md) lists them.

On Linux the program is shipped with [wgpu-native](https://github.com/gfx-rs/wgpu-native) (`libwgpu_native.so`), under the MIT licence or the
Apache License 2.0. It is fetched when building and is not part of this repository.

The programs that Opah starts when they are installed (`ffmpeg`, poppler, LibreOffice, ImageMagick, `ssh`, `gio`) are not part of it.

The logo and the pictures in `docs/images` were made for Opah and are under its licence. The icons of other programs in
`docs/images/desktop.png` belong to their owners.
