# How it works

About 19,000 lines of Blood in one package, without the vendored `pkg/ui`. Every file starts with a few lines on what it does; this page is the
map.

| Folder | What is in it |
|---|---|
| `core/` | Names, their order, filters, renaming, formats. It touches no disk, so most unit tests are here. |
| `fs/` | Reading and walking folders, copying, removing, the trash, tags, search, duplicates, comparison. |
| `arc/` | The formats of archives: zip, 7z, RAR and ISO. Tar and xz come from Blood's own packages. |
| `codecs/` | Their compressors, filters and AES: a package of its own (`opah.codecs`), with no access to the system, that other programs can add. |
| `net/` | SFTP, and the network places of the desktop. |
| `media/` | Previews, thumbnails, playing, converters, sums. |
| `os/` | The system calls that Blood's standard library lacks. |
| `app/` | The window. |
| `dock/` | The dock and its panels. |
| `cli.blood`, `main.blood` | The command line, and the choice between it and the window. |
| `pkg/ui` | Blood's package for windows, with changes. |

## The window

It is a loop of three parts. `app/state.blood` says what the window shows and draws nothing. `app/draw.blood` and its neighbours make the
picture from the state, all of it each time. Every click and key becomes a message, and `app/act.blood` is where messages change the state.
`app/orders.blood` holds the commands behind menus, buttons and shortcuts, so that each exists once.

Nothing slow happens there. `app/jobs.blood` has five lanes, each a thread with a queue: long work (copies, archives), looks (previews),
thumbnails, playing, and the network. A thumbnail so never waits for a copy. Results come back through one channel, and an event wakes the
window for them.

When the window opens on a folder, a thread reads the folder at the same time; that is why the rows are there with the first picture.

## Lists

`core/listing.blood` keeps all names of a folder end to end in one buffer, and 40 bytes per item beside it. A folder with 100,000 items is two
pieces of memory, not 100,000.

Names sort as people expect: `file2` before `file10`, accented letters beside their own. `core/natural.blood` turns each name into bytes whose
plain order is that order, so `core/order.blood` can sort with radix passes and never compares two names twice.

The filter looks through one buffer of folded names for the whole folder.

## Copying

Files are copied by several threads, by reference where the file system can. Each goes to a hidden name (`.opah-….part`) in the target
folder first. After a batch, one call flushes the file system, and only then do the files get their names. A power cut can leave hidden parts,
but no file under its real name with half its content. rustyfiles flushes after every file instead; most of the difference in the
[copy benchmark](benchmarks.md) is this.

The trash follows freedesktop.org's rules on Linux and the format of `$Recycle.Bin` on Windows, so other programs show the same items.

## Archives

The readers in `arc/` take nothing in an archive on trust. A name with `..`, an absolute path, or a link that leads out stops the unpacking
before it writes, and what was written is removed. Zip and 7z are made in the same careful way as copies: under a hidden name first.

RAR and PPMd follow [rarchive](https://github.com/gelenmedya/rarchive) by Özer Güzel.

## Other programs

`media/tools.blood` runs `ffmpeg`, `pdftoppm`, `soffice` and `magick`, each with a limit on time and output, and treats a missing one as a
missing feature. SFTP is spoken in `net/sftp.blood` over the pipes of `ssh -s sftp`; Opah handles no keys itself.

Thumbnails are those of the freedesktop.org cache: same names, same sizes, same dates inside. What Nautilus made, Opah uses, and the other way
round.

## Languages

The code says everything in English through `tr("…")`. `app/word_tables.blood` has the other languages; a missing text stays English.
[translating.md](translating.md) says how to add some.

## The changes in `pkg/ui`

Blood's `ui` lacked some things a file manager needs: all mouse buttons with modifiers, a title bar of the program's own, windows that are a
dock or a desktop, letters from other fonts for scripts the main one lacks, text from right to left, and timers that let the machine rest. They
are marked `opah:` in the code, and `pkg/ui-changes.patch` lists them all.
