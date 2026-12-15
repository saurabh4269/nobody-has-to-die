import React from 'react';
import {
  AbsoluteFill, Audio, Freeze, Img, OffthreadVideo, Sequence, continueRender, delayRender, interpolate,
  staticFile, useCurrentFrame,
} from 'remotion';
import { duckGain } from '../lib/AudioTracks';
import {
  CLIPS, CONSOLE, END, FPS, HILITE_AT, MUSIC, OK_FLASH, PEEL_IN, PEEL_OUT, PILLS, SEGS, SFX, TITLE, TOTAL, VOICE,
  type Con, type Pill, type Seg,
} from './data';
import lines from '../../public/nhtd/vo/lines.json';
import spans from './spans.json';
import consoleB from '../../public/nhtd/console-b.json';

const F = (s: number) => Math.round(s * FPS);
const clamp = { extrapolateLeft: 'clamp', extrapolateRight: 'clamp' } as const;
const INK = '#35283a', PAPER = '#fff8e9';
const P = (p: string) => staticFile(`nhtd/${p}`);

// ---------------------------------------------------------------- fonts (ui/v2's own files)
const fontHandle = typeof document !== 'undefined' ? delayRender('fonts') : 0;
if (typeof document !== 'undefined') {
  const faces = [
    new FontFace('Nunito', `url(${P('fonts/nunito-latin-wght-normal.woff2')})`, { weight: '200 1000' }),
    new FontFace('Plex', `url(${P('fonts/ibm-plex-mono-latin-400-normal.woff2')})`, { weight: '400' }),
  ];
  Promise.all(faces.map(f => f.load().then(l => { (document.fonts as any).add(l); })))
    .then(() => continueRender(fontHandle)).catch(() => continueRender(fontHandle));
}

// ---------------------------------------------------------------- helpers
const gingham: React.CSSProperties = {
  backgroundColor: '#f5e6e2',
  backgroundImage: 'linear-gradient(90deg, #e8c5d04f 50%, transparent 50%), linear-gradient(#e8c5d04f 50%, transparent 50%)',
  backgroundSize: '34px 34px',
};
const bookCard: React.CSSProperties = {
  background: PAPER, border: `3px solid ${INK}`, borderRadius: 34,
  boxShadow: `0 7px 0 #b796a7, 0 10px 0 ${INK}, 0 16px 26px #80617727`,
};
// the garden's award-pop: scale .6 rot 5 -> 1.12 rot -2 -> 1 over 0.72 s, cubic-bezier(.16,.85,.28,1)
const ease = (x: number) => { // approx of cubic-bezier(.16,.85,.28,1)
  const t = Math.min(1, Math.max(0, x)); return 1 - Math.pow(1 - t, 3.2);
};
function awardPop(t: number, len = 0.72) {
  if (t <= 0) return { s: 0.6, r: 5, o: 0 };
  const k = ease(t / len);
  if (k < 0.55) { const u = k / 0.55; return { s: 0.6 + (1.12 - 0.6) * u, r: 5 + (-2 - 5) * u, o: Math.min(1, t / 0.08) }; }
  const u = (k - 0.55) / 0.45; return { s: 1.12 + (1 - 1.12) * u, r: -2 + 2 * u, o: 1 };
}

