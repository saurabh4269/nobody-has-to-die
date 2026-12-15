id: kill9-process-puzzles
title: Nobody Has To Die: Learn QNX by Solving Process Puzzles
summary: Play a puzzle game whose pieces are real QNX 8.0 processes. Each level teaches one QNX mechanism (slm supervision, message passing, priority inheritance, resource managers, pulses, abilities, pathtrust) and can only be won by understanding it.
categories: Getting Started, Operating System
tags: intermediate
platforms: QEMU
published: 2026-12-15
featured: false
status: published
authors: Nobody Has To Die team
feedback_link: https://github.com/qnx/codelabs/issues

# Nobody Has To Die: Learn QNX by Solving Process Puzzles

## Overview
Duration: 3:00

Most operating-system tutorials tell you how QNX works. This one makes you *find out*.

**Nobody Has To Die** is a puzzle game that runs inside QNX 8.0. Every piece on the board is a real
process. Each level starts with a problem you'll want to solve the obvious way, usually with
`kill -9`. The obvious way doesn't work. To win you have to look at the running system with real
QNX tools, work out which QNX mechanism is in play, and change the one thing that matters.

The game never trusts what you typed. When you run `k9 check`, it reads the live system state:
process existence and thread states from `/proc` (the same data `pidin` shows), what `slm` itself
reports, and facts the processes recorded about themselves, such as the priority the kernel ran them at.

### What you'll learn

| Level | You'll learn |
|---|---|
| 1. The Undying | how **slm** (System Launch and Monitor) supervises and restarts processes |
| 2. Domino | how slm **dependencies** decide what restarts together (`session` vs `stateless`) |
| 3. Gridlock | **Send/Receive/Reply** blocking, and what `_NTO_CHF_UNBLOCK` does to signals |
| 4. Borrowed Crown | **priority inheritance** through message passing |
| 5. Two Owners | how **resource managers** own a piece of the pathname space |
| 6. Fire and Forget | **pulses**: notifying without waiting |
| 7. No Ability | **procmgr abilities**: giving a non-root process exactly one privilege |
| 8. Untrusted | **pathtrust**: only trusted filesystems may execute code |

### What you'll need

