#!/usr/bin/env python3
"""Times the file work of one or more programs, in turn on the same files, and prints the medians.

usage: compare.py DATA WORK [--rounds N] [--copies N] [--search FOLDER] NAME=PROGRAM...

DATA is made by make_data.py. WORK is emptied; it should be on the same disk as DATA. A program takes the commands of opah
(ls, sortfile, filterfile, search, du, dups, trash-all, delete, copy) and writes "ms 12.345" at the end. The first round only warms the caches
and is not counted."""
import argparse, json, os, re, shutil, statistics, subprocess, sys

a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
a.add_argument("data"); a.add_argument("work"); a.add_argument("programs", nargs="+", metavar="NAME=PROGRAM")
a.add_argument("--rounds", type=int, default=7); a.add_argument("--copies", type=int, default=5)
a.add_argument("--search", default="/usr"); a.add_argument("--json", action="store_true")
a = a.parse_args()
data, work = os.path.realpath(a.data), os.path.realpath(a.work)
if data.startswith(work): sys.exit("WORK is emptied, so DATA must not lie in it")
programs = {n: os.path.realpath(p) for n, p in (x.split("=", 1) for x in a.programs)}
env = dict(os.environ, XDG_DATA_HOME=work + "/xdg")
times = {}


def run(what, who, *args):
    p = subprocess.run([programs[who], *args], capture_output=True, text=True, errors="replace", env=env)
    said = re.findall(r"^ms ([\d.]+)", p.stderr + p.stdout, re.M)
    if not said: sys.exit(f"{who} {what}: no time in what it wrote: {p.stderr[-300:]}")
    times.setdefault(what, {}).setdefault(who, []).append(float(said[-1]))


def flush(): subprocess.run(["sync", "-f", work], check=True)


def remove(path):
    subprocess.run(["chmod", "-R", "u+w", path], check=True)
    shutil.rmtree(path)


def in_turn(i): return list(programs) if i % 2 else list(programs)[::-1]


shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
for i in range(a.rounds + 1):
    if i == 1: times.clear()
    for who in in_turn(i):
        run("list the flat folder", who, "ls", f"{data}/flat")
        run("sort the names", who, "sortfile", f"{data}/names.txt")
        for q in ("photo", "*.pdf", r"re:^IMG_\d+"): run(f"filter {q}", who, "filterfile", f"{data}/names.txt", q)
        for q in ("readme", "*.so"): run(f"search {q} in {a.search}", who, "search", a.search, q)
        run(f"sizes of {a.search}", who, "du", a.search)
        run("duplicates in the tree", who, "dups", f"{data}/tree")
        os.makedirs(work + "/f")
        for k in range(5000):
            with open(f"{work}/f/ítem {k}.txt", "w") as f: f.write(str(k))
        flush()
        run("trash 5,000 items", who, "trash-all", work + "/f")
        assert not os.listdir(work + "/f"), f"{who} left items"
        os.rmdir(work + "/f"); shutil.rmtree(work + "/xdg")
        subprocess.run(["cp", "-a", f"{data}/tree", work + "/t"], check=True)
        flush()
        run("delete the tree", who, "delete", work + "/t")
        assert not os.path.exists(work + "/t"), f"{who} left files"
for i in range(a.copies):
    for who in in_turn(i):
        os.mkdir(work + "/o"); flush()
        run("copy the tree", who, "copy", f"{data}/tree", work + "/o")
        same = subprocess.run(["diff", "-rq", "--no-dereference", f"{data}/tree", work + "/o/tree"], capture_output=True).returncode == 0
        assert same, f"{who}: the copy differs"
        remove(work + "/o")
shutil.rmtree(work)

if a.json:
    json.dump(times, sys.stdout, indent=1, ensure_ascii=False)
else:
    names = list(programs)
    print("| median ms |", " | ".join(names), "|\n|---|" + "--:|" * len(names))
    for what, by in times.items(): print(f"| {what} |", " | ".join(f"{statistics.median(by[n]):,.1f}" for n in names), "|")
