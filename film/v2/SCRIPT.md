# Nobody Has To Die: shot script (film v2)

- **Character:** the Host. A big, warm, brassy American game-show host, mid-30s, having the time of her life.
  She talks to the viewer as "contestant", goads you toward the destructive move, gasps when it goes wrong, and
  whispers the twist. See VOICE.md.
- **Length:** 1:56.5 (116.5 s), 20 shots. 1920×1080, 30 fps.
- **Music bed:** an original game-show theme (brass stabs, bongos, xylophone runs), ducked about −14 dB under the VO.
  - Hard cut to silence at S11 (the whisper), then a soft ticking clock with a low synth pad under the console (S12–S13).
  - The theme comes back at S14 and swells into the S16 win. A short sting closes S20.
  - Studio applause and audience reactions are separate SFX layers.
- **VO:** 307 words over 116.5 s = 2.6 words/s overall, against a target of about 2.5. Hot spots run 3.0–3.3 words/s (S07, S09, S13, S18). That is in range for a fast
  game-show host, but if a take sounds rushed, cut the words marked *(trim)*, not the pauses.
- **ElevenLabs v3 tags** are written inline in [brackets]; "[beat]" means a ~0.4 s pause in the edit, not a tag to send.
  Send the line text with its tags; split lines at each "…" pause if v3 rushes them.
- **What's on screen:** every frame is the real Critter Garden (`projects/kill9/ui/v2/`) replaying real recorded QEMU frames, or
  the real console of the same recording. The film adds only titles, two lower-thirds, transitions and the end card (LOOK.md).

## Capture setup

All commands run from the hackathon root. The garden capture uses the shared virtual-clock tool. Replay time equals
virtual time, because the page starts its take at load (`ui/v2/player.js:196-230`, `externalReplay`), so
`--start` is the take time of frame 0.

```sh
cd <hackathon root>    # the folder that holds shared/ and projects/
CAP="node shared/video/capture/capture.mjs --root projects/kill9 --page ui/v2/index.html"
OUT=projects/kill9/film/v2/frames
A="replay=/ui/takes/A-undying.k9t"     # The Undying, one QEMU boot
B="replay=/ui/takes/B-gridlock.k9t"    # Gridlock, both attempts, one QEMU boot
```

- For replays, use `--wait-selector "#stage"`, not `#friends .friend`. The first 2.5 s of each take is level 0 with no critters,
  and the clock is paused while the tool waits, so a critter selector would time out.
- Named scenes (`?scene=ID`, ids in `ui/v2/player.js:3-24`) start paused on their exact frame, so `#friends .friend` is fine for them.
- Don't pass reduced motion. The tool doesn't, and the poses, rejoin pop, bonk, award pop, confetti and rain all need motion.
- The take timeline (from the `.k9t` frames):
  - **A (The Undying):** beacon gen 2/3/4 at 7.16 / 11.23 / 15.87 s; beacon Down (clean stop) at 35.94 s; WON at 42.57 s.
  - **B (Gridlock):**
    - Chain blocked from 3.08 s.
    - Driver Down at 19.11 s; LOST at 21.27 s.
    - Restart; chain again from 28.76 s.
    - SIGUSR1 to planner shows at 44.38 s; WON at 46.51 s.
  - **B console (`ui/takes/B-gridlock.cast`):**
    - `pidin` typed 6.83 s; `kill -9 …driver.pid` typed 16.00 s; casualty line 20.90 s.
    - `kill -USR1 …planner.pid` typed 41.01 s; check lines and RESULT: WIN 46.41 s.

**CAPTURE GAP 1: the console in the v2 look.** There is no `.cast` renderer in `shared/video/` yet. The old one
(`tools/video/render.py:60`) uses agg with Monokai, which is off-look. Smallest fix, in order of preference:
1. Add a Remotion `<Cast>` component in `shared/video/remotion` that reads the asciinema v2 JSON lines and draws them in Plex
   on paper (LOOK.md, "Console pane"). It is deterministic and needs no fonts installed.