- A free QNX Everywhere licence (see the [Get a non-commercial QNX license](https://qnx.github.io/codelabs/get-non-commercial-qnx-license/) codelab) and **QNX SDP 8.0** installed on a Linux or Windows host. On a Mac, use a Linux VM or container with the SDP.
- **QEMU** (`qemu-system-x86_64`) and `git`.
- Optional: Python 3, for the live view and the playthrough tests.
- About 90 minutes. No hardware.

Positive
: The game shows process states, priorities and counts. It never measures QNX timing or performance,
and you won't need to either.

## Build and boot the game
Duration: 8:00

### Get the source

```bash
git clone https://github.com/saurabh4269/nobody-has-to-die.git    # the project's public repository
cd nobody-has-to-die
```

### Build with the SDP

Source the SDP environment so `qcc` and `mkifs` are on your `PATH`, then build:

```bash
source ~/qnx800/qnxsdp-env.sh
make
```

`make` compiles two programs for x86_64 with `qcc -Vgcc_ntox86_64` and packs them, with the QNX
utilities the levels use (`slm`, `slmctl`, `pidin`, `on`, `slog2info`, ...), into a bootable image,
`build/kill9.ifs`. The image is described by the buildfile `image/kill9.build`. It's worth a read:
it starts the serial driver and the system logger, and makes `/tmp` a small qnx6 RAM disk:

```text
devb-ram ram capacity=16384 blk cache=256k &
waitfor /dev/hd0
mkqnx6fs -q /dev/hd0
mount -t qnx6 -o sync=ignore /dev/hd0 /tmp
```

Positive
: On Windows, the same steps should work from the SDP's command prompt (`qnxsdp-env.bat`); this release was built and tested on Linux.

`make pi5` also builds the two game programs for the Raspberry Pi 5 (`aarch64le`). It has not been run on a Pi yet, so the codelab runs in QEMU; `HARDWARE-BRINGUP.md` in the repository has the bring-up steps.

### Boot it in QEMU

```bash
qemu-system-x86_64 -cpu max -m 1024 -smp 2 -nographic -no-reboot -kernel build/kill9.ifs
```

The QNX console is your terminal. After a moment you'll see the banner and a `k9:/tmp#` prompt.
(To leave QEMU later, press `Ctrl-a` then `x`.)

### Look around

`k9 levels` lists the levels. `pidin` is QNX's process lister; this format shows pid, thread id,
name and thread state:

@@run 0 0@@

@@run 0 1@@

Every unit you'll play with (everything except `slm`) is a small program called `k9u`, installed under
several names (`beacon`, `router`, `vault`, ...) so `pidin` shows each by name. The `k9` command sets
levels up, draws a map, gives hints, and checks your result.

If you lose a level (or just want a clean board), `k9 restart` sets the current level up again. Your
PIDs will differ from the ones shown here; the text never depends on them.

## Level 1: The Undying
Duration: 8:00

### The problem

@@run 1 0@@

Look at the map. Each box is a process, and the word in it is its main thread's kernel state, read live
from `/proc`:

@@run 1 1@@

### Try the obvious

Each unit writes its PID to `/tmp/k9/run/<unit>.pid`, so you don't have to copy it from the map:

@@run 1 2@@

@@run 1 3@@

The beacon is back: new PID, generation 2 (GEN counts how many times a unit has started). The
`--table` view also shows each process's parent. Something is restarting it. Ask `pidin` who its
parent is (`%e` is the parent PID):

@@run 1 4@@

The PARENT column in the table already said it, and so did the board ("slm supervises: beacon"): **slm**.

![The live view after three kill -9s: the same slm, and a beacon on its fourth generation](img/1-undying-respawned.png)

After three `kill -9`s: the same slm (same PID), a beacon on generation 4, and a dashed line showing
who supervises it. (Live view, from a separate recorded run, so the PIDs differ from the console above.)

### What's going on: slm

`slm`, the **System Launch and Monitor**, starts the processes listed in an XML configuration file,
in dependency order, and watches them. When a component dies abnormally, slm restarts it. A
`kill -9` is an abnormal death. Read the level's configuration:

@@run 1 5@@

There's no "restart" flag in it: restarting after an abnormal exit is slm's default (its `-r`
option; a component can override it with `<SLM:repair>`). slm also limits how often it recovers a
component (`-R`, default 2 per minute); this lab starts slm with `-R 1000/min` so it never gives up
on you. slm logs what it does to the system log (the `sed` keeps just the message text):

@@run 1 6@@

`slmctl` talks to a running slm (through `/dev/slm`). `listall -v` shows each component's state:

@@run 1 7@@

Killing the beacon harder won't help, and killing slm itself loses the level. A supervisor is there
to keep things running. The fix is to *tell the supervisor*:

@@run 1 9@@

@@run 1 10@@

### Check

@@run 1 11@@

The check waited to make sure nothing respawned, confirmed with slm that the component is stopped,
and checked that the last beacon shut down cleanly on slm's `SIGTERM` rather than being killed.

![The live view showing WON for level 1: slm still running, beacon down](img/5-undying-won.png)

Positive
: In a real system, slm is how you keep a driver or service alive without writing your own watchdog.
To take a supervised process down for maintenance, stop it through the supervisor, not with `kill`.

Learn more: [slm](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/s/slm.html),
[slmctl](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/s/slmctl.html).

## Level 2: Domino
Duration: 10:00

### The problem

@@run 2 0@@

@@run 2 1@@

This level adds a rule: before you act, you must **predict** which units will restart. The check
compares your prediction with reality.

### Read the dependency graph

@@run 2 2@@

A `<SLM:depend>` line sits on the **dependent** and names its prerequisite. The `state` attribute
decides what happens to the dependent when its prerequisite restarts:

- `session`: slm stops the dependent first, then restarts it after the prerequisite is back.
- `stateless`: the dependent is left running.

`slmctl` can answer "who depends on the cache?" directly:

@@run 2 3@@

The list starts with `cache` itself; after it, both `web` and `report` depend on `cache`, but only
`web` is a `session` dependent. So restarting the cache should restart **cache and web**, and leave
`report`, `store` and `audit` alone.

### Predict, then act

@@run 2 4@@

The cache reads its config only when it starts, so edit the config, then ask slm to restart the cache:

@@run 2 5@@

@@run 2 6@@

@@run 2 7@@

`cache` and `web` are at generation 2 with new PIDs; everything else kept its process.

### Check

@@run 2 8@@

Negative
: Predict `cache web report` and you lose: `report` is `stateless`. Restart `store` instead and
you lose too: the cache gets v2, but four units bounce instead of two. The playthrough test (`tests/test_levels.py`) tries both.

Learn more: [slm configuration](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/s/slm.html).

## Level 3: Gridlock
Duration: 12:00

### The problem

@@run 3 0@@

@@run 3 1@@

### Read the blocked states

QNX processes talk with **synchronous messages**: a client calls `MsgSend()`, a server gets it from
`MsgReceive()`, and the client stays blocked until the server calls `MsgReply()`. `pidin` shows each
thread's state and, for SEND/REPLY, the pid it's blocked on:

@@run 3 2@@

- **REPLY**: "I sent a message, the server has it, I'm waiting for the answer."
- **SEND**: "I sent a message, the server hasn't received it yet."
- **RECEIVE**: "I'm a server waiting for work."

So `ui → router → planner → relay → driver`, and the driver is waiting for hardware that never
answers. Nothing is broken: every process is doing exactly what it was written to do.

![The live view of level 3: four REPLY-blocked windows chained to a driver in NANOSLEEP](img/2-gridlock-blocked-chain.png)

Each yellow cable is "waiting on": the process at the tail is REPLY-blocked on the one at the head. (Live view, from a separate recorded run, so the PIDs differ from the console above.)

Negative
: The tempting move is `kill -9` on the driver. The chain does unblock, but the level is lost: the
check finds a casualty, and ui's answer is "relay could not reach driver".

![The live view showing LOST after kill -9 on the driver](img/3-gridlock-lost-after-kill9.png)

### The rule that decides it

You have one `SIGUSR1`. What does a signal do to a REPLY-blocked thread? It depends on the
**server's** channel. A server that creates its channel with `_NTO_CHF_UNBLOCK` keeps its clients
blocked when they're signalled, and gets an unblock *pulse* instead, so it can finish or cancel
cleanly. Without the flag, the client's `MsgSend()` returns `EINTR` at once. The units in this level
are stubborn: they receive that pulse and ignore it, so a client of an `_NTO_CHF_UNBLOCK` server stays
REPLY-blocked until the server replies.

The map shows each unit's channel flags (each unit also logs them when it starts):

@@run 3 3@@

Only `relay`'s channel is plain. Who's REPLY-blocked on relay? `planner`. Signal the planner:

@@run 3 4@@

@@run 3 5@@

@@run 3 6@@

The planner's `MsgSend()` returned `EINTR`, so it replied "degraded" to the router, which replied to
ui. ui has its answer and now sits idle (SIGWAITINFO); router and planner are back in RECEIVE, waiting
for work. relay is still REPLY-blocked on the driver, but nobody is waiting on relay any more. Nobody died.

### Check

@@run 3 7@@

![The live view showing WON for level 3 after one SIGUSR1 to the planner](img/4-gridlock-won-one-sigusr1.png)

Negative
: Signal `router` instead, and you lose: router's server (planner) uses `_NTO_CHF_UNBLOCK`, so router
stays REPLY-blocked with the signal pending, ui never gets an answer, and your one signal is spent. The
check reads that pending signal from `/proc`.

This is the code that makes a unit stubborn or not:

```c
int flags = flag(argc, argv, "--unblock") ? _NTO_CHF_UNBLOCK : 0;
int chid = ChannelCreate(flags);
```

Learn more: [MsgSend()](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgsend.html),
[ChannelCreate()](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/c/channelcreate.html).

## Level 4: Borrowed Crown
Duration: 8:00

### The problem

@@run 4 0@@

### Try it

@@run 4 1@@

The vault ran your request at priority 10. You could raise the vault's own priority
(`slay -P 40 vault`), but a request sent at priority 10 is still handled at 10 (`tests/test_levels.py`
tries exactly this). In QNX, a server thread runs each message at the **priority of the thread that
sent it**. That's message-driven priority inheritance, and it's how QNX avoids priority inversion in
both directions: a high-priority client's request isn't stuck behind lower-priority work, and a
low-priority client can't get high-priority work done just by asking a high-priority server. (A server
can opt out by creating its channel with `_NTO_CHF_FIXED_PRIORITY`.)

### Send from a priority-40 client

The `on` utility launches a command with given attributes, including priority. While the request is
being handled, `pidin` shows the vault running at the borrowed priority:

@@run 4 2@@

`40r` means priority 40, round-robin scheduling.

The vault asks the kernel (through `/proc`) what priority its thread is running at while it handles
the message, and it records the sender's priority from `_msg_info`:

@@run 4 3@@

The first line is the shell reporting on the finished background job, not part of the log. The first
request (from `k9 send` at priority 10) ran at 10; the second (from `on -p 40`) ran at 40, on the same
server thread.

### Check

@@run 4 4@@

Learn more: [Priority inheritance and messages](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.sys_arch/topic/ipc_Priority_inheritance_messages.html),
[on](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/o/on.html).

## Level 5: Two Owners
Duration: 10:00

### The problem

@@run 5 0@@

`/dev/k9/thermo` looks like a file, but it's served by a process, the **resource manager**
`thermod`. Every `open()` and `read()` of that path becomes a message to it:

@@run 5 1@@

@@run 5 2@@

The `c` means a character-special entry: no file, just a name that a process answers for.

@@run 5 3@@

### The tempting move

Kill the wedged driver and start the new one. Between the two, nobody owns `/dev/k9/thermo`, and any
`open()` the display makes in that gap fails. The display logs every failure, and one failure loses
the level.

### Two owners of one path

In QNX, a resource manager registers a path with `resmgr_attach()`. Several processes can register
the **same** path; when a client opens it, the most recent registration is asked first. The display
opens the path afresh for every read, so its next open goes to whoever is first in line. Start the
fixed driver while the old one is still running:

@@run 5 4@@

@@run 5 5@@

@@run 5 6@@

New opens now reach `thermod2`. The old driver still exists but no longer gets new opens, so you can
retire it with no gap:

@@run 5 7@@

@@run 5 8@@

Every read succeeded: STALE from v1, then FRESH from v2, and no failed read. (One sequence number is
missing because your own `cat` used it.)

### Check

@@run 5 9@@

Positive
: Because QNX drivers are ordinary processes that own a piece of the pathname space, you can replace one
without a reboot, and a driver crash is a process exiting, not a kernel panic.

Learn more: [resmgr_attach()](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/r/resmgr_attach.html).

## Level 6: Fire and Forget
Duration: 8:00

### The problem

@@run 6 0@@

@@run 6 1@@

@@run 6 2@@

The alarm is REPLY-blocked on the logger, which is busy writing to a slow disk. The sensor is
fine: it sends **pulses**, and a pulse never blocks its sender. This map was taken just after the level
started, so the counts are still equal; the logger holds each message far longer than the gap between
sensor events, so run `k9 map` again and "sensor sent" pulls ahead of "alarm handled" while unhandled
events queue up at the alarm.

### Messages vs pulses

- `MsgSend()` is a request: the sender waits for the reply.
- `MsgSendPulse()` is a notification: a code and a value (a few bytes), queued at the receiver. The
  sender carries on immediately and never learns when it's received.

The alarm doesn't need an answer from the logger, so it shouldn't wait for one:

@@run 6 3@@

@@run 6 4@@

@@run 6 5@@

@@run 6 6@@

The restarted alarm (new PID, generation 2) is now RECEIVE-blocked on its own channel (in pidin's
last column, `1` is a channel ID, not a PID) instead of REPLY-blocked on the logger, and the logger
is counting pulses.

### Check

@@run 6 7@@

Learn more: [MsgSendPulse()](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgsendpulse.html).

## Level 7: No Ability
Duration: 8:00

### The problem

@@run 7 0@@

@@run 7 1@@

`porter` asks for I/O privileges with `ThreadCtl(_NTO_TCTL_IO, 0)` and gets `EPERM`. slm started
it as uid 100:

@@run 7 2@@

### The lazy fix

Run it as root:

@@run 7 3@@

@@run 7 4@@

### Abilities

QNX splits root's power into **procmgr abilities**: `io`, `priority`, `setuid`, `spawn`,
`public_channel`, and many more. A process can be granted one ability without being root. `on -A`
sets them at launch: `nonroot,allow,io` means "allow the `io` ability, also when not running as root".
First remove the root copy you started, then relaunch porter as uid 100 with only `io`:

@@run 7 5@@

@@run 7 6@@

(The first line is the shell reporting that the root copy was killed, not part of the log.)

### Check

@@run 7 7@@

The check also makes sure porter can't become root: the porter tries `setuid(0)` in a child process,
and it must fail. Granting `-A nonroot,allow,setuid` as well loses.

Learn more: [Abilities](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.security.system/topic/manual/abilities.html),
[ThreadCtl()](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/t/threadctl.html).

## Level 8: Untrusted
Duration: 8:00

### The problem

@@run 8 0@@

This image boots `procnto` with `-qt`, which turns on **pathtrust**:

@@run 8 1@@

@@run 8 2@@

@@run 8 3@@

@@run 8 4@@

Deleting the planted file doesn't last: the intruder plants it again a second later. You can't
stop the outside world from writing files. What you can control is what the loader may *execute*.

### Pathtrust and `untrusted_exec`

With pathtrust on, only the primary boot image (IFS) is a trusted filesystem, unless a filesystem
is mounted with `-o trusted` by a process that has the `path_trust` ability. `/tmp` here is a qnx6
RAM disk mounted without `-o trusted`, so it isn't trusted. But pathtrust only
stops processes that **lack the `untrusted_exec` ability**, and that ability is in the default set,
which is why the loader still runs the planted program. Take that one ability away from the loader.
In `-A deny,all,inherit,untrusted_exec`: `deny` the ability in `all` domains (root and non-root; the
loader runs as root), and `inherit` makes the change survive the loader's own `spawn()`/`exec()` calls
(by default, ability changes are not inherited):

@@run 8 5@@

@@run 8 6@@

procnto's process loader now refuses to load the planted program (`EPERM`), while the trusted plugin
in the boot image keeps running.

### Check

@@run 8 7@@

Negative
: Denying `spawn` instead also stops the planted program, but it stops the trusted plugin too, and
the check notices. Also note what pathtrust does **not** cover: a trusted interpreter (such as
`/bin/sh`) reading a planted *script* is still a trusted binary running.

Positive
: In a real system you wouldn't take the loader away from its supervisor. slm's `<SLM:ability>` element
takes the same syntax as `on -A`, so `<SLM:ability>deny,all,inherit,untrusted_exec</SLM:ability>` in
the component's configuration does this at launch.

Learn more: [Pathtrust](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.security.system/topic/manual/pathtrust.html),
[Abilities reference](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.security.system/topic/manual/abilities_reference.html),
[on](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/o/on.html).

## How the game checks you
Duration: 5:00

Every check reads the system the way `pidin` does: it opens `/proc/<pid>/as` and asks the process
manager with `devctl()`:

```c
procfs_info info;
devctl(fd, DCMD_PROC_INFO, &info, sizeof info, NULL);         /* pid, parent, uid, ... */

procfs_status st = { .tid = tid };
devctl(fd, DCMD_PROC_TIDSTATUS, &st, sizeof st, NULL);        /* thread state, priority, blocked-on pid, pending signals */
/* st.state == STATE_REPLY, st.blocked.connect.pid == the server's pid, st.sig_pending ... */
```

You'll find this in `src/k9lib.c`. Facts that only a process can know (which priority it ran at
while handling a message, whether its `MsgSend()` returned `EINTR`) are recorded by the unit itself
in `/tmp/k9/run/<unit>.*`, and each unit's log is in `/tmp/k9/run/<unit>.log`.

