# Nobody Has To Die

A puzzle game where every piece on the board is a real QNX process, and every level is won by
understanding a real QNX 8.0 mechanism instead of killing harder. It boots straight into a QNX 8.0
shell in QEMU on any laptop. You play with real tools (`pidin`, `kill`, `slay`, `slmctl`, `on`,
`slog2info`) and the game's `k9` command, which sets levels up, draws the map and checks whether
you won by reading live system state (never what you typed).

It ships with a step-by-step codelab (`codelab/`) that teaches the same mechanisms through the levels. The project write-up is [`WRITEUP.md`](WRITEUP.md).

| Gridlock, blocked: each caller waits on the next | Won: one `SIGUSR1` to planner, nobody hurt |
|---|---|
| ![Critter Garden, level 3: ui, router, planner and relay wait on tin-can strings for driver, who juggles letters](ui/v2/screenshots/gridlock-blocked.png) | ![Critter Garden, level 3 won: ui holds its answer, planner wears a SIGUSR1 sticker](ui/v2/screenshots/gridlock-won.png) |

*The Critter Garden live view, replaying real game state recorded from QEMU. Each creature is a QNX process.*

**The twist:** nobody has to die. `kill -9` is never the answer. QNX is built to outlive the
kill. You win by finding out who owns a process and who is waiting on whom.

| # | Level | QNX idea |
|---|---|---|
| 1 | The Undying | `slm` supervision: the process you kill keeps coming back |
| 2 | Domino | `slm` dependencies: predict which units restart with which |
| 3 | Gridlock | Send/Receive/Reply blocking, signals and `_NTO_CHF_UNBLOCK` |
| 4 | Borrowed Crown | priority inheritance through message passing |
| 5 | Two Owners | resource managers own the pathname space |
| 6 | Fire and Forget | pulses: notify without waiting |
| 7 | No Ability | procmgr abilities: give a non-root process exactly one privilege |
| 8 | Untrusted | pathtrust: the kernel refuses to run code from untrusted filesystems |

Design notes for every level (wrong moves, win checks): [`docs/levels.md`](docs/levels.md).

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

## What you need

- **QNX SDP 8.0.0** (free non-commercial licence from QNX Everywhere), installed on Linux or Windows.
  Toolchain: `qcc` (gcc 12.2 based) and `mkifs` from the SDP.
- **QEMU** (`qemu-system-x86_64`) to run the game image. Tested target: QEMU x86_64.
- Raspberry Pi 5 (aarch64le): the game binaries build for it (`make pi5`). It has not been run on a
  Pi yet; [HARDWARE-BRINGUP.md](HARDWARE-BRINGUP.md) has the steps, on a stock QNX image or as a game image.

## Build

With the SDP environment sourced (`source ~/qnx800/qnxsdp-env.sh`):

```sh
make            # builds src/ for x86_64 and the bootable image build/kill9.ifs
make pi5        # builds the binaries for aarch64le (Raspberry Pi 5)
```

The SDP host tools run on Linux and Windows. On a Mac, run the same `make` inside a Linux container
or VM that has the SDP installed (that is how this release was built).

## Run

```sh
qemu-system-x86_64 -cpu max -m 1024 -smp 2 -nographic -no-reboot -kernel build/kill9.ifs
```

You land at a `k9:/tmp#` prompt. Type `k9 levels`, then `k9 start 1`. Quit QEMU with `Ctrl-a x`.
`k9 map` draws the board (one box per process, its state, and arrows for "waiting on"); `k9 hint`
helps when you are stuck.

Level 1 in one move: `kill -9` the beacon, and the supervisor brings it straight back. This is from
[`results/readme-run.txt`](results/readme-run.txt); your pids will differ.

```text
k9:/tmp# kill -9 $(cat /tmp/k9/run/beacon.pid)
k9:/tmp# k9 map

  kill -9  |  LEVEL 1  The Undying   [slm supervision and respawn]
  GOAL: Make beacon stop for good, without killing its supervisor.   [ NOT YET ]
--------------------------------------------------------------------------
  +- slm ----------+    +- beacon -------+
  | RECEIVE        |    | RECEIVE        |
  | pid 45066      |    | pid 73737      |
  | pri 30         |    | gen 2  pri 10  |
  +----------------+    +----------------+
  slm supervises: beacon
```

Same slm, a new beacon pid, generation 2. Making it stop for good is the puzzle.

![k9 map in the QNX serial console, level 3: one box per process with its kernel state, arrows for "waiting on"](ui/screenshots/7-console-board-gridlock.png)

### Live view (optional)

The image also streams the board on its second serial port. A small host-side page
draws it as Photon-style windows. Each window leads with a plain word (WAITING, IDLE, BUSY...) over
the real kernel state, yellow cables show who is waiting on whom, the level's clues hang under the
windows they describe, and a message box pops up on WON or LOST:

```sh
qemu-system-x86_64 -cpu max -m 1024 -smp 2 -nographic -no-reboot -kernel build/kill9.ifs \
    -serial mon:stdio -serial tcp:127.0.0.1:5590,server=on,wait=off
python3 tools/k9view/k9view.py          # in another terminal, then open http://127.0.0.1:5591/
```

Level 3 (Gridlock) in the live view: a blocked message chain, the tempting `kill -9` (LOST), and one
`SIGUSR1` to the right process (WON). All frames are real game state recorded from QEMU runs;
more in [`ui/screenshots/`](ui/screenshots/)
(re-shoot them headless with `uv run tools/k9view/capture.py`).

| Blocked chain | `kill -9` the driver | One SIGUSR1 to planner |
|---|---|---|
| ![](ui/screenshots/2-gridlock-blocked-chain.png) | ![](ui/screenshots/3-gridlock-lost-after-kill9.png) | ![](ui/screenshots/4-gridlock-won-one-sigusr1.png) |

