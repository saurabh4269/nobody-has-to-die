# kill -9 on a Raspberry Pi 5: bring-up steps

The game and its tests run and pass on QNX 8.0 in QEMU x86_64 (`results/test-run.txt`). It has **not** been run on a Pi 5 yet.
- The aarch64le binaries build: `make pi5`.
- Every step below that depends on the board is marked *(check on board)*.
- Each step ends in a **PASS** line. Stop at the first failure and read its note.

The game needs no extra hardware. A Pi 5, an SD card, power and a network or console connection are enough.

## First 10 minutes

The shortest path to "level 1 works on the Pi". The details for each line are in Route A below.

1. **Boot** the QNX 8.0 Quick Start Target Image (step 1).
   **PASS:** a shell on the Pi, and `ssh` to it from the host works.
2. **Check the board** with the four commands of step 2.
   **PASS:** no tool prints `MISSING`, `/tmp writable` is printed, and you noted the pathtrust value.
3. **Build** on the host: `rm -rf build/aarch64le && make pi5 K9_BIN=/data/k9/bin K9_SHARE=/data/k9/share` (step 3).
   **PASS:** no warnings, and `grep -c /data/k9/bin build/aarch64le/k9` is not 0.
4. **Deploy** with step 4's `scp` lines and the link loop.
   **PASS:** `ls /data/k9/bin` lists `k9`, `k9u`, the 22 unit links, `slm` and `slmctl`.
5. **Play level 1** on the Pi, as root: `export PATH=/data/k9/bin:$PATH; k9 start 1`, then `slmctl "stop beacon"; k9 check`.
   **PASS:** `k9 check` ends in `RESULT: WIN`. If so, go on to the other levels (step 5).

## What is different from the QEMU image

The QEMU image (`image/kill9.build`) is built for the game. A stock Pi 5 image is not, so three things change:

| In our QEMU image | On a stock Pi 5 Quick Start Target Image (QSTI) |
|---|---|
| Game binaries and unit links live in the boot image, `/proc/boot` | They go on the writable filesystem, e.g. `/data/k9/bin` *(path: check on board)* |
| Level assets live in `/usr/share/k9` | `/data/k9/share`. Each level's `slm.xml` names `/proc/boot/<unit>`, so the paths must be rewritten (step 4) |
| procnto runs with `-qt` (pathtrust): only the boot image is trusted | Unknown whether the QSTI turns pathtrust on *(check on board, step 2)* |

What pathtrust means for each level:
- **Levels 1–6** don't depend on pathtrust.
- **Level 7** relaunches `porter` as uid 100. If pathtrust is on and the binary sits in an untrusted directory, a non-root process can't execute it, and the level can't be won from `/data`.
- **Level 8** is about pathtrust itself. It needs pathtrust on, and the game's binaries in a *trusted* filesystem, while `/tmp` stays untrusted. On a stock QSTI that means route B below.

## Route A: the stock QSTI (levels 1–6 for sure, 7–8 depending on step 2)

### 0. Parts
- Raspberry Pi 5 with its official USB-C supply.
- microSD card, 16 GB or more.
- A network connection (Ethernet is simplest), or HDMI plus a USB keyboard.

### 1. Flash and boot
1. Download the QNX 8.0 Quick Start Target Image for Raspberry Pi 5 from QNX Everywhere, and write it to the card as its guide says.
2. Boot and log in with the user the QSTI guide names *(check on board)*. Note the IP address: `ifconfig`.

**PASS:** you have a shell on the Pi and can `ssh` to it from the host.

### 2. Board checks

```sh
uname -a                                                    # QNX ... aarch64le
for t in slm slmctl pidin slay on slog2info ksh sed grep tail; do printf '%s: ' $t; which $t || echo MISSING; done
touch /tmp/k9-probe && rm /tmp/k9-probe && echo "/tmp writable"
cat /proc/config | tr ' ' '\n' | grep pathtrust            # pathtrust:1 = on, :0 or nothing = off
```

**PASS:** every tool is found, `/tmp` is writable, and you have noted the pathtrust value.
*If a tool is missing:* the game calls `slm`, `slmctl`, `pidin`, `slay`, `on` and `slog2info` directly. Copy the missing ones from the SDP's `$QNX_TARGET/aarch64le` tree to the Pi, into the same directory as the game binaries.

### 3. Build on the host

```sh
# from the repository root, inside a QNX SDP 8.0 environment
rm -rf build/aarch64le          # make does not notice changed paths: drop any earlier default build
make pi5 K9_BIN=/data/k9/bin K9_SHARE=/data/k9/share
```

