# Changelog

The form is that of [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), the numbers are those of
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). Before 1.0 anything may change between versions.

## [Unreleased]

## [0.1.1] - 2026-12-23

### Fixed

- The back and forward buttons of the mouse now go back and forward.
- On macOS, releasing one of those buttons no longer counts as releasing the middle button.

### Added

- A Windows installer, and one-line install scripts for Linux, macOS and Windows.
- `opah.codecs`: the archive decoders as a Blood library of their own.

## [0.1.0] - 2026-12-23

The first version: rustyfiles, as of its commit 5af6b4a9, written again in Blood.

### Added

- The window: tabs, two panes, list and grid, a start page, settings, light, dark and black themes, 49 languages.
- Copy, move, rename, trash and delete with progress and undo; renaming of many items by a pattern, by find and replace, or by letter case.
- Filter, search in subfolders, duplicates, disk usage, comparison of two folders, colour tags.
- Previews and thumbnails of text, code, photos, PDF, office documents, films, sound, fonts, comics and archives; films and sound play.
- Reading of zip, 7z, RAR 4 and 5, ISO and tar, locked ones too; making of zip and 7z.
- Converters for photos, films, sound, documents, tables and PDF pages.
- SFTP, and the network places of the desktop.
- `opah desktop` and `opah dock`.
- A command line with everything but the window.
- Builds for Linux and, hardly tried, Windows and macOS: see [docs/status.md](docs/status.md).

[Unreleased]: https://github.com/regueiroangel/opah/compare/v0.1.1...HEAD
[0.1.1]: https://github.com/regueiroangel/opah/compare/v0.1.0...v0.1.1
[0.1.0]: https://github.com/regueiroangel/opah/releases/tag/v0.1.0
