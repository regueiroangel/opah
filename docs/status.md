# Status

What was tried, what was not, and what is missing, as of version 0.1.0.

## Linux

Tried on Fedora 45 with GNOME, on Wayland and Xwayland: 24 unit tests, 34 checks on real files, and every page of the window by hand, in
English, Japanese, Arabic, Hebrew, Russian, French, German and Spanish.

- Not tried on KDE, sway or other desktops. The theme, the accent colour, the wallpaper and the dock read GNOME's settings; elsewhere Opah falls
  back to its own.
- The desktop and the dock take their place through X11. Without Xwayland they do not work.
- *Connect to a server…* for SMB, FTP, WebDAV, NFS and MTP was written against `gio` but not tried with a real server. SFTP was.

## Windows

Tried in Wine 11 only: files, the recycle bin, archives, tags, and the window with a folder that changes. The dock runs there on a black ground,
because Wine lacks the part of Windows that makes it transparent.

- Not there: Explorer's own context menu, being the default file manager.

## macOS

Never run. The Blood code compiles for it, and every name it asks for exists in macOS or in the window's host. The host is in Objective-C and
was changed without a compiler at hand, so expect to mend something first.

## The workflow

`.github/workflows/build.yml` builds for all three and tries the Windows program on Windows. It has not run yet; its steps for Linux (Ubuntu
24.04, with tests and checks) and for building the Windows program (Fedora 45) were tried in containers.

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
