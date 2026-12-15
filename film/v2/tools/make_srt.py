# Captions (.srt) for YouTube from the edit: VOICE cues in remotion/src/nhtd/data.ts + speech spans + script text.
import json, re
data = open('remotion/src/nhtd/data.ts').read()
cues = re.findall(r"\['(c\d\d)', ([\d.]+)\]", data)
sp = json.load(open('vo_final/spans.json'))
txt = {l['id']: l['text'] for l in json.load(open('vo_final/lines.json'))['lines']}
fix = {'UI': 'ui', 'two a.m.': '2 a.m.', 'Ninety-eight': '98', 'ninety-eight': '98'}
def ts(t): h, r = divmod(t, 3600); m, s = divmod(r, 60); return f"{int(h):02}:{int(m):02}:{int(s):02},{int(round((s % 1) * 1000)):03}"
out = []
for i, (cid, at) in enumerate(cues, 1):
    at = float(at); s = sp[cid]; t = re.sub(r'\[[^\]]*\]', '', txt[cid]); t = re.sub(r'\s+', ' ', t).strip()
    for a, b in fix.items(): t = t.replace(a, b)
    out.append(f"{i}\n{ts(at)} --> {ts(at + s['b'] - s['a'] + 0.15)}\n{t}\n")
open('nobody-has-to-die.srt', 'w').write('\n'.join(out)); print(len(out), 'captions')
