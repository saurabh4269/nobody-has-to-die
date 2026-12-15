# Video plan: kill -9: The Game

Story brief written with the `story-first-demo-film` method. It covers what the film says and shows. Production (recording, voice, edit) happens later with the screen-recording production skill. All heavy rendering runs on Azure through `burst`, never on the Mac.

Project in one line (checked against `src/levels.c` and `tests/test_levels.py`): eight puzzles that run on a real QNX 8.0 system in QEMU. Each one is a small set of game-owned processes in trouble. You fix them with ordinary QNX tools (`pidin`, `slmctl`, `on`, `kill`, a config edit), and `k9 check` decides from real system state (/proc, slm), never from what you typed.

## The six answers

1. **Whose moment?** A developer, late at night, on their first week with QNX. They have just typed `kill -9` at a process, watched it come back with a new PID, done it again, and again. Half annoyed, half delighted. This is first person: their voice, their terminal.
2. **Why do today's options fail them?** Every QNX introduction says the same three sentences: drivers are just processes, they talk by passing messages, and when one dies something brings it back. You read them, you nod, and you forget them, because a slide never pushes back. Nothing lets you poke at those ideas and get it wrong.
3. **The one reframing insight.** *In a game called kill -9, kill -9 is never the answer.* Checked against `tests/test_levels.py`:
   - Killing the obvious target never wins. L1's beacon respawns (NOT YET). Killing L3's driver is a casualty (LOST). So is L6's logger (LOST). Killing L8's intruder loses, and killing L5's old driver first causes an outage (LOST).
   - The key move of every level is something else: `slmctl`, a prediction, one SIGUSR1, `on -p`, starting a second driver, a config change, or `on -A`.
   - Keep the wording "is never the answer". Don't say "never appears": L7's test uses `slay -s KILL` only to clear away a wrong attempt. QNX is built to outlive the kill. You win by finding out who owns a process and who is waiting on whom.
4. **What makes it real?**
   - It is a real QNX 8.0 kernel in QEMU, not a mock. The `pidin` states (REPLY, RECEIVE), slm's restarts, and the `slog2info` lines "terminated by uncaught signal 9" are the system's own output.
   - The checker reads /proc and slm. The automated playthrough proves that every tempting wrong move does not win. We show the pass count, which the licence allows; we show no timing.
   - Stakes line: "QNX runs in hundreds of millions of vehicles." This is QNX's own current wording (boilerplate of its 20 Oct 2026 press release, qnx.software/en/press-release/2026/blackberry-qnx-royalty-backlog-exceeds-1-2-billion). Decided 2026-12-15 instead of the older "more than 275 million" figure (a Dec 2025 Counterpoint number, still repeated in Aug 2026 interviews), so the film carries no number we would have to keep re-verifying.
5. **The one strong example, start to finish: Level 3, Gridlock.**
   - `ui` has waited forever for an answer. The live view shows yellow "waiting on" cables running ui → router → planner → relay → driver, and the driver never replies.
   - The instinct is `kill -9` the driver. `k9 check` says LOST: "casualty: driver is dead or was restarted. Nobody had to die here."
   - Restart the level and read `pidin`. Then send one gentle `kill -USR1` to `planner`, the only unit whose server channel lets the kernel interrupt its MsgSend. planner's MsgSend returns with an error, and planner replies "degraded" to router. router answers ui.
   - The cables untangle, ui is no longer REPLY-blocked, and the goal bar flips from NOT YET to WON.
6. **How does the person end?** They stop nodding at the slide sentence and start asking the right question. Closing line: *"Next time someone tells me that when a driver crashes, it just comes back, I'll ask who brings it back, and how to make it stop."* Then the name, on the game's own Photon-style desktop.

## Choices