// ---------------------------------------------------------------- garden clip segment
const SegView: React.FC<{ seg: Seg }> = ({ seg }) => {
  const f = useCurrentFrame();
  const c = CLIPS[seg.clip];
  const startFrom = Math.max(0, Math.round((seg.t - c.start) * FPS));
  const src = P(`clips/${seg.clip}.mp4`);
  const z = seg.zoom ? interpolate(f, [0, F(seg.dur)], [seg.zoom.from, seg.zoom.to], clamp) : 1;
  const pop = seg.slap ? awardPop(f / FPS, 0.3) : null;
  const slapS = pop ? 1 + (pop.s - 1) * 0.12 : 1, slapR = pop ? pop.r * 0.25 : 0;
  const style: React.CSSProperties = { width: '100%', height: '100%' };
  const video = seg.hold
    ? <Freeze frame={0}><OffthreadVideo src={src} startFrom={startFrom} muted style={style} /></Freeze>
    : <OffthreadVideo src={src} startFrom={startFrom} playbackRate={seg.rate ?? 1} muted style={style} />;
  return (
    <AbsoluteFill style={{ overflow: 'hidden', ...gingham }}>
      <AbsoluteFill style={{
        transform: `scale(${z * slapS}) rotate(${slapR}deg)`,
        transformOrigin: seg.zoom ? `${seg.zoom.x * 100}% ${seg.zoom.y * 100}%` : '50% 50%',
      }}>{video}</AbsoluteFill>
    </AbsoluteFill>
  );
};

// ---------------------------------------------------------------- rewind fx (S02): tracking line + jitter
const RewindFx: React.FC<{ dur: number }> = ({ dur }) => {
  const f = useCurrentFrame();
  const y = interpolate(f, [0, F(dur)], [1080, -40], clamp);
  return (
    <AbsoluteFill style={{ pointerEvents: 'none' }}>
      <div style={{ position: 'absolute', left: 0, right: 0, top: y, height: 3, background: '#c399b1', boxShadow: '0 0 10px #c399b1' }} />
      <div style={{ position: 'absolute', left: 0, right: 0, top: (y + 420) % 1120, height: 2, background: '#c399b188' }} />
    </AbsoluteFill>
  );
};

// ---------------------------------------------------------------- console pane
type Run = [string, string];
const states = (consoleB as any).states as [number, Run[][]][];
function screenAt(t: number): Run[][] {
  let lo = 0, hi = states.length - 1, best = 0;
  while (lo <= hi) { const m = (lo + hi) >> 1; if (states[m][0] <= t) { best = m; lo = m + 1; } else hi = m - 1; }
  return states[best][1];
}
const COLORS: Record<string, string> = { '31': '#974598', '32': '#478d6d', '33': '#9d6e4e', '36': '#26a1a1' };
const COAT: Record<string, string> = { ui: '#45c2b1', router: '#b39cf2', planner: '#f6918a', relay: '#69a9f4', driver: '#93d06b' };

const ConsoleText: React.FC<{ t: number; filmT: number; rows: number; size: number }> = ({ t, filmT, rows, size }) => {
  let scr = screenAt(t);
  while (scr.length && scr[scr.length - 1].map(r => r[0]).join('').trim() === '') scr = scr.slice(0, -1);
  scr = scr.slice(-rows);
  let okIdx = 0;
  return (
    <div style={{ fontFamily: 'Plex', fontSize: size, lineHeight: 1.32, color: INK, whiteSpace: 'pre' }}>
      {scr.map((ln, i) => {
        const text = ln.map(r => r[0]).join('');
        const pid = text.match(/^\s+\d+\s+1 (driver|relay|planner|router|ui)\s/);
        const isOk = text.includes('[ok]');
        const okFlash = isOk ? OK_FLASH[okIdx++] : undefined;
        const flash = okFlash !== undefined ? interpolate(filmT, [okFlash - 0.05, okFlash + 0.1, okFlash + 0.9], [0, 1, 0.35], clamp) : 0;
        return (
          <div key={i} style={{ position: 'relative', minHeight: size * 1.32,
            background: flash ? `rgba(161,230,189,${0.85 * flash})` : undefined, borderRadius: 8 }}>
            {pid ? <span style={{ position: 'absolute', left: -size * 1.15, top: size * 0.2, width: size * 0.85, height: size * 0.85,
              borderRadius: '50%', background: COAT[pid[1]], border: `2.5px solid ${INK}`, boxShadow: '0 2px 0 #63525b' }} /> : null}
            {ln.map(([s, st], j) => {
              const parts = st.split('+');
              const color = parts.map(p => COLORS[p]).find(Boolean);
              const style: React.CSSProperties = { color: color ?? INK, opacity: parts.includes('d') ? 0.55 : 1,
                WebkitTextStroke: parts.includes('b') ? `0.5px ${color ?? INK}` : undefined };
              const k = s.indexOf('Nobody had to die here.');
              if (k >= 0) {
                const w = interpolate(filmT, [HILITE_AT, HILITE_AT + 0.45], [0, 100], clamp);
                return <span key={j} style={style}>{s.slice(0, k)}<span style={{
                  backgroundImage: 'linear-gradient(transparent 12%, #ffd84db3 12%, #ffd84db3 92%, transparent 92%)',
                  backgroundSize: `${w}% 100%`, backgroundRepeat: 'no-repeat', borderRadius: 4 }}>{'Nobody had to die here.'}</span>
                  {s.slice(k + 23)}</span>;
              }
              return <span key={j} style={style}>{s}</span>;
            })}
          </div>
        );
      })}
    </div>
  );
};