Every level has a playthrough test, `tests/test_levels.py`, which boots the image in QEMU, types the
tempting wrong moves (they must not win) and then the winning moves (they must win).

### Add your own level

A level is a `level_t` struct in `src/levels.c` (add it to the `k9_levels[]` table at the end of the
file): a setup function that starts units (directly or through `slm`), a `check()` that prints
`[ok]`/`[--]` lines and returns `CHECK_WIN`, `CHECK_NOT_YET` or `CHECK_LOST`, hints, and an optional
map extra. New unit behaviours go in `src/k9u.c` as a role; give each new unit name a `[type=link]`
line in `image/kill9.build` so `pidin` shows it by name.

## Wrap-up
Duration: 2:00

You've used:

- **slm** to supervise, stop and restart processes, and its dependency model to predict a restart.
- **pidin** and thread states (SEND, REPLY, RECEIVE) to debug a blocked message chain.
- **signals and `_NTO_CHF_UNBLOCK`** to unblock exactly the right client.
- **priority inheritance** to get work done at the right priority without touching the server.
- **resource managers** and the pathname space to swap a driver with zero failed reads.
- **pulses** to notify without blocking.
- **procmgr abilities** to grant one privilege without root.
- **pathtrust** and `untrusted_exec` to stop a process from running planted code.

### Live view (optional)

Boot QEMU with a second serial port and the game streams its state there, one JSON line per frame.
To see the format, `k9 stream - --once` prints a single frame to the console (this one was taken just
after `k9 start 3`):

@@run live 1@@

`tools/k9view/k9view.py` turns that into a browser view. The screenshots in this codelab use its Photon
look (`/photon`), with each process as a window and "waiting on" drawn as a cable; the default page
(`/`) shows the same frames as Critter Colony, with critters and tin-can strings:

```bash
# terminal 1: the QNX console
qemu-system-x86_64 -cpu max -m 1024 -smp 2 -nographic -no-reboot -kernel build/kill9.ifs \
    -serial mon:stdio -serial tcp:127.0.0.1:5590,server=on,wait=off
# terminal 2 (needs Python 3), then open http://127.0.0.1:5591/ (or /photon)
python3 tools/k9view/k9view.py
```
