import numpy as np, wave, json, sys
def load(p):
    w=wave.open(p); x=np.frombuffer(w.readframes(w.getnframes()),dtype=np.int16).astype(float)/32768; return x,w.getframerate()
def f0track(x,sr):
    hop=int(sr*0.01); win=int(sr*0.04); fs=[]; voiced=0; n=0
    for i in range(0,len(x)-win,hop):
        seg=x[i:i+win]; e=np.sqrt(np.mean(seg**2))
        if e<0.02: continue
        n+=1; seg=seg-seg.mean(); ac=np.correlate(seg,seg,'full')[win-1:]
        lo,hi=int(sr/500),int(sr/70); k=lo+np.argmax(ac[lo:hi]); r=ac[k]/ac[0]
        if r>0.5: fs.append(sr/k); voiced+=1
    return np.array(fs), voiced/max(n,1)
for v in sys.argv[1:]:
    L=json.load(open(f'{v}/lines.json'))['lines']; print(v.split('/')[-1])
    for ln in L:
        x,sr=load(f"{v}/{ln['file']}"); f,vr=f0track(x,sr)
        st=12*np.log2(f/np.median(f))
        words=len([w for w in __import__('re').sub(r'\[[^\]]*\]','',ln['text']).split()])
        print(f"  {ln['id']} {len(x)/sr:4.1f}s {words/(len(x)/sr):.1f}w/s medF0 {np.median(f):4.0f} range {np.percentile(st,95)-np.percentile(st,5):4.1f}st voiced {vr:.2f}")