const ConsoleStrip: React.FC = () => (
  <div style={{ height: 66, background: '#c9e8e7', borderBottom: `3px solid ${INK}`, display: 'flex', alignItems: 'center',
    gap: 18, padding: '0 28px', borderRadius: '31px 31px 0 0' }}>
    <div style={{ width: 52, height: 44, display: 'grid', placeItems: 'center', background: '#ffbf8a', border: `2.5px solid ${INK}`,
      borderRadius: '35% 37% 31% 30% / 45% 40% 43% 50%', transform: 'rotate(-7deg)', boxShadow: '0 3px 0 #a76b68' }}>
      <Img src={P('icons/gamepad-2.svg')} style={{ width: '67%', height: '67%' }} />
    </div>
    <span style={{ fontFamily: 'Nunito', fontWeight: 1000, fontSize: 32, letterSpacing: '-0.045em' }}>Nobody Has To Die</span>
    <span style={{ fontFamily: 'Plex', fontSize: 20, opacity: 0.6, marginTop: 8 }}>serial console</span>
    <span style={{ flex: 1 }} />
    <span style={{ fontFamily: 'Plex', fontSize: 18, color: '#645666' }}>QNX 8.0 · QEMU</span>
  </div>
);

const ConsoleView: React.FC<{ c: Con }> = ({ c }) => {
  const f = useCurrentFrame();
  const s = f / FPS, filmT = c.at + s;
  const t = Math.min(c.until, c.t + s);
  if (c.mode === 'full') {
    return (
      <AbsoluteFill style={{ ...gingham, padding: '44px 62px 52px' }}>
        <div style={{ ...bookCard, width: '100%', height: '100%', overflow: 'hidden', display: 'flex', flexDirection: 'column',
          transform: `scale(${interpolate(f, [0, F(c.dur)], [1, 1.045], clamp)})`, transformOrigin: '30% 80%' }}>
          <ConsoleStrip />
          <div style={{ flex: 1, padding: '34px 40px 0 86px', display: 'flex', flexDirection: 'column', justifyContent: 'flex-end', paddingBottom: 46 }}>
            <ConsoleText t={t} filmT={filmT} rows={17} size={30} />
          </div>
        </div>
      </AbsoluteFill>
    );
  }
  // 'low': a pane slides up over the bottom of the garden while it keeps playing
  const up = interpolate(f, [0, 9], [520, 0], clamp) + interpolate(f, [F(c.dur) - 8, F(c.dur)], [0, 520], clamp);
  return (
    <AbsoluteFill style={{ pointerEvents: 'none' }}>
      <div style={{ ...bookCard, position: 'absolute', left: 150, right: 150, bottom: 40, height: 300, overflow: 'hidden',
        transform: `translateY(${up}px) rotate(-0.6deg)`, display: 'flex', flexDirection: 'column' }}>
        <ConsoleStrip />
        <div style={{ flex: 1, padding: '18px 36px 0 50px', display: 'flex', flexDirection: 'column', justifyContent: 'flex-end', paddingBottom: 26 }}>
          <ConsoleText t={t} filmT={filmT} rows={3} size={36} />
        </div>
      </div>
    </AbsoluteFill>
  );
};

