# Contributing to Opah

Thank you for thinking about it. Small things are welcome without asking: a mistake in a text, a missing translation, a bug with a clear cause.
For something larger, open an issue first, so that no work is done for nothing.

## Reporting a bug

Say what you did, what you expected and what happened. Add what `opah --version` prints, your system, and on Linux your desktop and whether it is
Wayland or X11. What the program writes when it is started from a terminal often shows the cause.

If files were lost or damaged, please say so in the title; those come first. Security problems go [another way](SECURITY.md).

## What is needed most

- **Windows and macOS.** Opah was never run on either: [docs/status.md](docs/status.md).
- **Translations** of the texts that 34 languages lack: [docs/translating.md](docs/translating.md).
- **Other Linux desktops** than GNOME: the theme, the wallpaper, the dock.

## Working on the code

[docs/building.md](docs/building.md) builds it, [docs/architecture.md](docs/architecture.md) says where things are. Before you send a change:

```sh
. ./env.sh
blood check && blood test
tools/build.sh && tools/check_files.sh build/opah /tmp/opah-work /dev/shm
```

Some habits of this code:

- **It is all Blood**, but for the hosts of `pkg/ui` in C and Objective-C, the build scripts, and the Python that writes tables. No other
  language comes in without a good reason.
- **Files come first.** Nothing is replaced without the user having said so. What is written gets its real name last. A failure is shown, never
  swallowed. If you touch `fs/`, `arc/` or `codecs/`, add a check to `tools/check_files.sh` that fails without your change.
- **The window never waits.** What may take longer than a frame is a job in `app/jobs.blood`.
- **Another program may be missing.** Everything in `media/tools.blood` can fail, and then only its feature is gone.
- **Texts** go through `tr("…")`, in plain English.
- **Comments** say why, or what one cannot see from the code. Lines are up to 140 characters where that helps.
- **Changes in `pkg/ui`** are marked with `opah:` and go into `pkg/ui-changes.patch` too.
- A claim of speed comes with numbers from [bench/](docs/benchmarks.md).

Say in the pull request what you tried and on which system. "Not tried on Windows" is a good sentence; a wrong "works everywhere" is not.

By sending a change you agree that it is under the [MIT licence](LICENSE). Everyone here keeps to the [code of conduct](CODE_OF_CONDUCT.md).
