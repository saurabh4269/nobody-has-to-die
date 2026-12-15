// Nobody Has To Die: the whole edit in one place (seconds). Picture follows voice.
// Clip times are TAKE times (seconds into the recorded QEMU take); each clip file starts at `start`.
// Sources: ui/takes/A-undying.k9t, ui/takes/B-gridlock.k9t (+ .cast), ui/v2 named scenes.

export const FPS = 30;

// captured clips: file -> take time of its first frame, length (s)
export const CLIPS: Record<string, { start: number; len: number }> = {
  b_kill: { start: 17.0, len: 6.0 },
  b_rewind_rev: { start: 0, len: 1.2 },   // take B 21.0 -> 3.5 s, every 0.5 s, reversed (36 frames)
  b_second: { start: 35.5, len: 16.0 },
  a_moment: { start: 2.6, len: 5.0 },
  a_respawn: { start: 6.0, len: 21.0 },
  a_won: { start: 35.0, len: 9.5 },
  b_chain: { start: 3.5, len: 8.5 },
  b_pick: { start: 8.0, len: 7.5 },
  'gridlock-won': { start: 0, len: 8.0 },
  'domino-won': { start: 0, len: 2.5 },
  'crown-won': { start: 0, len: 2.5 },
  'owners-won': { start: 0, len: 2.5 },
  'pulses-won': { start: 0, len: 2.5 },
  'untrusted-won': { start: 0, len: 2.5 },
};

export type Zoom = { from: number; to: number; x: number; y: number };
// One garden segment: film [at, at+dur) shows `clip` from take time `t` at `rate`; hold = freeze on t.
export type Seg = { at: number; dur: number; clip: string; t: number; rate?: number; hold?: boolean; zoom?: Zoom; slap?: boolean };

const T_TITLE = 7.4;
export const SEGS: Seg[] = [
  // ---- cold open (0-10 s) -------------------------------------------------------------
  { at: 0.0, dur: 2.9, clip: 'b_kill', t: 17.0 },               // driver flops at take 19.11 (film 2.11)
  { at: 2.9, dur: 1.1, clip: 'b_kill', t: 21.0 },               // jump: LOST pops at take 21.27 (film 3.17)
  { at: 4.0, dur: 0.6, clip: 'b_rewind_rev', t: 0, rate: 2 },   // rewind ~29x
  { at: 4.6, dur: 2.8, clip: 'b_second', t: 44.1 },             // SIGUSR1 44.38 (4.88), WON 46.51 (7.01)
  { at: T_TITLE, dur: 2.6, clip: 'b_second', t: 46.9 },         // title over the WON garden
  // ---- the moment, the reflex fails ----------------------------------------------------
  { at: 10.0, dur: 5.3, clip: 'a_moment', t: 2.6, rate: 0.81 },
  { at: 15.3, dur: 1.5, clip: 'a_respawn', t: 6.5 },            // pop 1 at 7.16 (15.96)
  { at: 16.8, dur: 1.4, clip: 'a_respawn', t: 10.6 },           // pop 2 at 11.23 (17.43)
  { at: 18.2, dur: 11.2, clip: 'a_respawn', t: 15.3, zoom: { from: 1, to: 1.06, x: 0.42, y: 0.55 } }, // pop 3 at 15.87 (18.77)
  // ---- ask, don't kill -----------------------------------------------------------------
  { at: 29.4, dur: 2.0, clip: 'a_won', t: 35.3 },               // beacon lies down at 35.94 (30.04)
  { at: 31.4, dur: 4.3, clip: 'a_won', t: 40.2 },               // WON at 42.57 (33.77)
  // ---- round two + insight -------------------------------------------------------------
  { at: 35.7, dur: 8.5, clip: 'b_chain', t: 3.5, zoom: { from: 1, to: 1.16, x: 0.9, y: 0.5 } },  // push in on the juggling driver
  { at: 44.2, dur: 7.3, clip: 'b_pick', t: 8.0, zoom: { from: 1, to: 1.07, x: 0.5, y: 0.55 } },
  { at: 51.5, dur: 1.0, clip: 'b_pick', t: 15.3, hold: true, zoom: { from: 1.07, to: 1.07, x: 0.5, y: 0.55 } },
  // (52.3 - 70.4: console)
  // ---- second try, the tap, the payoff ---------------------------------------------------
  // one continuous run of take B: console typing 41.01-44.01 = film 75.41-78.41, SIGUSR1 sticker 44.38 (78.78), WON 46.51 (80.91)
  { at: 70.0, dur: 15.9, clip: 'b_second', t: 35.6 },
  { at: 85.9, dur: 0.6, clip: 'b_second', t: 51.45, hold: true },
  // ---- proof montage -----------------------------------------------------------------------
  { at: 91.0, dur: 1.65, clip: 'domino-won', t: 0.3, slap: true },
  { at: 92.65, dur: 1.65, clip: 'crown-won', t: 0.3, slap: true },
  { at: 94.3, dur: 1.65, clip: 'owners-won', t: 0.3, slap: true },
  { at: 95.95, dur: 1.65, clip: 'pulses-won', t: 0.3, slap: true },
  { at: 97.6, dur: 1.9, clip: 'untrusted-won', t: 0.3, slap: true },
  // ---- follow the string ------------------------------------------------------------------
  { at: 99.5, dur: 5.6, clip: 'gridlock-won', t: 0.5, slap: true, zoom: { from: 1, to: 1.09, x: 0.2, y: 0.55 } },
];

