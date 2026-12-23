#!/usr/bin/env python3
"""Makes the files the benchmark works on: a list of names, a folder with that many items, and a tree to copy. The same every time.

usage: make_data.py FOLDER [NAMES] [TREE_FILES]"""
import os, random, sys

WORDS = ("report invoice photo IMG_ Año niño Über straße café résumé file data budget Çelik ğüzel İstanbul ışık naïve Привет мир "
         "Ελλάδα 白菜 苹果 东京 かな カナ 한국 final draft copy v2 notes TODO readme screenshot").split()
ENDINGS = "txt pdf JPG png rs md tar.gz MP4 docx xlsx".split()


def name(r):
    k = r.random()
    if k < .35: return f"{r.choice(WORDS)}{r.randint(0, 99999):0{r.choice([1, 3, 5])}d}.{r.choice(ENDINGS)}"
    if k < .6: return f"{r.choice(WORDS)} {r.choice(WORDS)} ({r.randint(1, 300)}).{r.choice(ENDINGS)}"
    if k < .75: return f"IMG_{r.randint(20100101, 20261231)}_{r.randint(0, 235959):06d}.jpg"
    if k < .85: return f"{r.choice('._-~#')}{r.choice(WORDS)}{r.randint(0, 999)}"
    if k < .95: return "".join(r.choice("abcXYZ0129 ._-éñü") for _ in range(r.randint(3, 30))).strip() or "x"
    return f"{r.choice(WORDS).upper()}-{r.choice(WORDS)}-{r.randint(0, 10 ** r.randint(1, 25))}"


def names(path, count):
    r = random.Random(7)
    found = {}
    while len(found) < count: found[name(r)] = True
    out = list(found)
    r.shuffle(out)
    with open(path, "w") as f: f.write("\n".join(out) + "\n")
    return out


def flat(folder, all_names):
    r = random.Random(1)
    os.makedirs(folder)
    for i, n in enumerate(all_names):
        if n in (".", "..") or "/" in n: continue
        p = os.path.join(folder, n)
        if i % 50 == 0:
            os.makedirs(p, exist_ok=True)
            continue
        with open(p, "wb") as f: f.write(b"x" * r.randint(0, 40))
        os.utime(p, (1.6e9, r.randint(0, 1700000000) + r.random()))


def tree(root, count):
    r = random.Random(3)
    os.makedirs(root)
    folders = [root]
    for i in range(max(1, count // 40)):
        d = os.path.join(r.choice(folders[-50:]), f"dir {i} ñ")
        os.mkdir(d)
        folders.append(d)
    for i in range(count):
        p = os.path.join(r.choice(folders), r.choice(["a", "ü file", "b.c", "-x"]) + f"{i}.dat")
        if i % 97 == 0:
            os.symlink(r.choice(["../nowhere", "a0.dat"]), p)
            continue
        with open(p, "wb") as f: f.write(r.randbytes(r.choice([0, 10, 500, 4096, 20000, 70000 if i % 50 == 0 else 900])))
        os.chmod(p, r.choice([0o644, 0o600, 0o755, 0o444]))
        t = r.randint(10 ** 18, 17 * 10 ** 17)
        os.utime(p, ns=(t, t), follow_symlinks=False)


if __name__ == "__main__":
    at = sys.argv[1]
    os.makedirs(at)
    flat(f"{at}/flat", names(f"{at}/names.txt", int(sys.argv[2]) if len(sys.argv) > 2 else 100000))
    tree(f"{at}/tree", int(sys.argv[3]) if len(sys.argv) > 3 else 10000)
