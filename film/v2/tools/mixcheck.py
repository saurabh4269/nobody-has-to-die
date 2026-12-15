# Cut every VO line's window out of the FINAL film's mix and transcribe it (el.py check), to catch masking.
# Usage: python3 tools/mixcheck.py film.mp4 OUTDIR
import json, os, re, subprocess, sys
film, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
data = open('remotion/src/nhtd/data.ts').read()
cues = re.findall(r"\['(c\d\d)', ([\d.]+)\]", data)
sp = json.load(open('vo_final/spans.json'))
txt = {l['id']: l['text'] for l in json.load(open('vo_final/lines.json'))['lines']}
lines = []
for cid, at in cues:
    a = float(at) - 0.1; b = float(at) + sp[cid]['b'] - sp[cid]['a'] + 0.15
    f = f'{cid}.wav'
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-ss', f'{a:.3f}', '-to', f'{b:.3f}', '-i', film, '-vn', '-ac', '1', '-ar', '48000', os.path.join(out, f)], check=True)
    lines.append({'id': cid, 'text': txt[cid], 'file': f, 'dur': round(b - a, 3), 'window': [round(a, 2), round(b, 2)]})
json.dump({'source': film, 'lines': lines}, open(os.path.join(out, 'lines.json'), 'w'), indent=1)
r = subprocess.run([sys.executable, '../../../../shared/video/voice/el.py', 'check', out])
sys.exit(r.returncode)