- **Hook shape:** a lived moment in first person with a small provocation. The undying process is on screen from frame one. The twist (kill -9 is never the answer) is held for the middle third, where it lands inside Gridlock.
- **Register and music:** dry wit with real tension in the middle. Start with a low synth pulse with a slight chiptune edge, to match the retro Photon look. Tension builds as the gridlock cables appear. Two beats of silence before the twist line. A small lift at WON.
- **Voice:** first person, calm, dry, a bit amused, in a mid-range voice (gender open; choose by ear from two takes). It is a developer talking to themselves at night, not a presenter. No hype.
- **Narration share:** about 50%. The product's own words carry the key moments. `[--] casualty ...` and `[ok] ...` from `k9 check`, the NOT YET / WON pill, and the "degraded" line in planner's log appear on screen with no voice over them. Add typing sound from the real keystroke timing.
- **Tech in the story?** Yes, because the audience is QNX developers and judges and the insight is technical. The pieces are named inside the story, one per moment: slm in the hook, Send/Receive/Reply in Gridlock. The montage gets one short phrase each for priority inheritance, resource managers, pulses, abilities and pathtrust. There is no list slide.
- **Nearest reference:** the Aevy short. Borrow its cold open inside the problem, its one insight that changes how you see it, and its ending on the person's choice. Don't borrow its dread; this is a game.
- **Real-world footage:** none needed. The product lives in a terminal and a browser. Everything on screen is a real capture.
- **Length target:** about 2:10. That leaves room for one complete example plus a fast montage, under the 3:00 limit.

## Beats → shots

The screen layout throughout is the QEMU serial console (left, about 45%) and the k9view Photon-style live view (right, about 55%), both from the same boot. The goal bar is always visible. Captions sit under the picture; there are no word cards.

