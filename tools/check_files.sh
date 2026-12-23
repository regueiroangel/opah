#!/bin/bash
# Runs the file operations of a built program on real files and compares what they leave with what they must leave.
# usage: check_files.sh PROGRAM WORK_FOLDER [FOLDER_ON_ANOTHER_DISK]
set -u
OPAH=$(realpath "$1"); W=$(realpath -m "$2"); OTHER=${3:-}
rm -rf "$W/check"; mkdir -p "$W/check"; cd "$W/check" || exit 1
export XDG_DATA_HOME=$W/check/data
bad=0
ok() { if eval "$2"; then echo "ok    $1"; else echo "WRONG $1"; bad=1; fi; }
snap() { (cd "$1" && find . -printf '%P\t%y\t%m\t%l\t%T@\n' | sort; find . -type f -print0 | sort -z | xargs -0 -r sha256sum); }

mk() { mkdir -p "$1/in/deep"; echo one >"$1/a.txt"; echo two >"$1/in/b"; head -c 9000000 /dev/urandom >"$1/in/deep/big"; ln -s ../a.txt "$1/in/link"; ln -s nowhere "$1/broken"; mkdir "$1/empty"; chmod 750 "$1/in"; chmod 400 "$1/in/b"; touch -d '2020-02-03 04:05:06.789' "$1/a.txt" "$1/in/deep"; printf x >"$1"/$'bad\xff'; }

mk src; snap src >want
"$OPAH" copy src out 2>/dev/null; ok "copy keeps the tree" 'diff -q want <(snap out/src) >/dev/null'
ok "copy leaves the source" 'diff -q want <(snap src) >/dev/null'
"$OPAH" copy src out 2>/dev/null; ok "a second copy keeps both" 'diff -q want <(snap "out/src (2)") >/dev/null && diff -q want <(snap out/src) >/dev/null'
"$OPAH" copy --replace src out 2>/dev/null; ok "a copy over the first merges" 'diff -q want <(snap out/src) >/dev/null && test $(ls -A out | wc -l) = 2'
echo changed >src/a.txt; mkdir keep; echo old >keep/a.txt; "$OPAH" copy src/a.txt keep 2>/dev/null
ok "a taken name loses nothing" 'grep -q old keep/a.txt && grep -q changed "keep/a (2).txt"'
"$OPAH" copy --skip src/in/b keep 2>/dev/null; echo mine >keep/b 2>/dev/null; "$OPAH" copy --skip src/in/b keep 2>/dev/null; ok "skip leaves it" 'test $(ls keep | wc -l) = 3'
"$OPAH" copy --replace src/a.txt keep; ok "replace" 'grep -q changed keep/a.txt && test $(ls -A keep | wc -l) = 3'
"$OPAH" copy src src/in 2>/dev/null; ok "a folder does not go into itself" 'test $? != 0 && test ! -e src/in/src'
# (root writes everywhere)
[ "$(id -u)" = 0 ] || { mkdir ro; chmod 500 ro; "$OPAH" copy src/a.txt ro 2>/dev/null; ok "a copy into a read-only folder fails" 'test $? != 0'; chmod 700 ro; }

snap src >want; "$OPAH" move src moved 2>/dev/null; ok "move on one disk" 'diff -q want <(snap moved/src) >/dev/null && test ! -e src'
if [ -n "$OTHER" ]; then
  D=$(mktemp -d "$OTHER/opah.XXXX"); "$OPAH" move moved/src "$D" 2>/dev/null
  ok "move to another disk" 'diff -q want <(snap "$D/src") >/dev/null && test ! -e moved/src'
  "$OPAH" trash "$D/src" 2>/dev/null; ok "trash from another disk" 'test ! -e "$D/src" && diff -q want <(snap data/Trash/files/src) >/dev/null'
  "$OPAH" restore "$D/src" 2>/dev/null; ok "restore to another disk" 'diff -q want <(snap "$D/src") >/dev/null && test ! -e data/Trash/info/src.trashinfo'
  "$OPAH" move "$D/src" moved 2>/dev/null; rmdir "$D"
fi
mv moved/src src; mkdir -p 'dir ç%'; echo 1 >'dir ç%/f 1.txt'; echo 2 >f.txt
"$OPAH" trash "$PWD/dir ç%/f 1.txt" f.txt 2>/dev/null; mkdir z; echo 3 >z/f.txt; "$OPAH" trash z/f.txt src 2>/dev/null
ok "trash takes them" 'test ! -e f.txt && test ! -e src && test ! -e z/f.txt && test -e "data/Trash/files/f 1.txt"'
ok "the records are those of freedesktop.org" 'grep -qx "Path=$PWD/dir%20%C3%A7%25/f%201.txt" data/Trash/info/f\ 1.txt.trashinfo && test $(ls data/Trash/info | wc -l) = $(ls data/Trash/files | wc -l)'
echo taken >f.txt; "$OPAH" restore f.txt 2>/dev/null; ok "restore never replaces" 'test $? != 0 && grep -q taken f.txt'
rm f.txt; rmdir z; "$OPAH" restore all 2>/dev/null; ok "restore brings all back, folders made again" 'grep -q 2 f.txt && grep -q 3 z/f.txt && grep -q 1 "dir ç%/f 1.txt" && diff -q want <(snap src) >/dev/null && test -z "$(ls data/Trash/info data/Trash/files | grep -v :)"'
"$OPAH" trash "$PWD/data/Trash/files" 2>/dev/null; ok "the trash does not go into itself" 'test $? != 0 && test -d data/Trash/files'
echo t >t1; "$OPAH" trash t1 2>/dev/null; "$OPAH" trash-empty yes; ok "empty" 'test -z "$(ls -A data/Trash/info data/Trash/files | grep -v :)"'

mkdir names; for i in 1 2 3; do echo $i >names/p$i.jpg; done
"$OPAH" rename 'trip_{n:03}' names/p1.jpg names/p2.jpg names/p3.jpg; ok "rename many" 'grep -q 3 names/trip_003.jpg && test $(ls names | wc -l) = 3'
mkdir swap; echo 1 >swap/1; echo 2 >swap/2; "$OPAH" rename '{n}' swap/2 swap/1; ok "names swapped" 'grep -q 2 swap/1 && grep -q 1 swap/2 && test $(ls -A swap | wc -l) = 2'
"$OPAH" rename same swap/1 swap/2 2>/dev/null; ok "two of one name are refused" 'test $? != 0 && test -e swap/1'

chmod 600 src/in/b
rm src/$'bad\xff' src/in/deep/big; head -c 300000 /dev/zero >src/in/deep/big
"$OPAH" zip pack.zip src >/dev/null; ok "unzip reads the zip" 'mkdir u && (cd u && python3 -I -c "import zipfile,sys; z=zipfile.ZipFile(\"../pack.zip\"); assert z.testzip() is None; print(len(z.namelist()))" >/dev/null)'
# (one thing in an archive is unpacked without a folder around it; the program prints where)
p=$("$OPAH" extract pack.zip 2>/dev/null); ok "zip and back" 'test -d "$p" && diff -r --no-dereference src "$p"'
for k in "tar:" "tar.gz:-z" "tar.zst:--zstd" "tar.xz:-J"; do n=${k%%:*}; tar -c ${k#*:} -f "t-$n.$n" src; p=$("$OPAH" extract "t-$n.$n" 2>/dev/null); ok "$n" 'test -d "$p" && diff -r --no-dereference src "$p"'; done
python3 -I - <<'P'
import zipfile, tarfile, io
z = zipfile.ZipFile('evil.zip', 'w'); z.writestr('../escaped', 'x'); z.close()
i = zipfile.ZipInfo('l'); i.external_attr = 0o120777 << 16
z = zipfile.ZipFile('evil2.zip', 'w'); z.writestr(i, '../..'); z.close()
def member(n, **k):
    t = tarfile.TarInfo(n)
    for a, b in k.items(): setattr(t, a, b)
    return t
t = tarfile.open('evil.tar', 'w'); t.addfile(member('../escaped', size=1), io.BytesIO(b'x')); t.close()
t = tarfile.open('evil2.tar', 'w'); t.addfile(member('s', type=tarfile.SYMTYPE, linkname='/tmp')); t.addfile(member('s/escaped', size=1), io.BytesIO(b'x')); t.close()
P
for f in evil.zip evil2.zip evil.tar evil2.tar; do "$OPAH" extract $f >/dev/null 2>&1; ok "$f is refused and leaves nothing" 'test $? != 0 && test ! -e escaped && test ! -e /tmp/escaped && test ! -e ${f%.*}'; done

ln -s "$PWD/src" way; "$OPAH" delete way; ok "deleting a link keeps what it leads to" 'test ! -L way && test -e src/a.txt'
"$OPAH" delete src out keep; ok "delete" 'test ! -e src && test ! -e out && test ! -e keep'
cd /; rm -rf "$W/check"
exit $bad
