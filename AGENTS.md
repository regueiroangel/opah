Opah is a file manager in Blood, a port of rustyfiles: the app is one package (`package.blood` and `.blood` files) and uses `codecs/`, the decoders as a library.

- `blood guide` has the syntax and the laws, `blood guide std` the signatures of the standard library, `blood guide list` all topics.
- `tools/fetch.sh` once in a new clone. Run `. ./env.sh` first, then `blood check` after every edit and `blood test` when it passes. `tools/build.sh` builds `build/opah`.
- Changes in `fs/`, `arc/` or `codecs/` also need `tools/check_files.sh build/opah WORK_FOLDER /dev/shm`; add a check for what you change.
- `docs/architecture.md` says where things are, `CONTRIBUTING.md` the habits of the code.
- No Rust and no other language in the program. Mark changes in `pkg/ui` with `opah:` and renew `pkg/ui-changes.patch`.
- `app/word_tables.blood`, `app/lines.blood` and `core/tables.blood` are made by scripts in `tools/`: change those, not the files.
- Texts of the window go through `tr("…")`.
- Put no links (symlinks) inside the project: Blood refuses them.
- Say what was not tried. Windows was only run in Wine and macOS never: see `docs/status.md`.
