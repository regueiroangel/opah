# The command line

`opah` with nothing, a folder or an address opens the window. With a command it does the work of the window in a terminal or a script.

```sh
opah .                                      # this folder in the window
opah sftp://user@host/srv                   # a folder on another machine
opah search ~/Pictures 'img-2026* ext:jpg' --dump
opah copy --skip notes.txt photos /mnt/backup
opah rename '{date} {name} {n:03}' *.jpg
opah pack trip.7z photos                    # OPAH_PASSWORD=… locks it
opah convert webp *.png
opah compare photos /mnt/backup/photos --contents
opah hash download.iso 9f86d081…            # says which sum matches
```

## Commands

```text
opah [FOLDER]                 the window; also home:, settings:, trash:, tag:0 to tag:6 and sftp://user@host/path
opah desktop                  the icons of the desktop
opah dock                     the dock
opah --version

opah COMMAND ...
  ls FOLDER [ORDER]                  read and sort a folder (name, size, modified, type, name-desc)
  search FOLDER TEXT                 find names below a folder
  du FOLDER                          size, size on the disk, files and items in a folder
  dups FOLDER                        files with equal contents
  copy|move ITEM... FOLDER           a taken name gets a number, or --replace, or --skip
  delete ITEM...                     for good
  trash ITEM...                      also trash-all FOLDER, trash-list, restore NAME..., trash-empty yes
  rename PATTERN ITEM...             {name} {ext} {n} {n:03} {date} {created} {today}
  pack NEW.zip|NEW.7z ITEM...
  extract ARCHIVE [FOLDER]           zip, 7z, rar, iso, tar (gz, zst, xz, bz2)
  list ARCHIVE
  show ARCHIVE ITEM                  writes one item to standard output
  look FILE [PAGE]                   what the preview knows; --dump adds the first lines
  thumb FILE NEW.png [SIDE]          the picture of a file: photo, film, sound, PDF, document, comic, font
  hash FILE [SUM]                    MD5, SHA-1, SHA-256, SHA-512, CRC-32; with SUM, which one it is
  convert KIND FILE...               makes FILE.KIND beside each file
  kinds FILE...                      what the files can be converted to
  compare FOLDER FOLDER [--contents] what only one has, and what differs
  tag COLOUR ITEM...                 gives or takes red, orange, yellow, green, blue, purple, gray; tagged COLOUR lists
  net ls ADDRESS                     sftp://user@host/path; the password of ssh is read from OPAH_PASSWORD
  net get ADDRESS... FOLDER          also net put ITEM... ADDRESS, net rm ADDRESS..., net mkdir ADDRESS, net mv ADDRESS NAME
  net mount ADDRESS                  smb, ftp, dav, nfs, mtp through the desktop; prints the folder
The password of an archive is read from the variable OPAH_PASSWORD, where no list of processes shows it.
Times go to standard error. --dump prints what ls, search and dups found.```

## Good to know

- **Orders** of `ls` are `name`, `size`, `modified`, `type` and `name-desc`.
- **Results** go to standard output, times and complaints to standard error. `ls`, `search` and `dups` print what they found only with
  `--dump`: without it they are for measuring.
- **Exit codes:** 0 when all went well, 1 when something failed, 2 when the command was wrong.
- **Taken names:** `copy` and `move` add a number (`notes (2).txt`) unless `--replace` or `--skip` is given.
- **Passwords** are read from `OPAH_PASSWORD`, the user name for `net mount` from `OPAH_USER`. They are never arguments, which every
  program on the machine could read.
- `trash`, `restore` and `trash-empty` work on the trash of the desktop, not on one of their own. `delete` and `trash-empty yes` are final.
- A command wins over a folder of the same name: `opah dock` is the dock, `opah ./dock` the folder.
