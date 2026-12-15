#!/usr/bin/env python3
"""Turn an asciinema v2 .cast into screen states for the film's console pane.

Minimal terminal: printable text, CR, LF, BS, clear screen (ESC[2J / ESC[H), SGR colours (bold, dim,
30-37, 0). Output JSON: {"states": [[t, [line, ...]], ...]} where each line is a list of
[text, style] runs (style: "" | "b" | "d" | "31" ... joined with '+'). The text is never changed.
Usage: cast2json.py take.cast out.json [--from T0] [--to T1] [--last N]
"""
import json, re, sys

def main():
    src, dst = sys.argv[1], sys.argv[2]
    t_from = float(sys.argv[sys.argv.index('--from') + 1]) if '--from' in sys.argv else 0
    last = int(sys.argv[sys.argv.index('--last') + 1]) if '--last' in sys.argv else 10**6
    t_to = float(sys.argv[sys.argv.index('--to') + 1]) if '--to' in sys.argv else 1e9
    rows = sys.stdin if False else open(src).read().splitlines()
    lines = [[]]          # each line: list of (char, style)
    col = 0
    style = set()
    states = []
    pending = ''
    esc = re.compile(r'\x1b\[([0-9;?]*)([A-Za-z])')

    def put(ch):
        nonlocal col
        ln = lines[-1]
        while len(ln) < col: ln.append((' ', ''))
        st = '+'.join(sorted(style))
        if col < len(ln): ln[col] = (ch, st)
        else: ln.append((ch, st))
        col += 1

    def snapshot():
        out = []
        for ln in lines[-last:]:
            runs = []
            for ch, st in ln:
                if runs and runs[-1][1] == st: runs[-1][0] += ch
                else: runs.append([ch, st])
            out.append(runs)
        return out

    for row in rows[1:]:
        t, kind, data = json.loads(row)
        if kind != 'o': continue
        data = pending + data
        pending = ''
        cut = data.rfind('\x1b')
        if cut >= 0 and not esc.match(data, cut) and len(data) - cut < 16:
            data, pending = data[:cut], data[cut:]
        i = 0
        while i < len(data):
            m = esc.match(data, i)
            if m:
                args, cmd = m.group(1), m.group(2)
                if cmd == 'J' and args in ('2', ''): lines[:] = [[]]; col = 0
                elif cmd == 'H': col = 0
                elif cmd == 'm':
                    for a in (args or '0').split(';'):
                        if a in ('0', ''): style.clear()
                        elif a == '1': style.add('b')
                        elif a == '2': style.add('d')
                        elif a in ('22',): style.discard('b'); style.discard('d')
                        elif re.fullmatch(r'3[0-7]', a): style = {s for s in style if not re.fullmatch(r'3[0-7]', s)} | {a}
                        elif a == '39': style = {s for s in style if not re.fullmatch(r'3[0-7]', s)}
                i = m.end(); continue
            ch = data[i]; i += 1
            if ch == '\n': lines.append([]); col = 0
            elif ch == '\r': col = 0
            elif ch == '\b': col = max(0, col - 1)
            elif ch == '\x1b': pass
            elif ord(ch) >= 32: put(ch)
        if t_from <= t <= t_to:
            snap = snapshot()
            if states and states[-1][0] == round(t, 3): states[-1][1] = snap
            else: states.append([round(t, 3), snap])
    json.dump({'source': src, 'states': states}, open(dst, 'w'))
    print(f'{len(states)} states -> {dst}')

if __name__ == '__main__':
    main()
