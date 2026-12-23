# Benchmarks

Opah against the program it is a port of. The numbers of both come from the same machine, the same files and the same minutes, in turn.

## Files

Milliseconds; the median of seven rounds, of five for the copy, and the range. Bold is more than 5 % faster.

| | rustyfiles | Opah | rustyfiles, range | Opah, range |
|---|--:|--:|--:|--:|
| list 97,369 items, sorted | 182.4 | **42.2** | 178.4 to 186.6 | 41.1 to 44.3 |
| sort 100,000 names | 80.0 | **17.7** | 78.8 to 83.0 | 17.1 to 18.2 |
| filter `photo` | 14.1 | **8.2** | 14.0 to 14.2 | 8.1 to 9.2 |
| filter `*.pdf` | 27.4 | **14.5** | 27.2 to 28.1 | 14.3 to 15.1 |
| filter `re:^IMG_\d+` | **2.9** | 9.9 | 2.9 to 3.1 | 9.8 to 11.3 |
| search `readme` in `/usr` | 85.9 | **39.7** | 79.8 to 94.6 | 37.2 to 52.3 |
| search `*.so` in `/usr` | 87.1 | **42.0** | 78.9 to 99.3 | 39.5 to 47.7 |
| sizes of `/usr` | 88.0 | 91.6 | 84.5 to 93.4 | 86.9 to 100.9 |
| duplicates in a tree of 10,000 files | 31.9 | **12.8** | 28.0 to 33.0 | 12.4 to 16.8 |
| trash 5,000 items | 180.4 | **146.8** | 179.0 to 194.3 | 142.1 to 170.0 |
| delete a tree of 10,000 files | 145.1 | **96.1** | 143.2 to 149.8 | 90.5 to 99.3 |
| copy a tree of 10,000 files | 17,153 | **673.7** | 9,390 to 17,722 | 391.9 to 1,540 |

Lists, orders, filters, searches, sizes and duplicates were compared too: both gave the same answers. After each copy the script compares the
trees.

**The copy.** rustyfiles waits for the disk after every file. Opah waits once per batch, before any file of the batch gets its final name
([how](architecture.md#copying)). Neither leaves half a file under a real name after a power cut, but Opah can lose more of the last batch. The
difference depends on the disk more than on the programs; on one without a real flush it is small.

**Regular expressions** are slower: Rust's `regex` crate is better than Blood's package.

## The window

rustyfiles 1.3.3 (its AppImage) and Opah, started in turn on a folder of 97,369 items; medians of three.

| | rustyfiles | Opah |
|---|--:|--:|
| Rows on the screen after | 344 ms | **293 ms** |
| Memory (PSS) | 180 MB | **139 MB** |
| Processor time at rest | **1 ms/s** | 4 ms/s |
| On the disk, with the graphics library | 103 MB | **17 MB** |

rustyfiles does more ([what Opah lacks](status.md#what-rustyfiles-does-and-opah-does-not)), and some of its size and memory pays for that.

## How it was measured

- Intel Core i7-13620H, 16 GB, NVMe disk with btrfs, Fedora 45. An ordinary desktop was running beside it.
- rustyfiles is its own code at commit 5af6b4a9, built in release mode with `opt-level = 3` and thin LTO. A small program called the functions of
  its `rf-core` and `rf-linux` crates as its window does. It is not in this repository.
- The time is what each program measures around the work itself, without its own start. The caches of the system were warm: a round before
  the first is thrown away.

To repeat it for Opah, or for two versions of it:

```sh
python3 bench/make_data.py /path/to/data
python3 bench/compare.py /path/to/data /path/to/work old=/path/to/old/opah new=build/opah
```

The work folder is emptied. The script takes any program with the same commands and a last line such as `ms 12.345`.