`K9_BIN` and `K9_SHARE` are compiled into the game (`src/k9.h`); by default they are the QEMU image's paths.

**PASS:** `build/aarch64le/k9` and `build/aarch64le/k9u` exist, the build printed no warnings, and
`grep -c /data/k9/bin build/aarch64le/k9` is not 0. This step has been verified on our host (the binary
carries `/data/k9/bin` and `/data/k9/share`, and no `/proc/boot`).

### 4. Deploy

```sh
PI=<user>@<pi-ip>
ssh $PI 'mkdir -p /data/k9/bin /data/k9/share'
scp build/aarch64le/k9 build/aarch64le/k9u $PI:/data/k9/bin/
scp -r assets/* $PI:/data/k9/share/
ssh $PI
```

On the Pi:

```sh
cd /data/k9/bin
# one link per unit: the unit's role comes from the name it was started under
for u in beacon store cache web report audit ui router planner relay driver vault thermod thermod2 \
         display sensor alarm logger porter loader indexer intruder; do ln -sf k9u $u; done
# the game starts its own slm and asks it questions through slmctl, both from K9_BIN
ln -sf "$(which slm)" slm; ln -sf "$(which slmctl)" slmctl
# the level configs name /proc/boot/<unit>: point them at K9_BIN
sed -i 's#/proc/boot/#/data/k9/bin/#g' /data/k9/share/*/slm.xml
export PATH=/data/k9/bin:$PATH
```

**PASS:** `ls -l /data/k9/bin` lists `k9`, `k9u`, the 22 unit links, `slm` and `slmctl`. Also, `grep -c /data/k9/bin /data/k9/share/*/slm.xml` shows a non-zero count for every level that has an `slm.xml`.

### 5. Play

Run the game as root (`su` or `sudo -i`). It starts its own `slm`, signals its own units, and relaunches them under other uids. Then play exactly as in QEMU:

```sh
k9 levels
k9 start 1
k9 map
```

Every level's winning moves are in `tests/test_levels.py` and in the codelab.

**PASS per level:** after the level's winning moves, `k9 check` ends in `RESULT: WIN`. The level's tempting wrong move must not win.

*If a level fails:*
- `cat /tmp/k9/run/<unit>.log` shows what each unit saw.
- `slog2info | grep slm` shows slm's view.
- Make a note of any difference from QEMU for the write-up.

### 6. The live view (optional)

On the Pi the game streams state to stdout, not to a second serial port. From the host:

```sh
socat TCP-LISTEN:5590,reuseaddr,fork EXEC:"ssh $PI /data/k9/bin/k9 stream -"   # (check on board)
python3 tools/k9view/k9view.py                                                  # then open http://127.0.0.1:5591/
```

**PASS:** the browser shows the running level's windows and the NOT YET / WON bar.

## Route B: a game image for the Pi 5 (all 8 levels, the same as QEMU)

This makes the Pi behave like the QEMU image: the game in the boot image, `procnto -qt`, and `/tmp` on a RAM disk.

1. Install the Raspberry Pi 5 BSP for SDP 8.0 from the QNX Software Center *(check: package name in the Software Center)*. Build its stock image once and boot it, to prove the BSP works.
2. Copy the BSP's buildfile. Keep its startup and driver sections, which are board-specific. Then add the game's parts from `image/kill9.build`:
   - **procnto line:** add `-qt`.
   - **Boot script:** add the lines for `pipe`, `slogger2`, the `/tmp` RAM disk (`devb-ram` + `mkqnx6fs` + `mount -o sync=ignore`) and the console shell.
   - **File list:** add `k9`, `k9u`, the 22 `[type=link] /proc/boot/<unit>=/proc/boot/k9u` lines, the `/usr/share/k9/...` assets and `/etc/profile`.
   - **Tools and libraries:** add the same entries as `kill9.build`, using the aarch64le versions.
3. Build it with `make pi5` (default paths, no `K9_BIN`), then `mkifs` with the new buildfile. Copy the IFS to the SD card's boot partition the way the BSP's guide says.

**PASS:** the Pi boots to the `k9:/tmp#` prompt, and `cat /proc/config | tr ' ' '\n' | grep pathtrust` prints `pathtrust:1`. All 8 levels then pass step 5's checks.

## Not claimed

Until someone has run these steps on a board, nothing in the README or the write-up claims the game runs on a Pi 5. They claim only that it **builds** for aarch64le.