// ---------------------------------------------------------------- sticker peel
type Pt = [number, number];
const W = 1920, H = 1080;
function peelPolys(p: number) {
  // fold line moves from the top-right corner toward the bottom-left; u = unit vector of that direction
  const L = Math.hypot(W, H), u: Pt = [-W / L, H / L], C: Pt = [W, 0];
  const s = p * L * 1.08;
  const d = (x: Pt) => (x[0] - C[0]) * u[0] + (x[1] - C[1]) * u[1];
  const rect: Pt[] = [[0, 0], [W, 0], [W, H], [0, H]];
  const clip = (keepPeeled: boolean) => {
    const out: Pt[] = [];
    for (let i = 0; i < 4; i++) {
      const a = rect[i], b = rect[(i + 1) % 4], da = d(a) - s, db = d(b) - s;
      const ina = keepPeeled ? da <= 0 : da >= 0, inb = keepPeeled ? db <= 0 : db >= 0;
      if (ina) out.push(a);
      if (ina !== inb) { const k = da / (da - db); out.push([a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k]); }
    }
    return out;
  };
  const remain = clip(false), peeled = clip(true);
  const flap = peeled.map(x => { const k = 2 * (s - d(x)); return [x[0] + k * u[0], x[1] + k * u[1]] as Pt; });
  return { remain, flap };
}
// progress 0 = garden fully on, 1 = fully peeled off
const Peel: React.FC<{ progress: number; top: React.ReactNode }> = ({ progress, top }) => {
  if (progress <= 0) return <AbsoluteFill>{top}</AbsoluteFill>;
  if (progress >= 1) return null;
  const { remain, flap } = peelPolys(progress);
  const poly = (ps: Pt[]) => ps.map(q => `${q[0].toFixed(1)}px ${q[1].toFixed(1)}px`).join(',');
  return (
    <AbsoluteFill>
      <AbsoluteFill style={{ clipPath: remain.length > 2 ? `polygon(${poly(remain)})` : 'polygon(0 0,0 0,0 0)' }}>{top}</AbsoluteFill>
      <svg width={W} height={H} style={{ position: 'absolute', inset: 0, overflow: 'visible' }}>
        <defs>
          <filter id="curl" x="-20%" y="-20%" width="140%" height="140%">
            <feDropShadow dx="-10" dy="14" stdDeviation="14" floodColor="#52614c" floodOpacity="0.38" />
          </filter>
          <linearGradient id="back" x1="1" y1="0" x2="0" y2="1">
            <stop offset="0" stopColor="#efe2cc" /><stop offset="0.55" stopColor="#fff6e8" /><stop offset="1" stopColor="#fffaf1" />
          </linearGradient>
        </defs>
        {flap.length > 2 ? <polygon points={flap.map(q => q.join(',')).join(' ')} fill="url(#back)" stroke="#e6d6bd" strokeWidth={3} filter="url(#curl)" /> : null}
      </svg>
    </AbsoluteFill>
  );
};

// ---------------------------------------------------------------- title, pills, end card
const goalText = (size: number): React.CSSProperties => ({
  fontFamily: 'Nunito', fontWeight: 1000, fontSize: size, letterSpacing: '-0.058em', color: '#35283b', lineHeight: 1.02,
  WebkitTextStroke: `${Math.round(size * 0.08)}px #fff9ed`, paintOrder: 'stroke fill', textShadow: '0 4px 0 #fff9ed',
  filter: 'drop-shadow(0 5px 0 #425e5c50)', whiteSpace: 'nowrap',
});

const TitleCard: React.FC<{ dur: number }> = ({ dur }) => {
  const f = useCurrentFrame(), t = f / FPS;
  const p = awardPop(t), dark = interpolate(t, [0, 0.25], [0, 0.3], clamp);
  return (
    <AbsoluteFill>
      <AbsoluteFill style={{ background: `rgba(53,40,58,${dark})` }} />
      <AbsoluteFill style={{ display: 'grid', placeItems: 'center' }}>
        <div style={{ transform: `scale(${p.s}) rotate(${p.r}deg)`, opacity: p.o, textAlign: 'center', marginTop: -60 }}>
          <div style={goalText(158)}>Nobody Has To Die</div>
          <div style={{ display: 'inline-block', fontFamily: 'Plex', fontSize: 40, color: INK, marginTop: 10, background: '#fff9e8',
            border: `3px solid ${INK}`, borderRadius: 14, padding: '2px 18px', boxShadow: '0 4px 0 #63525b', transform: 'rotate(-2deg)' }}>kill -9</div>
        </div>
      </AbsoluteFill>
    </AbsoluteFill>
  );
};

const PillView: React.FC<{ p: Pill }> = ({ p }) => {
  const f = useCurrentFrame(), t = f / FPS;
  const k = interpolate(t, [0, 0.25], [0, 1], clamp);
  const out = interpolate(t, [p.dur - 0.2, p.dur], [1, 0], clamp);
  const s = 1.15 - 0.15 * k, r = -7 + 5 * k;
  if (p.kind === 'label') {
    return (
      <div style={{ position: 'absolute', left: p.x, top: p.y, transform: `translate(-50%,-50%) scale(${s}) rotate(${r}deg)`, opacity: Math.min(k * 3, 1) * out,
        background: '#fff9e8', border: `3px solid ${INK}`, boxShadow: '0 4px 0 #63525b', borderRadius: '0.85em 0.94em 0.83em 0.92em',
        fontFamily: 'Nunito', fontWeight: 950, fontSize: 54, letterSpacing: '-0.035em', padding: '0.12em 0.55em 0.16em', color: INK, whiteSpace: 'nowrap' }}>
        <span style={{ fontWeight: 800, color: '#6b5a66' }}>{p.who} · </span>{p.text}
      </div>
    );
  }
  return (
    <div style={{ position: 'absolute', left: p.x, top: p.y, transform: `translate(-50%,-50%) scale(${s}) rotate(${-3 + 1 * k}deg)`, opacity: Math.min(k * 3, 1) * out,
      display: 'flex', alignItems: 'center', gap: '0.3em', background: '#a1e6bd', border: `3px solid ${INK}`, borderRadius: 99,
      boxShadow: `0 5px 0 #72a589, 0 7px 0 ${INK}, 0 12px 0 #4d434020`, fontFamily: 'Nunito', fontWeight: 1000, fontSize: 52,
      letterSpacing: '-0.04em', padding: '0.08em 0.6em 0.13em 0.2em', color: INK, whiteSpace: 'nowrap' }}>
      <span style={{ width: '1em', height: '1em', borderRadius: '50%', background: '#fff0a5', border: '2.5px solid #658f64', display: 'grid', placeItems: 'center' }}>
        <Img src={P('icons/sparkles.svg')} style={{ width: '66%', height: '66%' }} />
      </span>
      {p.text}
    </div>
  );
};