| # | Time | Beat | Line (VO unless marked) | Picture (what to capture) | Sound |
|---|------|------|-------------------------|---------------------------|-------|
| 1 | 0:00–0:12 | Moment | "I killed it. It came back. I killed it again. New PID. Again." | L1: `kill -9 $(cat /tmp/k9/run/beacon.pid)` three times. The beacon window collapses and pops back with the flash. `k9 map` shows the new pid and gen 2, 3, 4 | Key clicks, one soft thud per kill |
| 2 | 0:12–0:28 | Failure | "Every QNX intro tells you this: drivers are just processes, and when one dies, something brings it back. I'd read that ten times. I'd never had to fight it." Caption: *QNX runs in hundreds of millions of vehicles.* | Live view: the dashed slm supervision line to beacon. Console: `pidin` showing beacon's parent is slm. `slog2info \| grep "signal 9"` | Pulse bed comes in |
| 3 | 0:28–0:40 | First lesson | "So you don't argue with the process. You talk to whoever owns it." | `slmctl "stop beacon"` → `k9 check` → `[ok]` lines, pill NOT YET → WON | A small click on WON, no fanfare yet |
| 4 | 0:40–0:58 | Gridlock set-up | "Level three. One window has been waiting for an answer since boot." | L3 start; live view shows the yellow cable chain ui → router → planner → relay → driver. `pidin` with REPLY and RECEIVE states | Tension rises |
| 5 | 0:58–1:08 | The instinct | (none: the product speaks) | `kill -9 $(cat /tmp/k9/run/driver.pid)` → driver window collapses → `k9 check`: `[!!] casualty: driver is dead or was restarted. Nobody had to die here.`, pill LOST | Music cuts out on LOST |
| 6 | 1:08–1:16 | **Twist** | (after two beats of silence) "In a game called kill -9, kill -9 is never the answer." | Hold the real LOST frame, caption under it | Silence, then the line |
| 7 | 1:16–1:40 | Insight → example | "The kernel knows who is waiting on whom. And some of those waits are allowed to be interrupted." | `k9 restart`. `pidin` again, highlighting planner REPLY-blocked on relay. `kill -USR1 $(cat /tmp/k9/run/planner.pid)` → the cables from ui, router and planner disappear (ui leaves REPLY; relay, untouched, still waits on driver) → `k9 check` `[ok]` → **WON**. `tail -2 planner.log` shows "MsgSend to relay failed: Interrupted function call" (the check shows ui's reply: "degraded: planner could not reach relay") | Bed returns, lift on WON |
| 8 | 1:40–1:58 | It keeps going | "Eight levels. A vault that opens only for a borrowed priority. A driver you swap while someone's reading it. An alarm that stops waiting. Root, split into pieces. And code the kernel simply refuses to run." | Fast montage, one real WON frame per level (L4 vault log line, L5 FRESH, L6 pulses, L7 io granted / setuid denied, L8 "Operation not permitted"). Last frame: `tests/test_levels.py` summary with the real pass count | Bed, light rhythm |
| 9 | 1:58–2:10 | Payoff + close | "Next time someone tells me that when a driver crashes, it just comes back, I'll ask who brings it back, and how to make it stop." | The codelab page scrolling to the Gridlock step, which shows the same console output we just watched. End on the k9view desktop with the Q launcher, title "kill -9: The Game", and "QNX 8.0 · QEMU · codelab" under it | Last note, then silence |

### Shots to record (on purpose, per beat)

Each take is its own short QEMU boot (≤ 2 min, under the host-wide QEMU lock in `tests/qnxplay.py`). A small driver script types the commands at human pace into the serial console. It is the same mechanism as `tests/qnxplay.py`, with a delay per character. The second serial port streams to `tools/k9view` on 127.0.0.1:5590.

Final shot list (recorded; the cut is defined in `tools/video/edl.json` and the takes are kept in `ui/takes/`):

- **Take A `A-undying` (beats 1–3):** L1. `k9 map`, three `kill -9`s, `k9 map`, `pidin -p beacon -F "%a %e %N %J"` (ppid = slm), `slog2info | grep -c "terminated by uncaught signal 9"`, `slmctl "stop beacon"`, `k9 check` (WON).
- **Take B `B-gridlock` (beats 4–7):** L3. `k9 map`, `pidin` chain (four REPLY, driver NANOSLEEP), `kill -9` driver, `k9 check` (LOST, `[!!] casualty`), `k9 restart`, `pidin`, `kill -USR1` planner, `k9 check` (WON), `tail -2 planner.log`. Beat 6 is a freeze of this take's LOST frame.
- **Take C `C-crown-owners-pulses` (beat 8):** L4 `on -p 40 k9 send vault open`, L5 start thermod2 then `slay thermod`, L6 `notify=pulse` + `slmctl "restart alarm"`, each with `k9 check` (WON) and a hold.
- **Take D `D-ability-untrusted` (beat 8):** L7 `on -u 100:100 -A nonroot,allow,io porter`, L8 `on -A deny,all,inherit,untrusted_exec loader`, each with `k9 check` (WON).
- **Card (beat 8 end):** the real tail of `results/test-run.txt` (`tests/last-run.txt` when film v2 was cut) set in a terminal style (the renderer drops any line with a time unit).
- **Codelab (beat 9):** the codelab rendered to HTML and scrolled through the Gridlock step, then the Photon-style end card (`tools/video/endcard.html`).

Capture and render (`tools/video/render.py`, run on a burst VM by `tools/video/vm.sh`):
- Console: the asciinema cast rendered with agg.
- Live view: the page's `?replay=` mode plays the take's frames by its own clock; Playwright screenshots it continuously (sharper than a page video) and ffmpeg rebuilds the timing.
- Voice-over: Azure OpenAI `gpt-4o-mini-tts`, rendered in two voices (`ash`, `sage`) so a human can pick by ear; the film uses `ash`.
- ffmpeg composes console (left) and live view (right) of the same boot at 1920×1080, adds the line as a subtitle and the stakes caption, and joins the beats. No music.

Before editing, check every frame: no boot timestamps, no timing columns, no "ms" anywhere. The licence bans QNX timing numbers. `procnto -v` boot lines must be cut or kept off screen.

## Disclosures (upload text and AUDIT.md only, never in the film)

- AI voice (Azure TTS through Foundry) and AI or library music, if used.
- Commands are typed by a script at human pace. Takes are joined across separate QEMU boots, and level restarts between takes are cut.
- Sound effects (key clicks, thud) are added in the edit. The game itself is silent.
- Nothing is staged. All console and view output is real output of the game on QNX 8.0 in QEMU (x86_64). The Pi 5 build compiles but is not shown running unless we test it on hardware.

## Stranger test (fill after the cut)

- Problem felt within ~10 s?
- One repeatable line? (target: "kill -9 is never the answer")
- One example seen through to the payoff? (Gridlock, from LOST to WON)
- Twist still a surprise? (it must not appear in the title, the thumbnail or the first 60 s)
- Not yet listened to by a human:
