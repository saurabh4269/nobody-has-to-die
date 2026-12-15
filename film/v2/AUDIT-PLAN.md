# Nobody Has To Die film v2: audit plan

Honesty notes for the film. None of this goes in the film. It goes in the YouTube/Devpost description and, after the
cut, in `film/AUDIT.md` (VIDEO-PLAN deliverable). Re-check each item against the final cut.

## Real

- **The garden frames.** Critter Garden (`ui/v2/`) replaying the real JSON frames that the game streamed on its second serial
  port during two QEMU x86_64 boots of the game image on QNX 8.0:
  - take A, `ui/takes/A-undying.k9t`;
  - take B, `ui/takes/B-gridlock.k9t`;
  - the montage uses the named scenes in `ui/v2/recordings.js`, packed from takes A–D and the Domino recording (`ui/v2/CAPTURE.md`).
  - The creature's pose, label, strings, stickers and verdict all come from the frame (`ui/v2/garden.js`).
- **The console.** The real serial console of the same take-B boot (`ui/takes/B-gridlock.cast`), with its `pidin`, `kill`,
  `k9 check` output, and the line "Nobody had to die here." printed by the game (`src/levels.c:272`).
- **The counts:**
  - beacon started 4 times (A);
  - 5 units, 4 waiting; exactly 1 SIGUSR1; all five alive (B);
  - 8 levels; 86/86 checks passed (`tests/last-run.txt:98`, fresh-clone run of commit ed2032c).

## Simulated, staged or edited (disclose)

- **Platform:** QNX 8.0 runs in QEMU x86_64 on a laptop, not on a board. The units are small game programs (one binary, `k9u`,
  under many names). They drive no hardware. The garden footer says "simulated hardware".
- **Input:** commands were typed by a script at human pace (`tests/film_takes.py`), not by a person.
- **Edits:**
  - Takes A and B are separate boots.
  - Shots are trimmed and jump-cut (S06, S08).
  - The cold-open rewind is take B played backwards at about 15×.
  - Frames are held under lines (S04, S12, S13, S15, S17).
  - The console pane is restyled into the garden's look (font and colours); its text is unchanged.
- **Dramatisation:** the host's "big red button" is a figure of speech. The kill was `kill -9 $(cat /tmp/k9/run/driver.pid)` typed in the console.
- **Paraphrase:** "Sorry, couldn't reach relay" paraphrases ui's real reply, `degraded: planner could not reach relay (Interrupted function call)`.
- **Added sound:** all music and SFX are original, generated with the ElevenLabs sound/music API. That includes the studio
  applause, audience reactions and console key clicks; the recordings have no sound.
- **Voice:** the host is an AI voice (ElevenLabs `eleven_v3`).
- **Art:**
  - The critters were made with GPT-6.2 Astra image generation.
  - The meadow and raincloud were made with FLUX.2-pro on Azure AI Foundry (prompts in `ui/v2/assets/art/`, `tools/k9view/fun/img/PROMPTS.md`).

## Licence check (QNX §4.6(i))

- No QNX timing, latency or performance number appears, spoken or shown, and there is no QNX-vs-anything comparison.
- The only numbers are counts of our own game's state and our own test results.
- "Every critter is a real process on a real QNX kernel" is a functional statement about our own game running on QNX. It does
  not evaluate QNX.

## Accuracy notes for the reviewer

- "Planner's the only one whose call the kernel's allowed to cut" simplifies the level. Only relay's channel is plain, and the
  others set `_NTO_CHF_UNBLOCK` (`docs/levels.md`, Gridlock). So a SIGUSR1 interrupts planner's MsgSend at once (EINTR, logged in
  `planner.log`), while the single signal sent to ui, router or relay instead leaves ui blocked and loses (`tests/last-run.txt:26-28`).
- "Something dies, he brings it back" means slm restarts the components it supervises (level 1). It does not restart everything.
- The README's "Last run: 63/63" (README.md:145) is older than `tests/last-run.txt` (86/86, which includes edge cases). The film
  uses 86/86 with its file. Someone should update the README line so the two agree (not done here: code and docs are out of scope).
- The console banner in takes A/B reads "kill -9", because they were recorded before the rename. The film frames only lines without the banner.

## Upload-description disclosure draft (paste, then adjust to the final cut)

> Nobody Has To Die is a puzzle game where every piece is a real QNX 8.0 process, and the tempting `kill -9` never wins.
> - All game footage is real output of the game on QNX 8.0 in QEMU x86_64: the Critter Garden replaying recorded live-view frames,
>   and the serial console of the same run.
> - Commands were typed by a script at human pace. Shots come from two QEMU boots, trimmed and joined; the opening rewind is the
>   same recording played backwards.
> - The game's units are small simulated programs; they drive no hardware.
> - The host voice is AI (ElevenLabs). The music and sound effects are AI-generated and original.
> - The critter art is AI-generated (GPT-6.2 Astra; meadow and raincloud by FLUX.2-pro).
