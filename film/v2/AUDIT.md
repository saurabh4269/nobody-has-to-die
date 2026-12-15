# Nobody Has To Die (film v2): audit

Final file: `film/v2/nobody-has-to-die.mp4`. Edit source: `film/v2/remotion/src/nhtd/data.ts` (every cue in seconds) and
`Film.tsx`. Disclosures live here and in `UPLOAD.md`, never in the film.

## The file

| | |
|---|---|
| Duration | **110.9 s** (1:50.9); cap 120 s |
| Video | H.264, 1920×1080, 30 fps, yuv420p, 3,327 frames |
| Audio | AAC 48 kHz; **−14.0 LUFS** integrated, LRA 3.1 LU, true peak **−1.2 dBFS** (EBU R128, ffmpeg `ebur128=peak=true`) |
| Render | Remotion 4.0.550 on a burst d16 Azure VM (`shared/video/prajna/render.sh -b burst`; Prajna unreachable, VPN down), then the script's two-pass loudnorm on the audio only |
| Gaps | no silence ≥ 1 s below −45 dB, no black ≥ 0.3 s, no frozen picture ≥ 2.5 s (ffmpeg silencedetect / blackdetect / freezedetect on the final file) |
| Captions | `nobody-has-to-die.srt` (27 cues from the edit's voice cues) |
| Contact sheet | `contact-sheet.jpg` (one frame every 2 s) |

## First 10 seconds (hard cap: the demo plus its button-up line)

| Film time | Picture (real take B, `ui/takes/B-gridlock.k9t`) | Voice |
|---|---|---|
| 0.00–2.90 | Gridlock garden, take 17.0→19.9 s. Driver flops "Down" with the red **killed** sticker at 2.11 (take 19.11). | 0.00–2.58 "Big red button, contestant. Hit it!" |
| 2.90–4.00 | Jump-cut to take 21.0: violet **LOST!** "One friend went down." at 3.17 (take 21.27), rain. | 2.72–3.44 "[gasps] Oh no." |
| 4.00–4.60 | The same take played backwards (take 21.0→3.5 s in 0.6 s), pink tracking line. | 3.98–4.56 "Rewind!" |
| 4.60–7.40 | Second attempt, take 44.1→46.9: ⚡**SIGUSR1** sticker on planner at 4.88, ui opens its envelope, **WON!** confetti "One signal got a reply. Everyone made it." at 7.01. | 4.70–6.38 "Or... here's what you could win!" |
| 7.40–10.00 | WON garden keeps playing; title **Nobody Has To Die** / `kill -9` award-pops at 7.90. | 7.35–9.95 "Welcome to... Nobody Has To Die!" (button-up line ends at 9.95) |

The next line starts at 10.15 over a new scene (The Undying).

## Every claim, spoken or shown, and its source

| Film | Claim | Source (committed file) |
|---|---|---|
| 0:02 | driver flops, `killed` sticker, "One friend went down.", LOST | `ui/takes/B-gridlock.k9t` (driver gone 19.11; `"result":"LOST"` 21.267); text `ui/v2/garden.js` (casualty branch) |
| 0:05, 1:20 | SIGUSR1 to planner, ui answered, "One signal got a reply. Everyone made it.", WON | `ui/takes/B-gridlock.k9t` (44.38, `"result":"WON"` 46.513); `ui/v2/garden.js` |
| 0:15–0:19 | "Kill it! It's back." ×3, "it's on its fourth life", pill `beacon · life 4` | `ui/takes/A-undying.k9t` (beacon gen 2/3/4 at 7.16/11.23/15.87; `"gen":4`); `ui/takes/A-undying.cast` "`it was started 4 times`" |
| 0:24 | "The caretaker. Something dies, he brings it back." | level 1: slm restarts the beacon it supervises (`docs/levels.md`, `results/test-run.txt` "`kill -9 beacon -> slm respawns it`"). Simplified: slm restarts what it supervises, not everything. |
| 0:29–0:35 | beacon stops cleanly, "Ask him", WON "The caretaker let its friend stay stopped." | `ui/takes/A-undying.k9t` (Down 35.94, WON 42.57); winning move `slmctl "stop beacon"` (`results/test-run.txt` "`L1 winning move`") |
| 0:36 | Gridlock: everyone waiting on the next, Driver busy, "4 friends are waiting for a reply." | `ui/takes/B-gridlock.k9t` (ui, router, planner, relay `REPLY`; driver `NANOSLEEP`) |
| 0:44 | planner picked: its two strings lit | real garden; the pick is drawn with the garden's own `.picked`/`.muted` styles injected as CSS at capture (no click), see "Edits" |
| 0:53 | "Every critter is a real process, on a real QNX system. Same names. Same chain." + `pidin` rows | `ui/takes/B-gridlock.cast` at 11.89 s: `45066 1 driver NANOSLEEP`, `49163 1 relay REPLY 45066`, `53260 1 planner REPLY 49163`, `57357 1 router REPLY 53260`, `61454 1 ui REPLY 57357`; README "every piece on the board is a real QNX process" |
| 1:00–1:06 | "A real process died. And the game left a note. 'Nobody had to die here.'" | `ui/takes/B-gridlock.cast` 16.0 `kill -9 $(cat /tmp/k9/run/driver.pid)`, 20.90 `[!!] casualty: driver is dead or was restarted. Nobody had to die here.`, `RESULT: LOST`; printed by `src/levels.c` |
| 1:11 | "Planner's call is the only one a signal can cut." | `ui/takes/B-gridlock.cast` map: `channels: router=UNBLOCK planner=UNBLOCK relay=plain driver=UNBLOCK` (the server's channel flag decides; only relay's is plain, and planner is relay's only client); `results/test-run.txt` "`SIGUSR1 to ui/router/relay ... loses`", "`one SIGUSR1 to planner (its server, relay, has a plain channel)`", "`planner logged MsgSend -> EINTR`" |
| 1:15 | `kill -USR1 $(cat /tmp/k9/run/planner.pid)` | `ui/takes/B-gridlock.cast` 41.01–44.01 |
| 1:19 | "Planner hangs up, the reply ripples back... and UI gets its answer!" | `ui/takes/B-gridlock.cast` `[ok] ui got its reply: "degraded: planner could not reach relay (Interrupted function call)"` |
| 1:26 | "Five friends. Five alive. One signal." + `[ok]` lines, `RESULT: WIN` | `ui/takes/B-gridlock.cast` 46.40: `[ok] all five units alive, none restarted`, `[ok] exactly one SIGUSR1 was used (planner x1)`, `RESULT: WIN` |
| 1:31 | "Every tempting wrong move? A test that can't win." | `results/test-run.txt` (every `wrong move` line is a `[PASS]` that the move does not win); `results/README.md` |
| 1:31–1:39 | "Eight levels. Ninety-eight checks... ninety-eight passes." + pill `8 levels · 98 of 98 checks passed` | `results/test-run.txt` last line `98/98 checks passed`; `== level 1` … `== level 8`; `results/README.md` "63 checks across the 8 levels … and 35 edge cases" |
| 1:31–1:39 | montage: Domino, Borrowed Crown, Two Owners, Fire and Forget, Untrusted, all WON | named scenes in `ui/v2/player.js` (`domino-won`, `crown-won`, `owners-won`, `pulses-won`, `untrusted-won`) from `ui/v2/recordings.js` (takes C, D and the Domino recording) |
| 1:45 | "Boots right on your laptop." | `README.md`: "boots straight into a QNX 8.0 shell in QEMU on any laptop" |
| 1:45 | end card: "A puzzle game on QNX 8.0 · 8 levels · codelab included", `github.com/saurabh4269/nobody-has-to-die` | `README.md` (QNX 8.0, `codelab/`), `results/test-run.txt` (8 levels), `shared/VIDEO-PLAN.md` (repo name) |
| always | garden footer `QNX 8.0 · QEMU · simulated hardware` | part of `ui/v2/index.html` |

**Test count:** the brief said 86/86 from `tests/last-run.txt`. That file was replaced in kill9 commit `49df873`
by `results/test-run.txt`, which says **98/98** (63 level checks + 35 edge cases, fresh clone of `f7238f7`). The film
uses 98, from that file.

**Licence (QNX §4.6(i)):** no QNX timing, latency or performance number is spoken or shown, and nothing compares QNX
with anything. The only numbers are counts of our own game state (lives, units, signals, levels) and our own test results.
The console's PIDs are process IDs, not measurements.

## What is real, edited or generated

- **Real:** every garden frame is `ui/v2/index.html` replaying the real JSON frames from two QEMU x86_64 runs of the game on
  QNX 8.0 (`ui/takes/A-undying.k9t`, `ui/takes/B-gridlock.k9t`) or a named scene from the same recordings, captured headless with
  `shared/video/capture/capture.mjs` on a virtual clock (`tools/capture.sh`). The console pane draws the real serial console
  of the take-B run (`ui/takes/B-gridlock.cast`, parsed by `tools/cast2json.py`); its text is unchanged, its font and colours
  are the garden's.
- **Edited:** two separate runs joined; trims and jump-cuts (0:02, 0:15–0:18, 0:31); the opening rewind is take B played
  backwards at about 29×; take A's first seconds play at 0.81× (0:10–0:15); frames held at 0:51 and 1:26; the console
  holds its last state while lines are spoken; push-ins on the garden; the planner "pick" is the garden's own picked style
  applied by CSS at capture instead of a click; the low console pane at 1:15 overlays the garden while both run on the
  same take clock; the coloured dots by the `pidin` rows, the yellow highlighter and the green `[ok]` flashes are emphasis
  added in the edit (the three `[ok]` lines really print at once).
- **Scripted input:** the commands in takes A and B were typed by `tests/film_takes.py` at human pace.
- **Dramatised:** "Big red button" is a figure of speech for the typed `kill -9`.
- **Simulated:** QNX 8.0 runs in QEMU on a laptop; the units are small game programs (`k9u`) that drive no hardware.
- **Generated:** narration voice (ElevenLabs `eleven_v3`, library voice "Cera", one continuous take, seed 23, stability 0,
  then `atempo=1.07` on every clip); music bed, end sting, clock tick and all 24 effects (ElevenLabs music / sound-effects
  API, prompts in `audio/sfx.txt`, `audio/music.log`); critter art (GPT-6.2 Astra) and meadow/raincloud (FLUX.2-pro), as
  the UI already discloses.

## Voice and transcription

`transcript-check.md`: the 27 clips checked on the dry voice (ElevenLabs speech-to-text) and on the final mix.

## QC (harsh-judge pass)

Three rounds, each rendered in full and checked on the final file (contact sheet, one-frame-per-second sheet, stills, transcription of the mix, loudness, gap detectors).

- **r1** (`renders/nhtd_r1.mp4`): "Rewind!" was inaudible under the effects (mix transcript heard only a laugh); "Planner" was clipped by the zap; voice c01 overlapped c02 by 0.28 s (and two other joins were under 0.1 s); 35–51 s was 16 s of the same five-critter frame; the "98 of 98" pill covered the WON reason line (caught on stills before r1).
- **r2**: effects ducked 6 dB under the voice, rewind/wah-wah/aww/zap lowered or moved, cues re-spaced (all joins ≥ 0.13 s), push-in on the juggling driver under "And Driver? Juggling." Mix check 27/27. Freeze detection still found the console holding still for 3.6–6.5 s (52–70 s) and a static end card.
- **r3 = final**: slow push-in on the console card and the end card. No freezes left; 27/27 in the mix.

Stranger test (my read, as a harsh judge):
- Product and its fun within 10 s: yes. The kill, LOST, rewind, signal, WON and the title all land by 9.95 s.
- One line to repeat: "Follow the string." (said at 0:48 and again as the close at 1:44).
- One example end to end: Gridlock. Kill → LOST → the note "Nobody had to die here." → one SIGUSR1 → WON → the game's own `[ok]` checks.
- Twist still a surprise: yes. Nothing says process, kernel or QNX before 0:53, apart from the UI's own small footer.

**Not verified:** no human has listened to it. I judged the voice choice, the music and the mix by transcription, loudness numbers and pitch statistics, not by ear. The music is generated; its 75 s bed is reused from 39 s for the second half (a repeat of about 10 s an attentive listener may notice). The whispered lines (c17, c18) transcribe correctly, but I cannot confirm they sound like a real stage whisper.
