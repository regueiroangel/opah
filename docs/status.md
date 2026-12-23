# Status

What was tried, what was not, and what is missing, as of version 0.1.1.

## Linux

Tried on Fedora 45 with GNOME, on Wayland and Xwayland: 24 unit tests, 34 checks on real files, and every page of the window by hand, in
English, Japanese, Arabic, Hebrew, Russian, French, German and Spanish.

- Not tried on KDE, sway or other desktops. The theme, the accent colour, the wallpaper and the dock read GNOME's settings; elsewhere Opah falls
  back to its own.
- The desktop and the dock take their place through X11. Without Xwayland they do not work.
- *Connect to a server…* for SMB, FTP, WebDAV, NFS and MTP was written against `gio` but not tried with a real server. SFTP was.

- The back and forward buttons of the mouse were tried with events sent to the window on Xwayland, not with a real mouse on Wayland, and
  not at all on Windows or macOS.

## Windows

File commands (copy, move, zip, 7z, hashes, `$Recycle.Bin` trash and restore, delete) pass on real Windows (`windows-latest` in CI via
`tools/windows/try.ps1`). The window itself (Direct3D 12), tags and live folder updates were tried in Wine 11 only, not on Windows by hand; the
dock runs in Wine on a black ground because Wine lacks the part of Windows that makes it transparent.

- Not there: Explorer's own context menu, being the default file manager.

## macOS

Builds, links with its Objective-C/Metal host, and passes all 24 unit tests on macOS arm64 (`macos-15` in CI). The window itself has not been
opened or tried by hand on a Mac yet.

## The workflow

`.github/workflows/build.yml` builds and tests Linux (`ubuntu-24.04`), builds and tests macOS (`macos-15`), cross-builds Windows (in a
`fedora:45` container), and runs `tools/windows/try.ps1` on `windows-latest`. Tags (`v*`) create a release with all three archives and
`SHA256SUMS.txt`.

## What rustyfiles does and Opah does not

rustyfiles has over 500,000 lines; Opah is the part above, not all of it. Left out:

- Saved sessions, tabs dragged into a window of their own, the column and Photos views, grouping, the Shelf, the index of names.
- Dragging files to and from other programs. Copy, cut and paste of files works inside Opah only; the paths go to the clipboard.
- Changing archives in place, the separate quick look, Ferry (files to devices nearby), HyperDownload and the other add-ons.
- On Windows: the glass background and HyperIsland.

## Known limits

- RAR older than version 2.9, self-extracting archives, and zip with PPMd are not read. RAR files are read, never made.
- Arabic, Hebrew and Persian text runs from right to left, but the window is not mirrored.
- A change in a folder is seen by a look every second, not at once.
- At rest Opah uses about 4 ms of processor time a second, rustyfiles 1 ms.
