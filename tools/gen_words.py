#!/usr/bin/env python3
"""Writes app/word_tables.blood: the texts of the window in other languages.

The translations are those of RustyFiles (MIT, (c) 2026 Özer Güzel), found by their English text. What RustyFiles does not say is taken from
tools/words/LANGUAGE.tsv, lines of English, tab, translation; those win where both have a text.

usage: gen_words.py FOLDER_OF_RUSTYFILES_LOCALES [--missing LANGUAGE] > app/word_tables.blood"""
import collections, json, re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LITERAL = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
NAMES = {"en": "English", "tr": "Türkçe"}

def ours():
    """Every text of the program that may be shown: all literals of the window's code that look like words, and the reasons of failures."""
    found = {}
    files = [p for p in sorted([*(ROOT / "app").glob("*.blood"), ROOT / "dock/draw.blood"]) if p.name not in ("word_tables.blood", "lines.blood", "icons.blood", "places.blood", "jobs.blood")]
    texts = [p.read_text() for p in files]
    for p in ("app/places.blood", "app/jobs.blood"):
        texts += re.findall(r'tr(?:_with)?\([^\n]*|what: [^\n]*|USER_FOLDERS[^\n]*', (ROOT / p).read_text())
    texts += re.findall(r'=> "[^\n]*', (ROOT / "fs/archive.blood").read_text() + (ROOT / "core/rename.blood").read_text() + (ROOT / "net/sftp.blood").read_text())
    texts += re.findall(r'(?:Said \{ text:|note = |facts\.push|for \(key, label\)|nothing\()[^\n]*', "".join(p.read_text() for d in ("net", "media") for p in (ROOT / d).glob("*.blood")))
    texts += re.findall(r'TAG_NAMES[^\n]*', (ROOT / "fs/tags.blood").read_text())
    for t in texts:
        t = re.sub(r'(?m)^\s*//.*$', '', t)
        for m in LITERAL.finditer(t):
            s = m.group(1)
            # (a literal with a value inside is put together from parts that are translated one by one)
            if s.startswith('TAG:') or s == 'Hant' or s.startswith('{name}') or '$' in s or '\\' in s or len(s) < 2: continue
            if not (re.match(r'[A-Z1-9{“]', s) and re.search(r'[a-z]{2}', s) or s.islower() and s in LOWER or s == 'UPPERCASE'): continue
            if s != 'UPPERCASE' and re.search(r'^(Ctrl|Shift|Alt|F\d|Enter|Del$)|^[A-Z0-9_]+$|SSH_|XDG_|^PlayPause$|^WallPaper$|^Opah', s): continue
            found[s] = True
        # (texts inside a literal with a value)
        for s in re.findall(r'\btr(?:_with)?\("([^"$\\]+)"', t): found[s] = True
    return sorted(found)

LOWER = {"free", "only here", "newer", "older", "different", "bytes", "lowercase", "ready to move, paste them with Ctrl+V", "ready to copy, paste them with Ctrl+V", "based on rustyfiles by Özer Güzel"}

# What RustyFiles says in other words.
SAME = {
    "Trash": "Recycle Bin", "Move to the trash": "Move to Recycle Bin", "Empty the trash": "Empty Recycle Bin", "Empty the trash…": "Empty Recycle Bin", "The trash is empty": "The Recycle Bin is empty",
    "Moving to the trash": "Moving to Recycle Bin:", "Delete permanently…": "Delete permanently", "Deleting": "Permanently deleting:", "Compressing": "Compressing:", "Extracting": "Extracting:",
    "1 item": "{n} item", "1 item selected": "{n} item selected", "The password is wrong": "wrong password", "Permission denied": "Access denied", "This is not a regular expression": "Invalid regular expression",
    "A name cannot be empty": "The name cannot be empty", "Unpacked size": "Unpacked:", "Could not be started": "Could not be started:", "Stopped": "Cancelled", "Black": "Black (OLED)", "Windows keeps this name for a device": "Reserved Windows name", "The name is taken": "The file already exists", "Video": "Videos", "Pink": "Rose", "Teal": "Turquoise",
}

def quoted(s): return s.replace('\\', '\\\\').replace('"', '\\"').replace('$', '$$').replace('\n', ' ')

def main():
    folder = Path(sys.argv[1])
    source = json.loads((folder / "_source.json").read_text())
    want = ours()
    by_en = collections.defaultdict(list)
    for e in source:
        en = re.sub(r'\{[a-z]+\}', '{}', e["en"]) if len(re.findall(r'\{[a-z]+\}', e["en"])) == 1 else e["en"]
        by_en[en.split("\t")[0]].append(e)
    own = {p.stem: dict(l.rstrip("\n").split("\t", 1) for l in p.open() if "\t" in l) for p in (ROOT / "tools/words").glob("*.tsv")}
    codes = sorted(p.stem for p in folder.glob("*.json") if not p.stem.startswith("_") and p.stem != "en")
    tables = {}
    for code in codes + ["tr"]:
        if code in tables: continue
        table = {e["id"]: e["tr"] for e in source} if code == "tr" else json.loads((folder / f"{code}.json").read_text())
        out = {}
        for en in want:
            said = collections.Counter()
            for e in by_en.get(en, []) or by_en.get(re.sub(r'\{[a-z]+\}', '{}', SAME.get(en, "?")), []):
                t = table.get(e["id"])
                if isinstance(t, str) and t.strip():
                    t = t.split("\t")[0]
                    if "{}" in en: t = re.sub(r'\{[a-z]+\}', '{}', t)
                    if en.startswith("1 "): t = t.replace("{}", "1").replace("{n}", "1")
                    if en in SAME: t = re.sub(r'\s*[:：→]\s*$', '', t) + ("…" if en.endswith("…") else "")
                    said[t] += 1
            if said: out[en] = said.most_common(1)[0][0]
        out.update({k: v for k, v in own.get("es-ES" if code == "es-419" else code, {}).items() if k in want})
        tables[code] = out
    if "--missing" in sys.argv:
        code = sys.argv[-1]
        print("\n".join(w for w in want if w not in tables[code]))
        return
    names = dict(NAMES)
    listed = folder.parent / "src/i18n.rs"
    names.update(json.loads((ROOT / "tools/words/names.json").read_text()))
    print("/// The texts of the window in other languages: those of RustyFiles (MIT, © 2026 Özer Güzel) and tools/words. Made by tools/gen_words.py.")
    print("namespace opah\n")
    order = ["en"] + sorted(tables, key=lambda c: names.get(c, c).lower())
    print(f"pub const LANGUAGES: [(str, str); {len(order)}] = [" + ", ".join(f'("{c}", "{names.get(c, c)}")' for c in order) + "]\n")
    print("/// Lines of English, a tab, and the translation; nothing for a language without a table.\nfn table_of(language: str) -> str {\n    match language {")
    for c in sorted(tables): print(f'        "{c}" => TABLE_{re.sub("[^A-Z0-9]", "_", c.upper())}')
    print('        _ => ""\n    }\n}\n')
    for c in sorted(tables):
        body = "\\n".join(f"{quoted(k)}\\t{quoted(v)}" for k, v in tables[c].items())
        print(f'const TABLE_{re.sub("[^A-Z0-9]", "_", c.upper())}: str = "{body}"')
    print(f"{len(want)} texts; " + ", ".join(f"{c} {len(tables[c])}" for c in sorted(tables)), file=sys.stderr)

main()