**Critter Garden** ([`ui/v2/`](ui/v2/), the pictures at the top) draws the same frames as a picture-book
garden: each process is a named creature, a tin-can string means "waiting on", the caretaker in the
rescue ring is slm, and a sticker shows what you did to a creature (`SIGUSR1`, or "killed"). Live:
`python3 ui/v2/serve.py` (instead of `k9view.py`, same ports). Offline: open `ui/v2/index.html` and
pick a scene. [`ui/v2/CAPTURE.md`](ui/v2/CAPTURE.md) has all 20 scenes and how to re-shoot them.

To replay a recorded take without QEMU: `python3 tools/k9view/k9view.py --replay ui/takes/B-gridlock.k9t`
(add `--at SECONDS` to freeze on one moment). `ui/takes/` holds four recorded takes; the screenshots and
the film use them.

**Second look: Critter Colony.** The same live view also comes in a playful theme at
`http://127.0.0.1:5591/fun`. Each process is a little critter whose pose shows its state (on the phone
while WAITING, juggling envelopes while BUSY, knocked flat when DOWN), "waiting on" is a tin-can
telephone string, and slm is the lifeguard (a 🛟 on a card means slm looks after it). It reads the same
game state and uses the same plain words, with as little text as possible: each card shows a name, a
state and one short line (hover a card for its pid, priority and kernel state), the side shows a few big
counters, commands stay in the console, and a critter says what just happened to it ("back again!",
"⚡ SIGUSR1", "got it!"). The Photon page above stays the default; each page links to the other. The critter art was made with
GPT-6.2 Astra image generation (prompts in [`tools/k9view/fun/img/PROMPTS.md`](tools/k9view/fun/img/PROMPTS.md)).

| Blocked chain | `kill -9` the driver | One SIGUSR1 to planner |
|---|---|---|
| ![](ui/screenshots/fun/2-gridlock-blocked-chain.png) | ![](ui/screenshots/fun/3-gridlock-lost-after-kill9.png) | ![](ui/screenshots/fun/4-gridlock-won-one-sigusr1.png) |

## Codelab

[`codelab/kill9-process-puzzles/kill9-process-puzzles.md`](codelab/kill9-process-puzzles/kill9-process-puzzles.md)
is the tutorial in Google's claat format (the format of the official QNX codelabs). It walks through
all eight levels: build and boot, then for each level the problem, the tempting wrong move, the QNX
mechanism behind it, the fix, and the check. Read it on GitHub, or render it with
`claat export codelab/kill9-process-puzzles/kill9-process-puzzles.md`.

Every expected-output block in it is real console output: `tests/capture_codelab.py` boots the image and
types the codelab's commands, and `tools/build_codelab.py` fills the source
(`codelab/kill9-process-puzzles.src.md`) from those transcripts. It fails if a step has no captured output.

## Test

```sh
python3 tests/test_levels.py build/kill9.ifs
```

Boots the image in QEMU and plays every level at the serial console like a player would: the
tempting wrong moves first (each must *not* win), then the winning moves (each must win).
Last run: 98/98 checks passed, 63 across the 8 levels and 35 edge cases (bad input, kill storms, slm's
restart budget). The output is in [`results/test-run.txt`](results/test-run.txt); [`results/`](results/) has
the other runs.

## How it works

- `src/k9.c`, `src/levels.c`: the `k9` command and the level definitions. Checks read `/proc` through
  `devctl()` (`DCMD_PROC_INFO`, `DCMD_PROC_TIDSTATUS`: the data `pidin` shows), slm's own view
  (`slmctl`), and facts units record about themselves (generation counters, the priority the kernel
  ran them at, the replies they got).
- `src/k9u.c`: one unit binary with many roles (beacon, link, client, vault, thermod resource manager,
  display, sensor, alarm, logger, porter, loader, plugin, intruder), installed under each unit's name so `pidin` shows the name.
- `image/kill9.build`: the QNX 8.0 boot image (mkifs buildfile). procnto runs with `-qt` (pathtrust:
  only the image filesystem is trusted); `/tmp` is a qnx6 RAM disk.
- `tools/k9view/`: the optional live view (Python stdlib server + one HTML page; `fun/` holds the Critter Colony theme and its AI-made art).
- `tests/film_takes.py` records the takes in `ui/takes/` (console as asciinema, plus the live-view frames
  of the same boot). The film's source (script, Remotion project, audit, captions) is in `film/v2/`.
- Only game-owned processes are ever signalled: the units recorded in `/tmp/k9/run` and the game's own
  `slm` instance.

The game shows process states, priorities and counts. It never measures or reports QNX timing or
performance.

## Licence

MIT, see [LICENSE](LICENSE).

Third-party assets (their licence files sit next to them):
- Fonts in Critter Garden: IBM Plex Mono and Nunito, both SIL Open Font License 1.1
  ([`ui/v2/assets/fonts/`](ui/v2/assets/fonts/)).
- Icons in Critter Garden: [Lucide](https://lucide.dev) (lucide-static 0.468.0), ISC licence
  ([`ui/v2/assets/icons/lucide-static-LICENSE.txt`](ui/v2/assets/icons/lucide-static-LICENSE.txt)).
- Generated pictures: the critters were made with GPT-6.2 Astra image generation (prompts in
  [`tools/k9view/fun/img/PROMPTS.md`](tools/k9view/fun/img/PROMPTS.md)); the Garden's meadow and raincloud
  with FLUX.2-pro on Azure AI Foundry (prompts in [`ui/v2/assets/art/`](ui/v2/assets/art/)).
