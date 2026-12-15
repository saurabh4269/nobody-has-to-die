#!/usr/bin/env python3
"""Build the codelab (claat markdown) from its source and the captured console transcripts.

    codelab/kill9-process-puzzles.src.md   prose, with markers like  @@run 3 2@@
    codelab/transcripts/level3.txt          real console output (tests/capture_codelab.py)
 -> codelab/kill9-process-puzzles/kill9-process-puzzles.md

A marker "@@run L I@@" becomes a console block with command I of level L's transcript and its real
output. Fails if a marker points at a command that was not captured.
"""
import os, re, shutil, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'codelab', 'kill9-process-puzzles.src.md')
OUT = os.path.join(ROOT, 'codelab', 'kill9-process-puzzles', 'kill9-process-puzzles.md')
PROMPT = 'k9:/tmp# '


def load(level):
    text = open(os.path.join(ROOT, 'codelab', 'transcripts', f'level{level}.txt')).read()
    blocks, cur = [], None
    for line in text.split('\n'):
        if line.startswith(PROMPT):
            cur = [line[len(PROMPT):], []]
            blocks.append(cur)
        elif cur is not None:
            cur[1].append(line)
    return [(cmd, '\n'.join(out).strip('\n')) for cmd, out in blocks]


def main():
    src = open(SRC).read()
    cache = {}

    def sub(m):
        level, idx = m.group(1), int(m.group(2))
        if level not in cache:
            cache[level] = load(level)
        cmd, out = cache[level][idx]
        body = f'{PROMPT}{cmd}' + (f'\n{out}' if out else '')
        return f'```console\n{body}\n```'

    result = re.sub(r'@@run (\w+) (\d+)@@', sub, src)
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    # images: every img/NAME.png the codelab references comes from ui/screenshots/ (live-view captures)
    img_dir = os.path.join(os.path.dirname(OUT), 'img')
    for name in sorted(set(re.findall(r'\]\(img/([\w.-]+\.png)\)', result))):
        shot = os.path.join(ROOT, 'ui', 'screenshots', name)
        if not os.path.exists(shot):
            sys.exit(f'missing screenshot: ui/screenshots/{name}')
        os.makedirs(img_dir, exist_ok=True)
        shutil.copyfile(shot, os.path.join(img_dir, name))
    open(OUT, 'w').write(result)
    left = re.findall(r'@@[^@]+@@', result)
    if left:
        sys.exit(f'unresolved markers: {left}')
    print(f'wrote {os.path.relpath(OUT, ROOT)} ({len(result.splitlines())} lines)')


if __name__ == '__main__':
    main()