2. Or use agg with a custom theme and the repo's font. The font has to be converted from woff2 to TTF first, because agg can't read woff2:
   `python3 -m fontTools.ttLib.woff2 decompress projects/kill9/ui/v2/assets/fonts/ibm-plex-mono-latin-400-normal.woff2`, then
   `agg --font-dir <dir with the .ttf> --font-family "IBM Plex Mono" --font-size 30 --line-height 1.3 --idle-time-limit 100 --theme fff8e9,35283a,35283a,974598,478d6d,9d6e4e,35283a,974598,26a1a1,35283a projects/kill9/ui/takes/B-gridlock.cast $OUT/console-B.gif`.
   `--idle-time-limit 100` keeps the take's real clock, so the times below line up.

The console banner in these takes still reads "kill -9 | LEVEL 3" (recorded before the rename). The shots below frame only
the `pidin` and `k9 check` lines, which don't contain the banner, so no re-record is needed.

**CAPTURE GAP 2: picking a critter (S10).** `capture.mjs` has no click or eval hook. The page highlights a critter's strings
when you click it (`ui/v2/garden.js:323-329`, `highlight()` at `:333`).
- Smallest fix: add `--eval "<js>"` to `capture.mjs`, run once after `--start`. Example:
  `[...document.querySelectorAll('#friends .friend')].find(b => b.textContent.includes('planner')).click()`
- Fallback that needs no code change: mimic the picked look with `--css`. Friends are appended in frame order
  (ui, router, planner, relay, driver), and the four ropes in edge order. **Check the rope order on the first capture.**
  `--css '#friends .friend:nth-child(3) .state{background:#ffdb8b} #strings .rope-group:nth-child(1),#strings .rope-group:nth-child(4){opacity:.24}'`

---

## Beat 1: Cold open (0:00–0:13)

### S01 · 0:00–0:05.5 (5.5 s) · COLD OPEN: THE KILL
**Screen:** the garden, Gridlock, take B.
- Four critters on tin-can phones; the green driver juggling envelopes and sweating.
- At 2.6 s the driver bonks flat ("driver · Down", red **killed** sticker), and the others drop their cans.
- At 4.8 s the violet raincloud verdict pops: **LOST!** / "One friend went down."

