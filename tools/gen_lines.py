#!/usr/bin/env python3
"""Writes app/lines.blood: line icons from Lucide (ISC) as strokes the canvas can draw.
usage: gen_lines.py FOLDER_OF_LUCIDE_SVGS > app/lines.blood"""
import math, re, sys, xml.etree.ElementTree as ET
from pathlib import Path

NAMES = """panel-left plus x minus square copy arrow-left arrow-right arrow-up refresh-cw house chevron-right chevron-down chevron-up chevron-left
square-terminal search list-checks monitor download file-text image music video hard-drive tag trash-2 settings network circle-plus scissors
clipboard-paste text-cursor-input share-2 wrench ellipsis list-filter arrow-up-down layout-grid list panel-right folder folder-plus file-plus
star clock lock archive play pause hash columns-2 git-compare eye eye-off check sun moon palette languages info circle-alert power wifi
volume-2 battery bell calendar app-window command undo-2 external-link arrow-left-right package server key-round zoom-in zoom-out
files chart-pie pin log-out circle-check loader-circle globe file square-check rotate-ccw folder-open zap layout-dashboard maximize usb link shrink bluetooth ethernet-port skip-back skip-forward volume-x bell-off battery-charging wifi-off""".split()

num = re.compile(r'[+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?')

def arc_ops(x0, y0, rx, ry, turn, large, sweep, x1, y1):
    if rx == 0 or ry == 0 or (x0 == x1 and y0 == y1): return [('L', x0, y0, x1, y1)]
    r = max(rx, ry)
    dx, dy = (x0 - x1) / 2, (y0 - y1) / 2
    d2 = dx * dx + dy * dy
    if d2 > r * r: r = math.sqrt(d2)
    k = math.sqrt(max(0, r * r - d2) / d2) * (-1 if large == sweep else 1)
    cx, cy = (x0 + x1) / 2 + k * dy, (y0 + y1) / 2 - k * dx
    a0, a1 = math.atan2(y0 - cy, x0 - cx), math.atan2(y1 - cy, x1 - cx)
    if sweep:
        while a1 < a0: a1 += 2 * math.pi
    else:
        while a1 > a0: a1 -= 2 * math.pi
    if a1 < a0: a0, a1 = a1, a0
    return [('A', cx, cy, r, a0, a1)]

def path_ops(d):
    out = []; x = y = sx = sy = 0.0; last = ''; cx = cy = 0.0
    for cmd, rest in re.findall(r'([MmLlHhVvCcSsQqTtAaZz])([^MmLlHhVvCcSsQqTtAaZz]*)', d):
        if cmd in 'Zz':
            if abs(x - sx) + abs(y - sy) > 1e-6: out.append(('L', x, y, sx, sy))
            x, y = sx, sy; last = 'z'; continue
        if cmd in 'Aa':
            v = []; s = rest
            while True:
                s = s.lstrip(' ,\n')
                if not s: break
                if len(v) % 7 in (3, 4): v.append(float(s[0])); s = s[1:]
                else: m = num.match(s); v.append(float(m.group())); s = s[m.end():]
        else: v = [float(n) for n in num.findall(rest)]
        n = {'M': 2, 'L': 2, 'H': 1, 'V': 1, 'C': 6, 'S': 4, 'Q': 4, 'T': 2, 'A': 7}[cmd.upper()]
        rel = cmd.islower()
        for i in range(0, len(v), n):
            a = v[i:i + n]; c = cmd.upper(); ox, oy = (x, y) if rel else (0, 0)
            if c == 'M':
                x, y = a[0] + ox, a[1] + oy
                if i == 0: sx, sy = x, y
                else: out.append(('L', px, py, x, y))
                px, py = x, y; last = 'M'; continue
            if c == 'L': nx, ny = a[0] + ox, a[1] + oy; out.append(('L', x, y, nx, ny))
            elif c == 'H': nx, ny = a[0] + ox, y; out.append(('L', x, y, nx, ny))
            elif c == 'V': nx, ny = x, a[0] + oy; out.append(('L', x, y, nx, ny))
            elif c == 'A': nx, ny = a[5] + ox, a[6] + oy; out += arc_ops(x, y, a[0], a[1], a[2], int(a[3]), int(a[4]), nx, ny)
            elif c in 'CS':
                if c == 'S': x1, y1 = (2 * x - cx, 2 * y - cy) if last in 'CS' else (x, y); a = [x1 - ox, y1 - oy] + a
                p = [a[k] + (ox if k % 2 == 0 else oy) for k in range(6)]
                out.append(('C', x, y, *p)); cx, cy = p[2], p[3]; nx, ny = p[4], p[5]
            else:
                if c == 'T': q = (2 * x - cx, 2 * y - cy) if last in 'QT' else (x, y); nx, ny = a[0] + ox, a[1] + oy
                else: q = (a[0] + ox, a[1] + oy); nx, ny = a[2] + ox, a[3] + oy
                out.append(('Q', x, y, *q, nx, ny)); cx, cy = q
            x, y = nx, ny; px, py = x, y; last = c
    return out

