# Nobody Has To Die: upload text (film v2)

- **Film:** `film/v2/nobody-has-to-die.mp4` (1920×1080, 30 fps, H.264 + AAC; duration and loudness in `AUDIT.md`).
- **Captions:** `film/v2/nobody-has-to-die.srt` (upload it as the English subtitle track).
- **Thumbnails:** `shared/branding/nobody-has-to-die/thumb-16x9.png` (YouTube, 1280×720) and `thumb-3x2.png` (Devpost, 1500×1000).
  `alternate.png` is a spare. None of them contains text.
- The end card shows `github.com/saurabh4269/nobody-has-to-die`. Make the repo public before the video goes live.

## YouTube

**Title:** Nobody Has To Die: a puzzle game where kill -9 always loses (QNX 8.0)

**Description** (paste as is; add the Devpost link at the end once it exists):

```
Something freezes. You force-quit it. On QNX, that reflex loses.

Nobody Has To Die is a puzzle game that boots straight into a QNX 8.0 shell. Every critter on the board is a real QNX process. Each level has a tempting kill -9, and it never wins. You win by finding out who supervises a process and who is waiting on whom: stop a respawning beacon the way its supervisor allows, or untangle a chain of blocked callers with one signal to the one process the kernel lets you interrupt.

8 levels, a step-by-step codelab, and a test suite where every tempting wrong move must lose (98 of 98 checks passed in results/test-run.txt).

Code, codelab and results: https://github.com/saurabh4269/nobody-has-to-die

How this film was made (so you know what you are looking at):
- All game footage is real output of the game on QNX 8.0 running in QEMU x86_64 on a laptop, not on a board: the Critter Garden view replaying the live frames the game streamed during two recorded runs, and the serial console of the same run, restyled in the garden's fonts and colours (its text is unchanged).
- The commands in those runs were typed by a script at human pace, not by a person. The film joins two runs (The Undying and Gridlock), trims and jump-cuts them, holds some frames under lines, and plays one run backwards for the opening rewind. The level montage uses the game's saved scenes from the same recordings.
- The game's units (driver, relay, planner, beacon...) are small simulated programs. They drive no hardware.
- The narration voice is synthesized (ElevenLabs text-to-speech, lightly sped up). The music and all sound effects, including the applause and audience reactions, are generated and original.
- The critter art was made with image generation (GPT-6.2 Astra); the meadow and raincloud with FLUX.2-pro.
- "Big red button" is a figure of speech: the kill was a typed kill -9.
```

**Tags:** QNX, QNX 8.0, puzzle game, operating systems, processes, kill -9, signals, message passing, microkernel, hackathon, codelab

**Chapters** (optional):
```
0:00 Hit the button
0:10 The Undying
0:35 Gridlock
0:49 One more thing
1:10 Second try
1:31 Every level
1:45 Nobody Has To Die
```

## Devpost

- **Project name:** Nobody Has To Die
- **Tagline (≤ 200 chars):** A puzzle game where every piece is a real QNX 8.0 process, and kill -9 is never the answer.
- **Video link:** the YouTube URL of this film.
- **Thumbnail / image gallery:** `shared/branding/nobody-has-to-die/thumb-3x2.png` first, then `ui/v2/screenshots/gridlock-blocked.png`
  and `ui/v2/screenshots/gridlock-won.png` (real garden frames).
- **Built with:** QNX 8.0 SDP, QEMU, C, Python, shell, HTML/CSS/JS (Critter Garden), Remotion (film), ElevenLabs (film voice, music, effects).
- **Try it out:** https://github.com/saurabh4269/nobody-has-to-die
- **Other sections:** copy from `WRITEUP.md` (Inspiration, What it does, How we built it, Challenges, Accomplishments,
  What we learned, What's next, disclosures).
- **One-line film disclosure for the Devpost text:** "Film narration is a synthesized voice; music and effects are generated. All game footage is real output recorded from QNX 8.0 in QEMU."

## Before publishing (not done here; outside film/v2)

- `WRITEUP.md` still describes the old film (line 10 points at `film/kill9-film_v2.mp4`; line 141 says the voice is
  `gpt-4o-mini-tts` and there is no music). Point it at `film/v2/nobody-has-to-die.mp4` and replace those lines with the
  disclosures above.
- `film/UPLOAD.md` (the older checklist) names the old film too.