// Console windows (take B serial console, ui/takes/B-gridlock.cast), film time -> take time.
export type Con = { at: number; dur: number; t: number; until: number; mode: 'full' | 'low' };
export const CONSOLE: Con[] = [
  { at: 51.4, dur: 8.2, t: 7.4, until: 12.0, mode: 'full' },     // pidin typed 6.83-11.85, rows printed 11.89 (film 55.89)
  { at: 59.6, dur: 11.2, t: 15.8, until: 21.2, mode: 'full' },   // kill -9 typed 16.0, casualty line 20.90
  { at: 75.0, dur: 3.75, t: 40.6, until: 44.35, mode: 'low' },     // kill -USR1 ... planner.pid typed 41.01-44.01
  { at: 86.5, dur: 4.5, t: 46.3, until: 46.6, mode: 'full' },    // k9 check: [ok] x3, RESULT: WIN at 46.40
];

// Voice: id -> film time the SPEECH starts (the clip's leading silence is subtracted in Film.tsx).
export const VOICE: [string, number][] = [
  ['c01', 0.0], ['c02', 2.72], ['c03', 3.98], ['c04', 4.7], ['c05', 7.35],
  ['c06', 10.15], ['c07', 15.32], ['c08', 16.1], ['c09', 16.82], ['c10', 17.68], ['c11', 18.9],
  ['c12', 24.0], ['c13', 29.5], ['c14', 34.05],
  ['c15', 35.95], ['c16', 44.5],
  ['c17', 49.9], ['c18', 52.0],
  ['c19', 53.7], ['c20', 59.8],
  ['c21', 70.6], ['c22', 75.8], ['c23', 79.15],
  ['c24', 86.75], ['c25', 91.2], ['c26', 99.75], ['c27', 105.4],
];

export const PEEL_OUT = { at: 51.4, dur: 0.9 };   // garden peels off -> console
export const PEEL_IN = { at: 70.0, dur: 0.75 };   // garden sticks back on
export const TITLE = { at: 7.9, dur: 2.1 };
export const END = { at: 105.1, dur: 5.8 };
export const TOTAL = END.at + END.dur;

export type Pill = { at: number; dur: number; kind: 'label' | 'won'; who?: string; text: string; x: number; y: number };
export const PILLS: Pill[] = [
  { at: 19.1, dur: 4.6, kind: 'label', who: 'beacon', text: 'life 4', x: 1210, y: 760 },
  { at: 94.2, dur: 5.2, kind: 'won', text: '8 levels · 98 of 98 checks passed', x: 960, y: 1022 },
];

// Console emphasis: film times
export const HILITE_AT = 66.0;           // "Nobody had to die here." highlighter swipe (VO quotes it ~66.2)
export const OK_FLASH = [87.0, 88.1, 89.0];   // "Five friends." "Five alive." "One signal."

// Music bed and effects (all original, ElevenLabs).  vol = linear gain on files levelled to -18 LUFS (sfx), -16 (music)
export const MUSIC = [
  { src: 'theme.wav', at: 9.6, until: 49.75, from: 0, vol: 0.34, fadeIn: 0.6, fadeOut: 0.12 },
  { src: 'tick.wav', at: 52.0, until: 70.3, from: 0, vol: 0.5, fadeIn: 0.8, fadeOut: 0.6, noDuck: true },
  { src: 'theme.wav', at: 70.2, until: 105.4, from: 39.0, vol: 0.34, fadeIn: 0.8, fadeOut: 0.9, swell: [80.8, 86.0] as [number, number] },
  { src: 'endsting.wav', at: 105.0, until: 110.9, from: 0, vol: 0.4, fadeIn: 0, fadeOut: 0.8, noDuck: true },
];
export const SFX: [string, number, number][] = [
  // [file, film time, volume]
  ['drumroll', 0.0, 0.55], ['bonk', 2.1, 0.9], ['wahwah', 3.2, 0.4], ['rain', 3.25, 0.5], ['aww', 3.35, 0.2],
  ['rewind', 4.0, 0.2], ['zap', 4.86, 0.7], ['pop', 7.0, 0.7], ['tada', 7.05, 0.5], ['applause', 7.1, 0.4], ['sting', 8.05, 0.55],
  ['boing', 15.96, 0.65], ['boing', 17.43, 0.65], ['boing', 18.77, 0.7], ['laugh', 19.3, 0.32],
  ['ding', 24.6, 0.45], ['pff', 30.0, 0.7], ['pop', 33.75, 0.6], ['applause', 33.8, 0.3],
  ['round', 35.7, 0.5], ['pluck', 44.25, 0.6],
  ['peel', 51.35, 0.8], ['keys', 52.3, 0.28], ['keys', 59.8, 0.28], ['ooh', 64.7, 0.35],
  ['peel', 69.95, 0.6], ['whoosh', 74.95, 0.5], ['keys', 75.4, 0.28], ['zap', 78.85, 0.35], ['whoosh', 79.05, 0.3],
  ['pop', 80.9, 0.7], ['tada', 80.95, 0.45], ['applause', 81.0, 0.42],
  ['ding', 87.0, 0.5], ['ding', 88.1, 0.5], ['ding', 89.0, 0.5],
  ['whoosh', 91.0, 0.35], ['ding', 92.65, 0.35], ['ding', 94.3, 0.35], ['ding', 95.95, 0.35], ['ding', 97.6, 0.35], ['cymbal', 98.6, 0.4],
  ['woo', 109.0, 0.4],
];
