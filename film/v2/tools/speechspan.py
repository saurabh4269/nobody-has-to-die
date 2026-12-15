# Print each VO clip's speech span (first/last sample above -40 dBFS, 20 ms windows) -> vo/spans.json
import numpy as np, wave, json, sys
d = sys.argv[1]
L = json.load(open(f'{d}/lines.json'))['lines']; out = {}
for l in L:
    w = wave.open(f"{d}/{l['file']}"); sr = w.getframerate()
    x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(float) / 32768
    n = int(sr * 0.02); e = np.array([np.sqrt(np.mean(x[i:i+n]**2)) for i in range(0, len(x) - n, n)])
    db = 20 * np.log10(e + 1e-9); idx = np.where(db > -40)[0]
    a, b = (idx[0] * 0.02, (idx[-1] + 1) * 0.02) if len(idx) else (0, len(x) / sr)
    # longest internal pause
    gaps = np.diff(idx) * 0.02 if len(idx) > 1 else [0]
    out[l['id']] = {'dur': round(len(x) / sr, 3), 'a': round(a, 2), 'b': round(b, 2), 'speech': round(b - a, 2), 'maxgap': round(float(max(gaps)), 2)}
    print(l['id'], out[l['id']])
json.dump(out, open(f'{d}/spans.json', 'w'), indent=1)
print('total speech', round(sum(v['speech'] for v in out.values()), 1))
