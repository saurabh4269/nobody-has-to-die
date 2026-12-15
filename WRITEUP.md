# Nobody Has To Die: write-up (Devpost submission)

Fields follow the Devpost project form. Placeholders in `<angle brackets>` are filled at submission time.
Nothing here quotes QNX timing or performance (licence rule); the only number about QNX itself is the
pass count of our own tests.

- **Name:** Nobody Has To Die
- **Tagline:** A puzzle game where every piece is a real QNX 8.0 process, and `kill -9` is never the answer.
- **Repo:** https://github.com/saurabh4269/nobody-has-to-die (MIT)
- **Video:** `<YouTube URL>` (1:51; how it was made: `film/v2/`, upload text in `film/v2/UPLOAD.md`)
- **Prize tracks to tick:** Best Codelab bonus; Community Choice. Category: `<coordinator's pick; Developer Tooling fits>`.

## Inspiration

Every QNX introduction says the same three things: drivers are just processes, they talk by passing
messages, and when one dies something brings it back. You nod, and you forget it, because a slide never
pushes back. We wanted a place where those sentences push back: where you type `kill -9` at a process,
watch it come back with a new PID, and have to find out why.

## What it does

Nobody Has To Die boots straight into a QNX 8.0 shell in QEMU. Each of its eight levels is a small set of
game-owned processes in trouble. You play with the real tools (`pidin`, `slmctl`, `slay`, `kill`,
`on`, `slog2info`) and the game's `k9` command, which sets up a level, draws the board, gives hints,
and checks whether you won.

| # | Level | The tempting move | What actually wins | QNX idea |
|---|---|---|---|---|
| 1 | The Undying | `kill -9` the beacon (it respawns) | `slmctl "stop beacon"` | slm supervision |
| 2 | Domino | restart without predicting, or restart the wrong unit | predict exactly which units slm restarts | slm dependencies |
| 3 | Gridlock | `kill -9` the stuck driver (a casualty) | one `SIGUSR1` to the one client whose server channel lets it be interrupted | Send/Receive/Reply, `_NTO_CHF_UNBLOCK` |
| 4 | Borrowed Crown | raise the vault's own priority | send the request at the right priority (`on -p`) | priority inheritance |
| 5 | Two Owners | kill the wedged driver first (an outage) | start the second driver, then retire the first | resource managers, pathname space |
| 6 | Fire and Forget | kill the slow logger | switch the alarm to pulses | pulses |
| 7 | No Ability | run it as root | `on -u 100:100 -A nonroot,allow,io` | procmgr abilities |
| 8 | Untrusted | delete the planted file (it comes back) | relaunch the loader with `untrusted_exec` denied | pathtrust |

`k9 check` never looks at what you typed. It reads live state: process existence and thread states from
`/proc` (the data `pidin` shows), what slm itself reports, and facts the processes record about
themselves (their generation, the priority the kernel ran them at, the reply they got). Wrong moves
lose for real reasons: a casualty, an outage, a privilege you didn't need.

An optional live view streams the board over a second serial port to a browser page in a retro
Photon style: each process is a window that leads with a plain word (WAITING, IDLE, BUSY) over the
real kernel state, "waiting on" is a yellow cable, the level's clues sit on the windows they describe,
a killed window collapses, a restarted one pops back, and a message box announces WON or LOST.
A second, playful theme of the same page ("Critter Colony", at `/fun`) turns each process into a
little critter whose pose shows its state, with tin-can telephone strings for "waiting on".
**Critter Garden** (`ui/v2/`) draws the same frames as a picture-book meadow: each process is a named
creature, slm is the caretaker in a rescue ring, and a sticker marks what the player did to a creature
(a `SIGUSR1`, or "killed").

The **codelab** (claat format, like the official QNX codelabs) walks through all eight levels:
the problem, the tempting move, the mechanism, the fix and the check. Every expected-output block in it
is real console output captured from the game by a script, so the tutorial can't drift from the code.

## What is real and what is simulated

Real, on QNX 8.0 in QEMU x86_64:
- **The kernel and system services:** the QNX microkernel (procnto), the `slm` supervisor, and the
  message passing, signals, pulses, priority inheritance, resource-manager pathname space, abilities and
  pathtrust behaviour that the levels are about.
- **The state the checker reads:** `/proc`, `pidin`, `slmctl` and `slog2info`.

Simulated (game stand-ins):
- **The units are small game programs, all one binary (`k9u`) under different names.** These include
  `driver`, `sensor`, `vault`, `thermod`, `display`, `alarm` and `logger`. They talk to no hardware.
- **`thermod`'s temperature readings are made up by the game** (`src/k9u.c`): "STALE 19.0C" from v1, and a
  counter-driven "FRESH 21.xC" from v2. No sensor is read.
- **Some delays are scripted**, for example the logger's "slow disk" write and the driver that never replies.
  They are there to create the situation each level is about.

## How we built it