const EndCard: React.FC = () => {
  const f = useCurrentFrame(), t = f / FPS;
  const p = awardPop(t - 0.1), s1 = awardPop(t - 0.45, 0.5), s2 = awardPop(t - 0.6, 0.5);
  const line = interpolate(t, [0.9, 1.3], [0, 1], clamp), url = interpolate(t, [1.4, 1.8], [0, 1], clamp);
  const sticker = (src: string, q: ReturnType<typeof awardPop>, left: number, rot: number): React.ReactNode => (
    <Img src={P(`art/${src}`)} style={{ position: 'absolute', left, top: 300, width: 300, opacity: q.o,
      transform: `scale(${q.s}) rotate(${rot + q.r}deg)`,
      filter: 'drop-shadow(0 0 0 #fff6e8) drop-shadow(5px 0 0 #fff6e8) drop-shadow(-5px 0 0 #fff6e8) drop-shadow(0 5px 0 #fff6e8) drop-shadow(0 -5px 0 #fff6e8) drop-shadow(0 8px 6px #52614c36)' }} />
  );
  return (
    <AbsoluteFill style={{ ...gingham, display: 'grid', placeItems: 'center' }}>
      <div style={{ ...bookCard, position: 'relative', width: 1560, height: 820, transform: `scale(${interpolate(t, [0, 6], [0.97, 1.02], clamp)})` }}>
        {sticker('critter-slm.png', s1, 70, -8)}
        {sticker('critter-answered.png', s2, 1190, 7)}
        <div style={{ position: 'absolute', left: 0, right: 0, top: 170, textAlign: 'center', transform: `scale(${p.s}) rotate(${p.r}deg)`, opacity: p.o }}>
          <Img src={P('art/win-burst.png')} style={{ position: 'absolute', left: 250, top: -40, width: 180, transform: 'rotate(-12deg)',
            maskImage: 'linear-gradient(90deg,#000 0 45%,transparent 78%)', WebkitMaskImage: 'linear-gradient(90deg,#000 0 45%,transparent 78%)' }} />
          <Img src={P('art/win-burst.png')} style={{ position: 'absolute', right: 250, top: -40, width: 180, transform: 'rotate(12deg)',
            maskImage: 'linear-gradient(270deg,#000 0 45%,transparent 78%)', WebkitMaskImage: 'linear-gradient(270deg,#000 0 45%,transparent 78%)' }} />
          <div style={{ ...goalText(128), position: 'relative' }}>Nobody Has</div>
          <div style={{ ...goalText(128), position: 'relative' }}>To Die</div>
          <div style={{ fontFamily: 'Plex', fontSize: 32, opacity: 0.65, marginTop: 10 }}>kill -9</div>
        </div>
        <div style={{ position: 'absolute', left: 0, right: 0, top: 590, textAlign: 'center', opacity: line,
          fontFamily: 'Nunito', fontWeight: 850, fontSize: 40, letterSpacing: '-0.03em', color: '#392d3b',
          WebkitTextStroke: '6px #fff7df', paintOrder: 'stroke fill' }}>
          A puzzle game on QNX 8.0 · 8 levels · codelab included
        </div>
        <div style={{ position: 'absolute', left: 0, right: 0, top: 690, textAlign: 'center', opacity: url,
          fontFamily: 'Plex', fontSize: 34, color: '#645666' }}>github.com/saurabh4269/nobody-has-to-die</div>
      </div>
    </AbsoluteFill>
  );
};

// ---------------------------------------------------------------- audio
type Line = { id: string; file: string; dur: number };
const L = (lines as any).lines as Line[];
const SP = spans as Record<string, { a: number }>;
const voiceCues = VOICE.map(([id, speech]) => {
  const l = L.find(x => x.id === id)!;
  return { id, at: speech - (SP[id]?.a ?? 0), dur: l.dur, src: `nhtd/vo/${l.file}` };
});

const MusicTrack: React.FC<{ m: (typeof MUSIC)[number] }> = ({ m }) => {
  const len = F(m.until - m.at);
  return (
    <Sequence from={F(m.at)} durationInFrames={len} name={`music ${m.src}@${m.at}`}>
      <Audio src={P(`audio/${m.src}`)} startFrom={F(m.from)} volume={(f: number) => {
        const t = m.at + f / FPS;
        let g = m.vol;
        g *= interpolate(t, [m.at, m.at + Math.max(0.01, m.fadeIn)], [0, 1], clamp);
        g *= interpolate(t, [m.until - Math.max(0.01, m.fadeOut), m.until], [1, 0], clamp);
        const sw = (m as any).swell as [number, number] | undefined;
        if (sw) g *= 1 + 0.9 * interpolate(t, [sw[0], sw[0] + 0.3, sw[1] - 1, sw[1]], [0, 1, 1, 0], clamp);
        if (!(m as any).noDuck) g *= duckGain(t, voiceCues, { db: -11, attack: 0.25, release: 0.5 });
        return Math.min(1, g);
      }} />
    </Sequence>
  );
};