def shape_ops(e):
    t = e.tag.split('}')[1]; g = lambda k, d=0.0: float(e.get(k, d))
    if t == 'path': return path_ops(e.get('d'))
    if t == 'line': return [('L', g('x1'), g('y1'), g('x2'), g('y2'))]
    if t == 'circle': return [('A', g('cx'), g('cy'), g('r'), 0, 2 * math.pi)]
    if t in ('polyline', 'polygon'):
        v = [float(n) for n in num.findall(e.get('points'))]; p = list(zip(v[::2], v[1::2]))
        if t == 'polygon': p.append(p[0])
        return [('L', *a, *b) for a, b in zip(p, p[1:])]
    if t == 'rect':
        x, y, w, h = g('x'), g('y'), g('width'), g('height'); r = g('rx', e.get('ry', 0))
        return path_ops(f'M{x+r} {y}H{x+w-r}A{r} {r} 0 0 1 {x+w} {y+r}V{y+h-r}A{r} {r} 0 0 1 {x+w-r} {y+h}H{x+r}A{r} {r} 0 0 1 {x} {y+h-r}V{y+r}A{r} {r} 0 0 1 {x+r} {y}Z')
    if t == 'ellipse': raise SystemExit('ellipse')
    return []

codes = {'L': 0, 'A': 1, 'C': 2, 'Q': 3}
data, starts = [], []
for n in NAMES:
    starts.append(len(data))
    for e in ET.parse(Path(sys.argv[1]) / f'{n}.svg').getroot():
        for o in shape_ops(e):
            data.append(codes[o[0]]); data += [round(v * 1000) for v in o[1:]]
starts.append(len(data))
camel = lambda n: ''.join(p.capitalize() for p in re.sub(r'-?\d', '', n).split('-'))
print(f'''/// Line icons from Lucide (https://lucide.dev, ISC licence, see pkg/LICENSE-lucide), made by tools/gen_lines.py: every stroke of a 24 x 24 drawing.
namespace opah

@derive(Copy, Eq)
pub enum Line {{ {", ".join(camel(n) for n in NAMES)} }}

/// Where the strokes of each icon start.
const LINE_STARTS: [u32; {len(starts)}] = [{", ".join(map(str, starts))}]

/// 0: a line, from and to. 1: an arc, centre, radius, first and last angle. 2: a cubic curve. 3: a quadratic curve. In thousandths.
const LINE_DATA: [i32; {len(data)}] = [''')
for i in range(0, len(data), 30): print('    ' + ', '.join(map(str, data[i:i + 30])) + ',')
print(''']

pub fn Line.place(i: Line) -> u64 {
    match i {''')
for k, n in enumerate(NAMES): print(f'        .{camel(n)} => {k}')
print('''    }
}''')