- **Game:** C, built with `qcc` from QNX SDP 8.0 (gcc 12.2 based) for x86_64, and for aarch64le
  (Raspberry Pi 5) with `make pi5`. One `k9` command and one unit binary that takes many roles
  (a resource manager, a message-passing chain, a pulse receiver, a plugin loader and more),
  installed under each unit's name so `pidin` shows the name.
- **Image:** a mkifs buildfile that boots QNX 8.0 to a ksh prompt, with a qnx6 RAM disk for the lab
  files and procnto `-qt` so pathtrust is on.
- **Tests:** `tests/test_levels.py` boots the image in QEMU once per level and plays it at the serial
  console like a player: the tempting wrong moves first (each must not win), then the winning moves
  (each must win). Current result: 98 of 98 checks pass, 63 across the 8 levels and 35 edge cases (`results/test-run.txt`).
- **Codelab pipeline:** `tests/capture_codelab.py` types every codelab command into a fresh boot;
  `tools/build_codelab.py` fills the tutorial from those transcripts and fails on any missing step.
- **Live view:** `k9 stream` writes JSON frames to the second serial port; a Python stdlib server and
  one HTML page draw them. Recorded takes (console + live view of the same boot) replay without QEMU.

## Challenges we ran into

The kernel taught us as much as the levels teach players. Each of these changed a level's design.

- **Priority inheritance is reported, and it lingers.** While a server handles a message, `/proc`
  reports the borrowed priority as its real priority, and the server keeps it after `MsgReply()` until
  its next message. Raising the server itself doesn't help either: a low-priority request is still
  handled at the client's priority. Level 4 now checks the priority the vault actually ran at and the
  sender's priority, instead of forbidding moves.
- **A supervisor's "stopped" and "gave up" look the same.** `slmctl` shows a stopped component and one
  that slm gave up on identically, so a player could "win" level 1 by exhausting slm's restart budget with
  `kill -9` spam. The game's slm gets a generous restart budget, and the win also needs evidence that the
  last beacon exited on slm's SIGTERM.
- **`/dev/shmem` has no directories**, so the lab lives on a qnx6 RAM disk.
- **Security policies compile on the host**, not on the target, so a player can't rewrite a secpol
  policy inside the game. Level 7 teaches procmgr abilities with `on -A` instead, which a player can
  change at the prompt.
- **One QEMU at a time.** Our team shared one machine's emulator lock, so the test suite boots once per
  level and stays short.

Where these come from: the secpol point has its doc reference in `docs/research-qnx-mechanisms.md`. The
other three (the lingering inherited priority, slm's identical "stopped" and "gave up", `/dev/shmem`) we
found by experiment in QEMU. `docs/findings.md` has the commands and the output, so you can repeat them.

## Accomplishments that we're proud of

- A game where `kill -9` is never the answer, and the checker proves it: every level's tempting move is
  an automated test that must not win.
- A codelab whose expected output is generated from the real system, never hand-typed.
- It runs on a laptop: QEMU x86_64, no board needed.

## What we learned

How QNX's pieces push back when you poke them: who restarts a process, who is waiting on whom, which
waits can be interrupted, whose priority a server borrows, who owns a path, and which code the kernel
refuses to run.

## What's next

- Run it on a Raspberry Pi 5: the binaries already build for aarch64le, and HARDWARE-BRINGUP.md has the
  steps (not yet run on a board).
- More levels: adaptive partitioning, mqueue, a crash-and-core-dump level with `dumper`.
- Publish the codelab to the QNX codelabs collection.

## Built with

C, QNX SDP 8.0 (qcc, mkifs), QNX Neutrino 8.0 (procnto, slm, slmctl, pidin, slog2), QEMU, Python,
claat-format Markdown, HTML/CSS.

## Disclosures

- Video:
  - The narration is AI text-to-speech (ElevenLabs `eleven_v3`, lightly sped up). The music and all sound
    effects, including the applause, are generated (ElevenLabs music and sound-effects; prompts in
    `film/v2/audio/`).
  - All game footage is real output of the game on QNX 8.0 in QEMU x86_64: the Critter Garden replaying
    the frames the game streamed during two recorded runs, and the serial console of the same run,
    restyled in the garden's fonts and colours (its text is unchanged).
  - Commands in those runs were typed by a script at human pace. The film joins the two runs (The
    Undying and Gridlock), trims and jump-cuts them, holds some frames under lines, and plays one run
    backwards for the opening rewind.
  - The units (driver, relay, planner, beacon...) are simulated game stand-ins that drive no hardware.
  - Full audit: `film/v2/AUDIT.md`.
- **Upload description:** `film/v2/UPLOAD.md` (title, description with these disclosures, tags).
- AI coding assistants helped write the code, tests and docs.
- The Critter Colony theme's pictures were made with GPT-6.2 Astra image generation; the prompts are in `tools/k9view/fun/img/PROMPTS.md`. Critter Garden (`ui/v2/`) reuses those creatures; its meadow and raincloud were made with FLUX.2-pro on Azure AI Foundry (prompts in `ui/v2/assets/art/`). The Photon theme and the console use no generated images.