// ---------------------------------------------------------------- the film
export const NobodyHasToDie: React.FC = () => {
  const f = useCurrentFrame(), t = f / FPS;
  const peelOut = interpolate(t, [PEEL_OUT.at, PEEL_OUT.at + PEEL_OUT.dur], [0, 1], clamp);
  const peelIn = interpolate(t, [PEEL_IN.at, PEEL_IN.at + PEEL_IN.dur], [1, 0], clamp);
  const segs = (from: number, to: number) => SEGS.filter(s => s.at >= from && s.at < to).map((s, i) => (
    <Sequence key={`${s.clip}-${s.at}`} from={F(s.at)} durationInFrames={F(s.dur)} name={`${s.clip} @${s.at}`}>
      <SegView seg={s} />
    </Sequence>
  ));
  const cons = CONSOLE.map(c => (
    <Sequence key={`con-${c.at}`} from={F(c.at)} durationInFrames={F(c.dur)} name={`console ${c.t}`}>
      <ConsoleView c={c} />
    </Sequence>
  ));
  return (
    <AbsoluteFill style={{ ...gingham }}>
      {/* everything before the twist */}
      {t < PEEL_OUT.at + PEEL_OUT.dur ? (
        <>
          {/* console under the peel */}
          {t >= PEEL_OUT.at ? <>{cons[0]}</> : null}
          <Peel progress={peelOut} top={<AbsoluteFill>{segs(0, 52)}</AbsoluteFill>} />
        </>
      ) : null}
      {/* console section */}
      {t >= PEEL_OUT.at + PEEL_OUT.dur && t < PEEL_IN.at + PEEL_IN.dur ? (
        <>
          {cons[0]}{cons[1]}
          {t >= PEEL_IN.at ? <Peel progress={peelIn} top={<AbsoluteFill>{segs(69, 71)}</AbsoluteFill>} /> : null}
        </>
      ) : null}
      {/* second try to the end */}
      {t >= PEEL_IN.at + PEEL_IN.dur ? (
        <>
          {segs(69, 200)}
          {cons[2]}{cons[3]}
        </>
      ) : null}
      <Sequence from={F(4.0)} durationInFrames={F(0.6)} name="rewind fx"><RewindFx dur={0.6} /></Sequence>
      <Sequence from={F(TITLE.at)} durationInFrames={F(TITLE.dur)} name="title"><TitleCard dur={TITLE.dur} /></Sequence>
      {PILLS.map(p => (
        <Sequence key={p.text} from={F(p.at)} durationInFrames={F(p.dur)} name={`pill ${p.text}`}>
          <AbsoluteFill><PillView p={p} /></AbsoluteFill>
        </Sequence>
      ))}
      <Sequence from={F(END.at)} durationInFrames={F(END.dur)} name="end card"><EndCard /></Sequence>

      {/* audio */}
      {voiceCues.map(v => (
        <Sequence key={v.id} from={F(v.at)} durationInFrames={F(v.dur) + 2} name={`vo ${v.id}`}>
          <Audio src={staticFile(v.src)} />
        </Sequence>
      ))}
      {MUSIC.map((m, i) => <MusicTrack key={i} m={m} />)}
      {SFX.map(([name, at, vol], i) => (
        <Sequence key={`${name}-${i}`} from={F(at)} name={`sfx ${name}`}>
          <Audio src={P(`audio/sfx/${name}.wav`)} volume={(fr: number) => vol * duckGain(at + fr / FPS, voiceCues, { db: -6, attack: 0.1, release: 0.3 })} />
        </Sequence>
      ))}
    </AbsoluteFill>
  );
};

export const NHTD_FRAMES = F(TOTAL);
