# Story brief: Nobody Has To Die (film v2)

Project in one line (checked against README.md, WRITEUP.md, docs/levels.md, src/levels.c): a puzzle game that boots
into a QNX 8.0 shell in QEMU, where every piece on the board is a real QNX process, each level's tempting
`kill -9` loses, and you win by understanding who supervises a process and who is waiting on whom. The
Critter Garden (`ui/v2/`) draws the live game state as a picture-book meadow of creatures.

The older film (`film/kill9-film_v2.mp4`, 2:18) explained levels over split-screen console. The user found the
earlier films too dry. This one is a game show: the viewer is the contestant, the host is having the time of
her life, and the product is on screen the whole time.

## The six answers

1. **Whose moment?** You, the contestant. Any developer at 2 a.m. with something frozen in front of them and a finger
   already on force-quit, because force-quit is the one move every computer has taught them. The host talks
   straight to you ("Okay, contestant…").
2. **Why do today's options fail them?** Two blind spots, said in one breath. The reflex is wrong on QNX: the system
   is built to bring a killed process back, so killing harder just gives it another life. And the way people
   learn this is a slide ("drivers are just processes; something brings them back"). You nod and forget,
   because a slide never pushes back.
3. **The one reframing insight:** *"The one who looks broken is almost never the one you fix. Follow the string."*
   (In Gridlock the sweating, juggling driver is the obvious target; the answer is one gentle signal to the quiet
   planner in the middle, the only caller whose wait the kernel is allowed to interrupt.)
4. **What makes it real?**
   - The garden and the console are replays of real recorded QEMU sessions (`ui/takes/A-undying.*`, `ui/takes/B-gridlock.*`).
   - The game's own verdict, typed by the game itself when you kill the driver: **"casualty: driver is dead or was
     restarted. Nobody had to die here."** (`src/levels.c:272`, recorded in `ui/takes/B-gridlock.cast`). The title of the
     film comes from the product's own mouth.
   - The beacon really comes back for a fourth life (gen 4, "it was started 4 times").
   - The test suite: 86/86 checks passed, across 8 levels plus edge cases (`tests/last-run.txt:98`). Every level's tempting move is a test that must not win.
5. **The one strong example, start to finish:** Gridlock.
   - The cold open shows the kill (LOST) and the win (WON) as outcomes only.
   - The middle shows why. Five friends on tin-can phones; the sweaty driver at the end never answers.
   - The tempting kill: the console says "Nobody had to die here."
   - Back to the chain: one `SIGUSR1` to planner. Planner gives up its call to relay ("could not reach relay"),
     the reply ripples back to ui, and ui opens its envelope.
   - The game's check: all five units alive, none restarted; exactly one SIGUSR1; RESULT: WIN.
6. **How does the person end?** The contestant's reflex is gone. Closing line: *"So next time something freezes on you at
   2 a.m.? You won't reach for the hammer. You'll follow the string."* Then the name, and a host sign-off.

## The twist (and where it lands)

**These cute critters aren't drawings of processes. They ARE processes, on a real QNX kernel, and when the driver
flopped in the cold open a real process died. The game wrote you a note about it.**
- Held back until **0:53.5–1:12** of 1:56.5 (the middle third is 0:39–1:18).
- Nothing before it shows a console or says "process", "kernel" or "QNX". The first 53 s are all picture book.
- The garden "peels" like a sticker to show the console underneath: `pidin` lists the same five names in the same
  chain, then `kill -9` and **"Nobody had to die here."** The host reads it aloud: "Rude. Fair, but rude."
- The title is not a spoiler. "Nobody Has To Die" reads as a cute game-show slogan until the console makes it literal.

## Choices (with one reason each)

- **Hook shape:** a provocation in a game-show frame. The project is a toy about a destructive reflex, so the host
  goads you into the destructive move and the game punishes it within 5 s. The twist is held mid-film.
- **Cold open (0–10 s), improved from VIDEO-PLAN:**
  - The driver flops ("Down", killed sticker), the raincloud verdict lands LOST!, and the host gasps.
  - "Rewind!": the real frames run backwards with a tape-scrub.
  - Then "…or, here's what you could win": one SIGUSR1 sticker, the envelope, confetti, WON!
  - The game-show "what you could win" beat turns the plan's rewind into a promise the film then pays off.
- **Register and music:** bright, cheeky, warm. An original game-show bed (brass stabs, bongos, xylophone runs, studio
  applause) that cuts to near-silence for the whispered twist, sits under a soft ticking clock for the console, and
  comes back full at the win.
- **Voice:** female, American, mid-30s, a big warm brassy game-show host with comic timing. Why:
  - The product is a picture-book game whose whole joke is "the obvious move loses". A host who goads you, then
    gasps, then reads the kernel's judgement out loud is the most fun way to land that.
  - It is distinct from the other four films (gravelly arcade man, deadpan British inspector, late-night radio man, soft dad).
- **Narration share:** the host talks over about 75% of it. The product's own text carries three moments:
  - the garden's verdict lines ("One friend went down.", "One signal got a reply. Everyone made it.");
  - the console's "Nobody had to die here.";
  - the check lines at the win.
  The host reads the console line; she doesn't paraphrase it.
- **Tech in the story?** Yes, but only at the twist, because "these are real processes on a real kernel" *is* the
  surprise. The pieces we name: the caretaker (slm) and "the kernel's allowed to cut planner's call" (SIGUSR1 vs
  `_NTO_CHF_UNBLOCK`, in plain words). No feature list, no tool names in the VO.