**Capture:** `$CAP --query "$B" --wait-selector "#stage" --start 16.5 --duration 5.5 --out $OUT/S01`
**VO:** "Okay, contestant. Big red button. [excited] Hit it!" … (on the bonk) "[gasps] Ohh. Oh no."
**On-screen text:** none (the garden's own goal line "Send one signal. Save everyone." is already up).
**SFX · Music:**
- Bed: short snare drumroll from 0:00.
- At 2.6 s: cartoon bonk and a dull thud on the driver's flop.
- At 4.8 s: a two-note "wah-wah" on muted brass, light rain patter (matches the rain droplets), and an audience "awww".

### S02 · 0:05.5–0:06.7 (1.2 s) · REWIND
**Screen:** the same take running backwards fast (take 21.5 → 4.0 s in 1.2 s, about 15×). The driver un-flops, and the strings re-tie.
Add a light tape-wobble and a single horizontal tracking line in `--lip` pink (LOOK.md). No other overlay.
**Capture:** `$CAP --query "$B" --wait-selector "#stage" --start 4 --duration 17.5 --every 4 --out $OUT/S02` (reverse in the edit).
**VO:** "Rewind!"
**SFX · Music:** tape-rewind squeal; the bed stops dead under it.

### S03 · 0:06.7–0:10.0 (3.3 s) · WHAT YOU COULD WIN
**Screen:** the garden, take B, second attempt.
- A yellow ⚡ **SIGUSR1** sticker slaps onto planner, the middle critter.
- ui, at the far left, opens its envelope with sparkles ("ui · Answered").
- At 2.7 s, **WON!** with confetti: "One signal got a reply. Everyone made it."

**Capture:** `$CAP --query "$B" --wait-selector "#stage" --start 43.8 --duration 3.3 --out $OUT/S03`
**VO:** "Or… here's what you *could* win. [excited] Everybody lives!"
**SFX · Music:** a zap on the sticker (0.6 s in); a confetti pop, big studio applause and a brass "ta-da" on WON.

### S04 · 0:10.0–0:13.0 (3.0 s) · TITLE
**Screen:** hold the last S03 frame, darkened 15% with a gingham vignette.
- The title **Nobody Has To Die** slaps down in the garden's goal-line style (Nunito 1000, ink with a thick paper stroke), with an award-pop.
- Under it, a small `kill -9` in Plex, like the wordmark's subtitle (LOOK.md "Title").

**Capture:** reuse the last frame of S03.
**VO:** "Welcome to… [laughs] Nobody Has To Die!"
**On-screen text:** `Nobody Has To Die` / `kill -9`
**SFX · Music:** the theme's 2-second sting on the title slap; applause tails off.

## Beat 2: The moment, and the reflex that fails (0:13–0:38.5)

### S05 · 0:13.0–0:17.5 (4.5 s) · THE MOMENT
**Screen:** the garden, The Undying, take A.
- The caretaker (blue critter in a cap with a life ring, "slm · Idle") and a sleepy purple **beacon**.
- A dotted teal thread joins them. Goal line: "Stop the endless comebacks."

**Capture:** `$CAP --query "$A" --wait-selector "#stage" --start 2.6 --duration 4.5 --out $OUT/S05`
**VO:** "Something freezes. What do you do? [beat] Yeah. You force-quit it."
**SFX · Music:** the bed comes back light (bongos and xylophone only).

### S06 · 0:17.5–0:24.5 (7.0 s) · KILL IT. IT'S BACK.
**Screen:** the garden, take A. Beacon pops back three times: a squash-and-stretch "rejoin", and a curved-arrow restart badge appears.
Jump-cut on each pop. Edit from one 10 s capture:
- take 6.5–8.2 (pop 1 at 7.16);
- 10.5–12.2 (pop 2 at 11.23);
- 15.2–18.8 (pop 3 at 15.87, then hold).

**Lower-third**, from 4.5 s, in the garden's label style: `beacon · life 4` (LOOK.md "Lower-third").
**Capture:** `$CAP --query "$A" --wait-selector "#stage" --start 6.5 --duration 12.3 --out $OUT/S06`
**VO:**
- "Kill it!" (pop) "…It's back."
- "Kill it!" (pop) "Back."
- (pop) "[laughs] Folks, it's on its *fourth life*."

**SFX · Music:** a spring "boing" on each pop, a rising xylophone note each time, and an audience laugh after the third.

### S07 · 0:24.5–0:32.5 (8.0 s) · WHY
**Screen:** the garden, take A, after the third respawn. The caretaker beams; beacon dozes with its restart badge.
Reason line: "The caretaker brought its friend back again." Slow 4% push-in toward the caretaker.
**Capture:** `$CAP --query "$A" --wait-selector "#stage" --start 18 --duration 8 --out $OUT/S07`
**VO:** "See the guy with the life ring? That's the caretaker. Something dies, he brings it back. [beat] Bet you read that on a slide once. *(trim: "once")* [laughs] And forgot."
**SFX · Music:** bed; a single "ding" on "caretaker".

### S08 · 0:32.5–0:38.5 (6.0 s) · ASK, DON'T KILL
**Screen:** the garden, take A.
- Beacon lies down for good with a bandage ("beacon · Down"); this time it's a clean stop, not a kill.
- The caretaker stays smiling. **WON!** with confetti: "The caretaker let its friend stay stopped."

Edit: take 35.4–37.0, jump-cut to 39.5–43.9 (WON lands at 4.67 s into the shot).
**Capture:** `$CAP --query "$A" --wait-selector "#stage" --start 35.4 --duration 8.5 --out $OUT/S08`
**VO:** "So the hammer loses here. Don't out-kill the lifeguard. [beat] Ask him." … (on WON) "Stopped. Nobody hurt."
**SFX · Music:** a soft "pff" as beacon lies down; a confetti pop and short applause on WON.

## Beat 3: Round two, and the insight (0:38.5–0:53.5)

### S09 · 0:38.5–0:46.5 (8.0 s) · ROUND TWO: GRIDLOCK
**Screen:** the garden, Gridlock, take B, first attempt.
- Five critters in a row: ui, router, planner and relay hold tin cans on strings, each "Waiting".
- The green driver at the end juggles envelopes and sweats ("driver · Busy").
- Goal line: "Send one signal. Save everyone." Reason line: "4 friends are waiting for a reply."

**Capture:** `$CAP --query "$B" --wait-selector "#stage" --start 3.5 --duration 8 --out $OUT/S09`
**VO:** "Round two. Gridlock! Five friends on tin-can phones, each one waiting on the next. And Driver, at the end? [beat] Juggling. Sweating. *(trim: "Sweating.")* Never answering."
**SFX · Music:** a "Round two!" brass sting at 0:00, bongos under; soft paper-envelope flutters on the juggling.

### S10 · 0:46.5–0:53.5 (7.0 s) · THE INSIGHT
**Screen:** the same frame, with planner picked: its label turns butter-yellow, and only its two strings stay bright (router→planner, planner→relay).
The other strings fade to 24%. Slow 6% push-in on planner.
**Capture:** **CAPTURE GAP 2.** With the `--eval` fix:
`$CAP --query "$B" --wait-selector "#stage" --start 8 --duration 7 --eval "[...document.querySelectorAll('#friends .friend')].find(b=>b.textContent.includes('planner')).click()" --out $OUT/S10`.
Fallback: the same command with the `--css` line from the setup section instead of `--eval`.
**VO:** "Here's the secret of the show. The one who *looks* broken? Almost never the one you fix. [beat] Follow the string."
**On-screen text:** none. The picked strings say it.
**SFX · Music:** the bed thins to a single plucked bass line; a soft "pluck" as the strings light up.

## Beat 4: The twist (0:53.5–1:12.0)

### S11 · 0:53.5–0:57.5 (4.0 s) · TWIST IN
**Screen:** hold the S10 frame for 1.5 s.
- Then the meadow peels away from the top-right corner like a vinyl sticker, with a cream edge and a curl shadow (LOOK.md "Transitions").
- Underneath is the console pane (S12's first frame) on paper.

**Capture:** last frame of S10, plus the first frame of S12.
**VO:** "[whispers] Oh, and one more thing." … "[whispers] These aren't drawings."
**SFX · Music:** **all music cuts** on "Oh". Room tone only, then a long sticker-peel rip under the transition.

### S12 · 0:57.5–1:03.5 (6.0 s) · EVERY CRITTER IS A PROCESS
**Screen:** the console pane (Plex, ink on paper, inside the garden's book frame).
- `pidin` prints five rows: `driver NANOSLEEP`, `relay REPLY 45066`, `planner REPLY 49163`, `router REPLY 53260`, `ui REPLY 57357`.
- At 2.5 s, five small sticker chips in each critter's coat colour pop beside the names (teal ui, violet router, coral planner, blue relay, green driver), tying each row to its critter.

**Capture:** console take B, 6.5 → 9.5 s, then hold to 6.0 s (CAPTURE GAP 1).
**VO:** "Every critter is a real process. On a real QNX kernel. Same names. Same chain. [beat] Same wait."
**On-screen text:** the console only.
**SFX · Music:** a soft ticking clock and a low pad; faint key clicks while `pidin` is typed (added foley).

### S13 · 1:03.5–1:12.0 (8.5 s) · THE NOTE
**Screen:** the console, take B.
- `kill -9 $(cat /tmp/k9/run/driver.pid)` is typed, then `k9 check`.
- The game prints: `[!!] casualty: driver is dead or was restarted. Nobody had to die here.` and `RESULT: LOST`.
- At 5.4 s, the words **Nobody had to die here.** get a highlighter swipe in the signal-sticker yellow. Hold to the end.

**Capture:** console take B, 15.8 → 21.4 s, then hold 2.9 s.
**VO:** "When Driver flopped earlier? A real process died. And the game left you a note. [beat] *'Nobody had to die here.'* [laughs] Rude. Fair… but rude."
**SFX · Music:** key clicks on the typing; an audience "ooooh" on the casualty line; the clock keeps ticking.

## Beat 5: The strong example, through to its payoff (0:72–1:34.5)

### S14 · 1:12.0–1:19.5 (7.5 s) · SECOND TRY
**Screen:** back in the garden (the sticker peels back on), take B second attempt. The chain is tangled again, and the driver juggles.
**Capture:** `$CAP --query "$B" --wait-selector "#stage" --start 36 --duration 7.5 --out $OUT/S14`
**VO:** "Second try. No hammer. Planner's the only one whose call the kernel's allowed to cut. Everybody else? [beat] On 'please hold'."
**SFX · Music:** the theme returns softly; a reverse peel sound on the transition.

### S15 · 1:19.5–1:22.5 (3.0 s) · THE TAP
**Screen:** the console pane slides up over the bottom 40% of the garden: `kill -USR1 $(cat /tmp/k9/run/planner.pid)` typed.
**Capture:** console take B, 40.9 → 41.9 s, then hold 2.0 s. The garden under it is the S14 last frame.
**VO:** "So. One tap on the shoulder. [beat] To Planner."
**SFX · Music:** key clicks; the bed holds one suspended chord.

### S16 · 1:22.5–1:29.5 (7.0 s) · THE PAYOFF
**Screen:** the console slides away; full garden, take B.
- At 1.0 s, a ⚡ **SIGUSR1** sticker slaps onto planner, and planner drops its can.
- ui opens its envelope ("ui · Answered").
- At 3.1 s, **WON!** with confetti: "One signal got a reply. Everyone made it." Hold.

**Capture:** `$CAP --query "$B" --wait-selector "#stage" --start 43.4 --duration 7 --out $OUT/S16`
**VO:** "Planner hangs up. 'Sorry, couldn't reach relay.' And that message runs all the way back… [excited] and ui gets its answer!"
**SFX · Music:** a zap on the sticker; a rising xylophone run; at WON, a confetti pop, full theme and big applause.

### S17 · 1:29.5–1:34.5 (5.0 s) · THE GAME AGREES
**Screen:** the console pane, take B. `k9 check` prints:
- `[ok] all five units alive, none restarted`
- `[ok] exactly one SIGUSR1 was used (planner x1)`
- `[ok] ui got its reply: "degraded: planner could not reach relay (Interrupted function call)"`
- `RESULT: WIN`

The `[ok]` marks tick in green one after another.
**Capture:** console take B, 45.6 → 46.6 s, then hold 4.0 s.
**VO:** "Five friends. Five alive. One signal. [beat] Nobody had to die."
**SFX · Music:** a "ding" per `[ok]` line; applause under.

## Beat 6: Proof (1:34.5–1:44.5)

### S18 · 1:34.5–1:44.5 (10.0 s) · EVERY LEVEL
**Screen:** six real WON scenes, 1.67 s each, cut on the beat with a sticker-slap transition:
1. Domino ("Guess who comes back.")
2. Borrowed Crown ("Help the vault open.")
3. Two Owners
4. Fire and Forget
5. No Ability
6. Untrusted

**Lower-third** from 4.0 s, in the verdict-pill style: `8 levels · 86 of 86 checks passed`.
**Capture:** one command per scene, each `--duration 1.7`:
- `$CAP --query "scene=domino-won" --wait-selector "#friends .friend" --duration 1.7 --out $OUT/S18-domino`
- the same with `scene=crown-won`, `scene=owners-won`, `scene=pulses-won`, `scene=ability-won`, `scene=untrusted-won` → `$OUT/S18-<name>`.

**VO:** "The game never checks what you typed. It reads the live system. Every tempting wrong move is a test that can't win. Eight levels. Eighty-six checks. [beat] Eighty-six passes."
**SFX · Music:** the theme at full energy; a bright "ding" on each cut; a cymbal on "passes".

## Beat 7: The person ends (1:44.5–1:56.5)

### S19 · 1:44.5–1:51.5 (7.0 s) · FOLLOW THE STRING
**Screen:** the Gridlock WON scene held, slow 8% push-in toward ui holding its open envelope, with sparkles. Confetti still on screen.
**Capture:** `$CAP --query "scene=gridlock-won" --wait-selector "#friends .friend" --duration 7 --out $OUT/S19`
**VO:** "So next time something freezes on you at 2 a.m.? You won't reach for the hammer. [beat] You'll follow the string."
**SFX · Music:** the theme drops to a warm half-time version; applause fades out.

### S20 · 1:51.5–1:56.5 (5.0 s) · END CARD
**Screen:** the end card (LOOK.md "End card"): gingham, the garden's book frame, and the title **Nobody Has To Die**.
- Small `kill -9` subtitle; the caretaker and the answered critter as stickers.
- `A puzzle game on QNX 8.0 · 8 levels · codelab included` and `github.com/saurabh4269/nobody-has-to-die`.

**Capture:** a static HTML end card built from the ui/v2 tokens. Render it with `$CAP`-style capture or as a Remotion composition.
**VO:** "Nobody Has To Die. Boots right on your laptop. Bring snacks! [laughs] Goodnight, everybody!"
**SFX · Music:** the closing 3-second sting, then applause and a crowd "woo".

---

## Timing table

| Shot | In | Out | Dur | Words |
|---|---|---|---|---|
| S01 | 0:00.0 | 0:05.5 | 5.5 | 10 |
| S02 | 0:05.5 | 0:06.7 | 1.2 | 1 |
| S03 | 0:06.7 | 0:10.0 | 3.3 | 8 |
| S04 | 0:10.0 | 0:13.0 | 3.0 | 6 |
| S05 | 0:13.0 | 0:17.5 | 4.5 | 11 |
| S06 | 0:17.5 | 0:24.5 | 7.0 | 13 |
| S07 | 0:24.5 | 0:32.5 | 8.0 | 26 |
| S08 | 0:32.5 | 0:38.5 | 6.0 | 15 |
| S09 | 0:38.5 | 0:46.5 | 8.0 | 24 |
| S10 | 0:46.5 | 0:53.5 | 7.0 | 20 |
| S11 | 0:53.5 | 0:57.5 | 4.0 | 8 |
| S12 | 0:57.5 | 1:03.5 | 6.0 | 17 |
| S13 | 1:03.5 | 1:12.0 | 8.5 | 25 |
| S14 | 1:12.0 | 1:19.5 | 7.5 | 20 |
| S15 | 1:19.5 | 1:22.5 | 3.0 | 8 |
| S16 | 1:22.5 | 1:29.5 | 7.0 | 21 |
| S17 | 1:29.5 | 1:34.5 | 5.0 | 10 |
| S18 | 1:34.5 | 1:44.5 | 10.0 | 30 |
| S19 | 1:44.5 | 1:51.5 | 7.0 | 21 |
| S20 | 1:51.5 | 1:56.5 | 5.0 | 13 |
| **Total** | | | **116.5** | **307** (tags excluded) |

- The twist runs S11–S13, 0:53.5–1:12.0. That is inside the middle third (0:38.8–1:17.7).
- Nothing before 0:53.5 says "process", "kernel" or "QNX" aloud. The garden's tiny footer `QNX 8.0 · QEMU · simulated hardware` is part of the UI and stays.

## SOURCES

Every number or quoted product line spoken or shown, with the committed file it comes from.

| # | Number / line as spoken or shown | file:line | Exact text in file |
|---|---|---|---|
| 1 | "One friend went down." (S01 reason) | `projects/kill9/ui/v2/garden.js:75` (level 3 casualty branch) and the frame `ui/takes/B-gridlock.k9t:40` | `return "One friend went down.";` · frame `21.267 … "result":"LOST"` |
| 2 | "One signal got a reply. Everyone made it." (S03, S16) | `ui/v2/garden.js:35`; frame `ui/takes/B-gridlock.k9t:87` | `"One signal got a reply. Everyone made it.",` · `46.513 … "result":"WON"` |
| 3 | "fourth life" / `beacon · life 4` (S06) | `ui/takes/A-undying.k9t:31`; `ui/takes/A-undying.cast:572` | `15.866 … "gen":4` · `[ok] no beacon process right now (it was started 4 times)` |
| 4 | "The caretaker brought its friend back again." (S07) | `ui/v2/garden.js:90` | `return "The caretaker brought its friend back again.";` |
| 5 | WON on a clean stop, "The caretaker let its friend stay stopped." (S08) | `ui/takes/A-undying.k9t:83`; `ui/v2/garden.js:33`; `ui/takes/A-undying.cast` (decoded, `[ok] the last beacon got SIGTERM and shut down cleanly: it was stopped, not killed`) | `42.566 … "result":"WON"` · `"The caretaker let its friend stay stopped.",` |
| 6 | "Five friends" / "4 friends are waiting for a reply." (S09) | `ui/takes/B-gridlock.k9t:6` (5 units, 4 in REPLY); `ui/v2/garden.js:101-105` | `"state":"REPLY"` ×4 (ui, router, planner, relay) + driver `NANOSLEEP` · `waiting + " friends are waiting for a reply."` |
| 7 | "Send one signal. Save everyone." (goal line, on screen throughout Gridlock) | `ui/v2/garden.js:24` | `"Send one signal. Save everyone.",` |
| 8 | `pidin` rows: driver NANOSLEEP; relay/planner/router/ui REPLY on 45066/49163/53260/57357 (S12) | `ui/takes/B-gridlock.cast`, output after the `pidin` typed at 6.83 s (decoded) | `45066 1 driver NANOSLEEP` / `49163 1 relay REPLY 45066` / `53260 1 planner REPLY 49163` / `57357 1 router REPLY 53260` / `61454 1 ui REPLY 57357` |
| 9 | "Nobody had to die here." (S13, echoed S17) | `ui/takes/B-gridlock.cast:434` (t = 20.90 s); source `src/levels.c:272` | `[!!] casualty: driver is dead or was restarted. Nobody had to die here.` |
| 10 | `RESULT: LOST` (S13) | `ui/takes/B-gridlock.cast:452` | `RESULT: LOST  this attempt can't be won any more.` |
| 11 | "'Sorry, couldn't reach relay.'" (S16, paraphrase of ui's real reply) | `ui/takes/B-gridlock.cast:931` | `ui got its reply: "degraded: planner could not reach relay (Interrupted function call)"` |
| 12 | "Five friends. Five alive. One signal." (S17) | `ui/takes/B-gridlock.cast:911`, `:917`, `:948` | `[ok] all five units alive, none restarted` · `[ok] exactly one SIGUSR1 was used (planner x1)` · `RESULT: WIN` |
| 13 | "Planner's the only one whose call the kernel's allowed to cut" (S14) | `ui/takes/B-gridlock.cast` map lines; `docs/levels.md` (Gridlock row) | `channels: router=UNBLOCK planner=UNBLOCK relay=plain driver=UNBLOCK` · "Only relay's channel is plain; the others set `_NTO_CHF_UNBLOCK`." (planner is relay's only client) |
| 14 | "The game never checks what you typed. It reads the live system." (S18) | `README.md:7`; `WRITEUP.md` ("`k9 check` never looks at what you typed. It reads live state") | `you won by reading live system state (never what you typed).` |
| 15 | "Every tempting wrong move is a test that can't win" (S18) | `README.md:144`; `tests/last-run.txt:5,22-29` | "the tempting wrong moves first (each must *not* win)" · `[PASS] L3 wrong move: kill -9 driver (a casualty) loses` |
| 16 | "Eight levels" / `8 levels` (S18, S20) | `tests/last-run.txt:63`; README level table | `== level 8` |
| 17 | "Eighty-six checks. Eighty-six passes." / `86 of 86 checks passed` (S18) | `tests/last-run.txt:98` | `86/86 checks passed  (console log: build/test-console.log)` |
| 18 | "Boots right on your laptop" (S20) | `README.md:5` | `shell in QEMU on any laptop.` |
| 19 | `QNX 8.0` (S12 VO "a real QNX kernel", S20 card) | `README.md:3-4`; `ui/v2/index.html` footer | `understanding a real QNX 8.0 mechanism` · `QNX 8.0 · QEMU · simulated hardware` |
| 20 | `github.com/saurabh4269/nobody-has-to-die` (S20) | `shared/VIDEO-PLAN.md` (New names table) | `github.com/saurabh4269/nobody-has-to-die` |

No QNX timing or performance number appears anywhere (licence §4.6(i)). The only numbers are our own counts: lives, units, signals, levels and test checks.
