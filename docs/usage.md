# Using Opah

Start it with a folder, or with nothing for the start page. From a terminal `opah .` opens the folder you are in.

## The window

- The **sidebar** has your pinned folders, the drives, the servers and the tags. Drop items on a place to move them there,
  with `Ctrl` to copy them, or on a tag to give it. *Pin to sidebar* is in the context menu of a folder. `Ctrl+B` hides the sidebar.
- A click picks an item, with `Ctrl` one more, with `Shift` all up to it.
- `Ctrl+P` lists every command with its shortcut; type a part of its name. Nothing is only in a menu.
- **Two panes** (`F3`) work side by side: `F6` copies to the other one, `Shift+F6` moves.
- The **preview** (`F4`) shows the picked file. Films and sound play there with `Space`; PDF and documents have pages to turn.
- The button at the right end of the address bar opens the **Status Center**: what is being copied, how far it is, and a way to stop it.

## Shortcuts

| Keys | |
|---|---|
| `Enter`, `Backspace` or `Alt+Up` | open, up one level |
| `Alt+Left`, `Alt+Right`, `Alt+Home` | back, forward, start page |
| The back and forward buttons of the mouse | back, forward |
| `Ctrl+L` | type a path; `~`, `..` and `sftp://` work |
| `Ctrl+T`, `Ctrl+W`, `Ctrl+Tab` | new tab, close it, next tab |
| `Ctrl+C`, `Ctrl+X`, `Ctrl+V`, `Ctrl+D` | copy, cut, paste, duplicate |
| `Ctrl+Z` | undo the last move, rename, trash or copy (the copies go to the trash) |
| `Del`, `Shift+Del` | to the trash, delete for good |
| `F2` | rename; with several picked, by a pattern |
| `Ctrl+Shift+N` | new folder |
| `Ctrl+Shift+C` | copy the path |
| `Ctrl+A`, `Ctrl+I` | pick all, pick the others |
| `Ctrl+F`, `Ctrl+Shift+F` | filter this folder, search below it |
| `Ctrl+1`, `Ctrl+2` | list, grid |
| `Ctrl++`, `Ctrl+-`, `Ctrl` and the wheel | larger and smaller pictures in the grid |
| `F3`, `F4`, `Ctrl+B` | two panes, preview, sidebar |
| `Ctrl+H` | hidden items |
| `Ctrl+K` | compare the two panes |
| `Ctrl+J`, `Ctrl+P`, `Ctrl+,` | Status Center, all commands, settings |
| `F5` | read the folder again |

On a Mac `Ctrl` is `Cmd` and `Alt` is `Option`.

## Finding files

The filter and the search understand the same words:

| Text | Finds |
|---|---|
| `report` | names with that text; case does not matter |
| `*.pdf`, `img-?.png` | patterns for the whole name: `*` is anything, `?` one character |
| `ext:jpg,png` | files of these kinds, also with other words: `holiday ext:jpg` |
| `-ext:tmp` | everything but these kinds |
| `re:^IMG_\d+` | a regular expression |

In a search below the folder, accents may be left out too.

## Renaming many items

Pick them and press `F2`. The dialog has a pattern, find and replace, and letter case, and shows every new name before anything changes.

| In a pattern | Becomes |
|---|---|
| `{name}`, `{ext}` | the old name without its ending; the ending |
| `{n}`, `{n:03}` | a number; with three digits |
| `{date}`, `{created}`, `{today}` | the day the file was changed, was made, and today |

Names may swap places: renaming `1` to `2` and `2` to `1` at once works.

## Copying and moving

When a name is taken, Opah asks: keep both, replace, or skip. A file gets its
final name only when all of it is on the disk, so a copy that stops halfway leaves no half file under the right name.

## Archives

Open one like a folder and copy out what you need, or use *Extract here*. A locked one asks for its password. *Create archive…* makes zip and
7z, with a password if you type one. Changing an archive in place is not possible yet.

An archive that tries to write outside its folder is refused as a whole.

## Tags and comparison

The colours at the top of the context menu give a tag and take it away; the sidebar lists what has it. Tags are kept in a list of Opah's own
and follow an item that Opah moves or renames. Another program that moves the file does not tell Opah, so the tag is lost then.

`Ctrl+K` with two panes marks what is *only here*, *newer*, *older* or *different*. That looks at size and date; *Compare folders by content*
reads the files.

## Network

*Connect to a server…* or an address such as `sftp://user@host/path` in the address bar. SFTP goes through your own `ssh`, so
`~/.ssh/config`, keys, agent and jump hosts all count. SMB, FTP, WebDAV, NFS and MTP are mounted by `gio` and open as folders.

## Desktop and dock

`opah desktop` shows the files of your desktop folder over your wallpaper. `opah dock` is a bar with a start menu, search, pinned and running
programs, calendar, sound, light and network. Both take their place through X11, on Wayland through Xwayland. *Close the
dock* and *Close the desktop* are in their context menus.

## Where things are kept

| | Linux | macOS | Windows |
|---|---|---|---|
| Settings | `~/.config/opah` | `~/Library/Preferences/opah` | `%APPDATA%\opah` |
| Tags | `~/.local/share/opah` | `~/Library/Application Support/opah` | `%LOCALAPPDATA%\opah` |
| Cache | `~/.cache/opah` | `~/Library/Caches/opah` | `%LOCALAPPDATA%\opah` |

Thumbnails go to `~/.cache/thumbnails`, which other file managers read too. Opah reports nothing to anyone. It uses the network when
you open a place on it, and opens your browser when you choose the web search of the dock.