- **Nearest reference:** the Aevy short for the shape (inside the moment → one insight → the product in that moment →
  the person's choice), with the energy turned up for a toy. Borrow: one insight said twice (once as a promise, once as
  the closing line), and end on the person's choice.
- **Real-world footage needed:** none. Everything is the real garden and console replays.
- **Length target:** 1:56.5 (SCRIPT.md has the shot timings). Seven beats plus a twist need just under two minutes at a game-show pace. Under 120 s keeps the montage and
  the sign-off without cutting the full Gridlock example. If it must shrink, cut S07's slide joke and S18's montage to four scenes (about −6 s).

## Beats → shots

| # | Beat | Line (spoken or caption) | Picture (real frame / recording to capture) | Sound |
|---|------|--------------------------|---------------------------------------------|-------|
| 1 | Cold open: LOST | "Okay, contestant. Big red button. Hit it! … Ohh. Oh no." | Garden, Gridlock replay B 16.5→22.0 s: driver flops Down, killed sticker, raincloud LOST! | drumroll, bonk, wah-wah, rain |
| 2 | Rewind | "Rewind!" | Same take B 22→3 s, reversed fast | tape rewind |
| 3 | What you could win | "Or… here's what you could win. [excited] Everybody lives!" | Garden B 43.8→47.1 s: SIGUSR1 sticker on planner, ui opens envelope, WON! confetti | zap, confetti pop, applause |
| 4 | Title | "Welcome to… Nobody Has To Die!" | WON frame held, title slaps on in the garden's #goal style | sting |
| 5 | The moment | "Something freezes. What do you do? You force-quit it." | Garden, The Undying replay A 3→7 s: caretaker and beacon | bed |
| 6 | The reflex fails | "Kill it! … It's back." ×3, "fourth life" | Garden A 6.5→16.5 s, jump-cut on each respawn pop | boing ×3, audience laugh |
| 7 | Why | "That's the caretaker… Bet you read that on a slide once. And forgot." | Garden A ~20 s, beacon with restart mark | bed |
| 8 | Ask, don't kill | "You don't out-kill the lifeguard. You ask him." | Garden A 35.3→42.9 s: beacon stops cleanly, WON! | applause |
| 9 | Round two | "Gridlock! Five friends on tin-can phones…" | Garden B 3.5→10.5 s: four waiting, driver juggling | bongos |
| 10 | Insight | "The one who looks broken is almost never the one you fix. Follow the string." | Garden B ~8 s, planner picked, its strings lit | bed thins |
| 11 | Twist in | "[whispers] Oh, one more thing. These aren't drawings." | Garden peels away like a sticker | music cuts, paper rip |
| 12 | Twist | "Every critter is a real process…" | Console B 6.0→9.0 s: `pidin` lists driver, relay, planner, router, ui; REPLY chain | ticking clock |
| 13 | The note | "A real process died… 'Nobody had to die here.' Rude. Fair, but rude." | Console B 16.3→21.4 s: `kill -9`, `k9 check`, casualty line, RESULT: LOST | audience "ooh" |
| 14 | Second try | "Second try. No hammer…" | Garden B 37→44 s: chain restored | bed returns |
| 15 | The tap | "One tap on the shoulder. To Planner." | Console B 41.4→43.4 s: `kill -USR1 … planner.pid` | key clicks, zap |
| 16 | Payoff | "Planner hangs up… Ui gets its answer!" | Garden B 43.8→50.8 s: sticker, envelope, WON! | confetti, applause |
| 17 | Proof of the win | "Five friends. Five alive. One signal. Nobody had to die." | Console B 46.3→48 s: check lines, RESULT: WIN | ding |
| 18 | Proof at scale | "Every tempting wrong move is a test that can't win. Eight levels. Eighty-six checks. Eighty-six passes." | Montage of six WON scenes (Domino, Crown, Owners, Pulses, Ability, Untrusted) | ding per level |
| 19 | The person ends | "Next time something freezes at 2 a.m.… you'll follow the string." | Gridlock WON held, slow push-in on ui with its envelope | bed softens |
| 20 | Name | "Nobody Has To Die. Boots on your laptop. Bring snacks." | End card in the garden's book frame | sting, applause |

## Disclosures (go in the upload text and AUDIT.md, never in the film)

- **AI voice / music:**
  - The host is an ElevenLabs `eleven_v3` voice.
  - Music and SFX are generated with ElevenLabs (original), including the studio applause and the audience laugh.
- **Scripted input, speed-ups, joined takes:**
  - Commands in the recorded takes were typed by a script at human pace (`tests/film_takes.py`).
  - Two separate QEMU boots are used: take A (Undying) and take B (Gridlock).
  - Shots are trimmed and jump-cut. The rewind runs take B backwards at about 15×.
  - Some frames are held under lines.
  - Console key-click sounds are added foley.
- **Staged or dramatised scenes:** the "big red button" is the host's figure of speech. The kill was a typed `kill -9` in the console.
- **Sample or made-up data:**
  - The units (driver, relay, planner, router, ui, beacon…) are small game programs (`k9u`) under different names. They drive no hardware.
  - Everything runs on QNX 8.0 in QEMU x86_64, not on a board.

## Stranger test (fill after the cut)

- Problem felt within ~10 s?
- One repeatable line? (target: "Follow the string.")
- One example seen through to the payoff? (Gridlock, kill → note → signal → WIN)
- Twist still a surprise? (no console, "process" or "kernel" before 0:53)
- Not yet listened to by a human:
