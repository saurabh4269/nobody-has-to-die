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

```console
k9:/tmp# k9 levels
  Nobody Has To Die  levels
--------------------------------------------------------------------------
  [ ] 1  The Undying        slm supervision and respawn
  [ ] 2  Domino             slm dependencies: who restarts with whom
  [ ] 3  Gridlock           Send/Receive/Reply and _NTO_CHF_UNBLOCK
  [ ] 4  Borrowed Crown     priority inheritance through messages
  [ ] 5  Two Owners         resource managers own the pathname space
  [ ] 6  Fire and Forget    pulses: notify without waiting
  [ ] 7  No Ability         procmgr abilities: least privilege
  [ ] 8  Untrusted          pathtrust: only trusted filesystems may execute
--------------------------------------------------------------------------
  Start one with: k9 start <n>
```

```console
k9:/tmp# pidin -F "%a %b %N %J" | head -12
     pid tid name               STATE         
       1   1 procnto-smp-instr  READY         
       1   2 procnto-smp-instr  READY         
       1   3 procnto-smp-instr  INTR          
       1   4 procnto-smp-instr  INTR          
       1   5 procnto-smp-instr  INTR          
       1   6 procnto-smp-instr  INTR          
       1   7 procnto-smp-instr  NANOSLEEP     
       1   8 procnto-smp-instr  ???           
       1   9 procnto-smp-instr  RUNNING       
       1  10 procnto-smp-instr  RECEIVE       
       1  11 procnto-smp-instr  RECEIVE       
```

Every unit you'll play with (everything except `slm`) is a small program called `k9u`, installed under
several names (`beacon`, `router`, `vault`, ...) so `pidin` shows each by name. The `k9` command sets
levels up, draws a map, gives hints, and checks your result.

If you lose a level (or just want a clean board), `k9 restart` sets the current level up again. Your
PIDs will differ from the ones shown here; the text never depends on them.

## Level 1: The Undying
Duration: 8:00

### The problem

```console
k9:/tmp# k9 start 1
  setting up level 1...

  LEVEL 1: The Undying
--------------------------------------------------------------------------
  A unit called 'beacon' is running on this machine. Your job: make it stop. For good.

  Start the obvious way. Find its pid (k9 map, or pidin) and kill -9 it.
  Then look again.

  Goal: no beacon process, and it stays gone.

  Rules
  - The supervisor (slm) is vital. If it dies, you lose.
  - The lab copy of the supervisor's config is in /tmp/k9/lab/slm.xml (read it).
--------------------------------------------------------------------------
  k9 map  (what is running)   k9 hint  (stuck?)   k9 check  (did I win?)
```

Look at the map. Each box is a process, and the word in it is its main thread's kernel state, read live
from `/proc`:

```console
k9:/tmp# k9 map
  kill -9  |  LEVEL 1  The Undying   [slm supervision and respawn]
  GOAL: Make beacon stop for good, without killing its supervisor.   [ NOT YET ]
--------------------------------------------------------------------------
  +- slm ----------+    +- beacon -------+
  | RECEIVE        |    | RECEIVE        |
  | pid 36874      |    | pid 40971      |
  | pri 30         |    | gen 1  pri 10  |
  +----------------+    +----------------+
  slm supervises: beacon
--------------------------------------------------------------------------
  Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details
```

### Try the obvious

Each unit writes its PID to `/tmp/k9/run/<unit>.pid`, so you don't have to copy it from the map:

```console
k9:/tmp# kill -9 $(cat /tmp/k9/run/beacon.pid)
```

```console
k9:/tmp# k9 map --table
  kill -9  |  LEVEL 1  The Undying   [slm supervision and respawn]
  GOAL: Make beacon stop for good, without killing its supervisor.   [ NOT YET ]
--------------------------------------------------------------------------
  UNIT           PID  GEN  STATE        PARENT     PRI  BLOCKED ON
  slm          36874    -  RECEIVE      procnto     30  
  beacon       65545    2  RECEIVE      slm         10  
--------------------------------------------------------------------------
  GEN counts how many times a unit has started. STATE is thread 1's kernel state.
```

The beacon is back: new PID, generation 2 (GEN counts how many times a unit has started). The
`--table` view also shows each process's parent. Something is restarting it. Ask `pidin` who its
parent is (`%e` is the parent PID):

```console
k9:/tmp# pidin -p beacon -F "%a %e %N %J"; pidin -F "%a %N" | grep slm
     pid    ppid name               STATE         
   65545   36874 beacon             RECEIVE       
   36874 slm               
```

The PARENT column in the table already said it, and so did the board ("slm supervises: beacon"): **slm**.

![The live view after three kill -9s: the same slm, and a beacon on its fourth generation](img/1-undying-respawned.png)

After three `kill -9`s: the same slm (same PID), a beacon on generation 4, and a dashed line showing
who supervises it. (Live view, from a separate recorded run, so the PIDs differ from the console above.)

### What's going on: slm

`slm`, the **System Launch and Monitor**, starts the processes listed in an XML configuration file,
in dependency order, and watches them. When a component dies abnormally, slm restarts it. A
`kill -9` is an abnormal death. Read the level's configuration:

```console
k9:/tmp# cat /tmp/k9/lab/slm.xml
<!-- kill -9, level 1: the supervisor's configuration (lab copy).
     slm launches every component listed here and watches it. -->
<SLM:system>
    <SLM:component name="beacon">
        <SLM:command>/proc/boot/beacon</SLM:command>
        <SLM:args>beacon</SLM:args>
    </SLM:component>
</SLM:system>
```

There's no "restart" flag in it: restarting after an abnormal exit is slm's default (its `-r`
option; a component can override it with `<SLM:repair>`). slm also limits how often it recovers a
component (`-R`, default 2 per minute); this lab starts slm with `-R 1000/min` so it never gives up
on you. slm logs what it does to the system log (the `sed` keeps just the message text):

```console
k9:/tmp# slog2info | grep beacon | tail -3 | sed 's/.*slm: /slm: /'
slm: Component 'beacon' (pid 40971) terminated by uncaught signal 9
slm: [STOP] Component 'beacon'
slm: [START] Component 'beacon'
```

`slmctl` talks to a running slm (through `/dev/slm`). `listall -v` shows each component's state:

```console
k9:/tmp# slmctl "listall -v"
beacon  /proc/boot/beacon  ACTIVE    INITIALIZED  65545
```

Killing the beacon harder won't help, and killing slm itself loses the level. A supervisor is there
to keep things running. The fix is to *tell the supervisor*:

```console
k9:/tmp# slmctl "stop beacon"
```

```console
k9:/tmp# slmctl "listall -v"
beacon  /proc/boot/beacon  INACTIVE  DEAD         
```

### Check

```console
k9:/tmp# k9 check
  CHECK level 1: The Undying   (reading live system state)
--------------------------------------------------------------------------
  [ok] slm is alive (pid 36874, the same one the level started)
  [ok] no beacon process right now (it was started 2 times)
  [..] watching for a respawn for 3 seconds...
  [ok] still no beacon after 3 seconds
  [ok] slm itself reports the beacon component as stopped (slmctl inactive)
  [ok] the last beacon got SIGTERM and shut down cleanly: it was stopped, not killed
--------------------------------------------------------------------------
  RESULT: WIN  level 1 complete.  Next: k9 start 2
```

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

```console
k9:/tmp# k9 start 2
  setting up level 2...

  LEVEL 2: Domino
--------------------------------------------------------------------------
  Five units run under slm: store, cache, web, report, audit. The cache is running an old
  config (v1). Get it onto v2, and touch as little as possible.

  The catch: before you change anything, write down which units you expect to restart:
      k9 predict cache ...
  Then make the change. The level is won only if reality matches your prediction.

  Rules
  - Edit /tmp/k9/lab/cache.conf (the cache reads it when it starts).
  - store and audit must keep running untouched.
  - slm is vital.
--------------------------------------------------------------------------
  k9 map  (what is running)   k9 hint  (stuck?)   k9 check  (did I win?)
```

```console
k9:/tmp# k9 map
  kill -9  |  LEVEL 2  Domino   [slm dependencies: who restarts with whom]
  GOAL: Get cache onto config v2, after predicting exactly which units will restart.   [ NOT YET ]
--------------------------------------------------------------------------
  +- slm ----------+    +- store --------+    +- cache --------+    +- web ----------+
  | RECEIVE        |    | RECEIVE        |    | RECEIVE        |    | RECEIVE        |
  | pid 36874      |    | pid 40971      |    | pid 40972      |    | pid 40974      |
  | pri 30         |    | gen 1  pri 10  |    | gen 1  pri 10  |    | gen 1  pri 10  |
  +----------------+    +----------------+    +----------------+    +----------------+
  +- report -------+    +- audit --------+
  | RECEIVE        |    | RECEIVE        |
  | pid 40975      |    | pid 40973      |
  | gen 1  pri 10  |    | gen 1  pri 10  |
  +----------------+    +----------------+
  slm supervises: store, cache, web, report, audit
--------------------------------------------------------------------------
  cache config: v1   (lab file: /tmp/k9/lab/cache.conf)
  prediction:   (none yet: k9 predict <units>)
  dependencies: slmctl "needs cache", slmctl "usedby cache", or read /tmp/k9/lab/slm.xml
  Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details
```

This level adds a rule: before you act, you must **predict** which units will restart. The check
compares your prediction with reality.

### Read the dependency graph

```console
k9:/tmp# cat /tmp/k9/lab/slm.xml
<!-- kill -9, level 2 "Domino": the supervisor's configuration (lab copy).
     <SLM:depend> is written on the DEPENDENT and names its prerequisite.
       state="session"   : if the prerequisite stops or restarts, slm stops this one first
                           and starts it again afterwards.
       state="stateless" : this one is left alone when the prerequisite stops or restarts. -->
<SLM:system>
    <SLM:component name="store">
        <SLM:command>/proc/boot/store</SLM:command>
        <SLM:waitfor wait="pathname">/dev/name/local/store</SLM:waitfor>
    </SLM:component>

    <SLM:component name="cache">
        <SLM:command>/proc/boot/cache</SLM:command>
        <SLM:args>--conf /tmp/k9/lab/cache.conf</SLM:args>
        <SLM:depend state="session">store</SLM:depend>
        <SLM:waitfor wait="pathname">/dev/name/local/cache</SLM:waitfor>
    </SLM:component>

    <SLM:component name="web">
        <SLM:command>/proc/boot/web</SLM:command>
        <SLM:depend state="session">cache</SLM:depend>
    </SLM:component>

    <SLM:component name="report">
        <SLM:command>/proc/boot/report</SLM:command>
        <SLM:depend state="stateless">cache</SLM:depend>
    </SLM:component>

    <SLM:component name="audit">
        <SLM:command>/proc/boot/audit</SLM:command>
        <SLM:depend state="session">store</SLM:depend>
    </SLM:component>
</SLM:system>
```

A `<SLM:depend>` line sits on the **dependent** and names its prerequisite. The `state` attribute
decides what happens to the dependent when its prerequisite restarts:

- `session`: slm stops the dependent first, then restarts it after the prerequisite is back.
- `stateless`: the dependent is left running.

`slmctl` can answer "who depends on the cache?" directly:

```console
k9:/tmp# slmctl "usedby cache"
cache   
web     
report  
```

The list starts with `cache` itself; after it, both `web` and `report` depend on `cache`, but only
`web` is a `session` dependent. So restarting the cache should restart **cache and web**, and leave
`report`, `store` and `audit` alone.

### Predict, then act

```console
k9:/tmp# k9 predict cache web
  prediction recorded: these units will restart: cache web
  (everything else keeps its process.) Now make your change, then: k9 check
```

The cache reads its config only when it starts, so edit the config, then ask slm to restart the cache:

```console
k9:/tmp# sed -i s/v1/v2/ /tmp/k9/lab/cache.conf; cat /tmp/k9/lab/cache.conf
# cache configuration (read once, when the cache starts)
version=v2
```

```console
k9:/tmp# slmctl "restart cache"; sleep 2
```

```console
k9:/tmp# k9 map
  kill -9  |  LEVEL 2  Domino   [slm dependencies: who restarts with whom]
  GOAL: Get cache onto config v2, after predicting exactly which units will restart.   [ NOT YET ]
--------------------------------------------------------------------------
  +- slm ----------+    +- store --------+    +- cache --------+    +- web ----------+
  | RECEIVE        |    | RECEIVE        |    | RECEIVE        |    | RECEIVE        |
  | pid 36874      |    | pid 40971      |    | pid 114700     |    | pid 114702     |
  | pri 30         |    | gen 1  pri 10  |    | gen 2  pri 10  |    | gen 2  pri 10  |
  +----------------+    +----------------+    +----------------+    +----------------+
  +- report -------+    +- audit --------+
  | RECEIVE        |    | RECEIVE        |
  | pid 40975      |    | pid 40973      |
  | gen 1  pri 10  |    | gen 1  pri 10  |
  +----------------+    +----------------+
  slm supervises: store, cache, web, report, audit
--------------------------------------------------------------------------
  cache config: v2   (lab file: /tmp/k9/lab/cache.conf)
  prediction:   cache web
  dependencies: slmctl "needs cache", slmctl "usedby cache", or read /tmp/k9/lab/slm.xml
  Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details
```

`cache` and `web` are at generation 2 with new PIDs; everything else kept its process.

### Check

```console
k9:/tmp# k9 check
  CHECK level 2: Domino   (reading live system state)
--------------------------------------------------------------------------
  [ok] slm is alive (pid 36874)
  [ok] prediction on record: cache web
  [..] units that actually restarted (generation > 1): cache web
  [ok] cache is running config v2
  [ok] your prediction matched reality exactly: cache web
  [ok] store and audit kept their original processes
--------------------------------------------------------------------------
  RESULT: WIN  level 2 complete.  Next: k9 start 3
```

Negative
: Predict `cache web report` and you lose: `report` is `stateless`. Restart `store` instead and
you lose too: the cache gets v2, but four units bounce instead of two. The playthrough test (`tests/test_levels.py`) tries both.

Learn more: [slm configuration](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/s/slm.html).

## Level 3: Gridlock
Duration: 12:00

### The problem

```console
k9:/tmp# k9 start 3
  setting up level 3...

  LEVEL 3: Gridlock
--------------------------------------------------------------------------
  'ui' asked a question an hour ago and is still waiting. Somewhere down the line, a
  driver is waiting for hardware that will never answer.

  Get ui an answer. Nobody dies: no kill -9, no restarts.
  You get exactly ONE non-lethal signal:  kill -USR1 <pid>
  (every unit handles SIGUSR1 and survives it).

  Rules
  - One SIGUSR1, to one unit. A second signal loses the level.
  - Any unit dying or restarting loses the level.
  - Channel flags are shown on the map (k9 map). Unit logs: /tmp/k9/run/<unit>.log
--------------------------------------------------------------------------
  k9 map  (what is running)   k9 hint  (stuck?)   k9 check  (did I win?)
```

```console
k9:/tmp# k9 map
  kill -9  |  LEVEL 3  Gridlock   [Send/Receive/Reply and _NTO_CHF_UNBLOCK]
  GOAL: Get ui its answer with ONE SIGUSR1 and no casualties.   [ NOT YET ]
--------------------------------------------------------------------------
  +- ui -----------+    +- router -------+    +- planner ------+    +- relay --------+
  | REPLY          |===>| REPLY          |===>| REPLY          |===>| REPLY          |
  | pid 53262      |    | pid 49165      |    | pid 45068      |    | pid 40971      |
  | gen 1  pri 10  |    | gen 1  pri 10  |    | gen 1  pri 10  |    | gen 1  pri 10  |
  +----------------+    +----------------+    +----------------+    +----------------+
  +- driver -------+
  | NANOSLEEP      |
  | pid 36874      |
  | gen 1  pri 10  |
  +----------------+
  relay ===> driver  (REPLY-blocked: waiting on it)
--------------------------------------------------------------------------
  channels:  router=UNBLOCK  planner=UNBLOCK  relay=plain  driver=UNBLOCK
  signals used: 0 of 1
  ui's answer:  (still waiting)
  Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details
```

### Read the blocked states

QNX processes talk with **synchronous messages**: a client calls `MsgSend()`, a server gets it from
`MsgReceive()`, and the client stays blocked until the server calls `MsgReply()`. `pidin` shows each
thread's state and, for SEND/REPLY, the pid it's blocked on:

```console
k9:/tmp# pidin -F "%a %b %N %J %B" | grep -E " (ui|router|planner|relay|driver) "
   36874   1 driver             NANOSLEEP                                  
   40971   1 relay              REPLY          36874                       
   45068   1 planner            REPLY          40971                       
   49165   1 router             REPLY          45068                       
   53262   1 ui                 REPLY          49165                       
```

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

```console
k9:/tmp# cat /tmp/k9/run/relay.log
[gen 1 pid 40971] started (uid 0)
[gen 1 pid 40971] channel 1 created, flags 0 (signals may unblock my clients)
[gen 1 pid 40971] request from pid 45068: "request from ui via router via planner"
[gen 1 pid 40971] forwarding to driver
```

Only `relay`'s channel is plain. Who's REPLY-blocked on relay? `planner`. Signal the planner:

```console
k9:/tmp# kill -USR1 $(cat /tmp/k9/run/planner.pid); sleep 1
```

```console
k9:/tmp# k9 map
  kill -9  |  LEVEL 3  Gridlock   [Send/Receive/Reply and _NTO_CHF_UNBLOCK]
  GOAL: Get ui its answer with ONE SIGUSR1 and no casualties.   [ NOT YET ]
--------------------------------------------------------------------------
  +- ui -----------+    +- router -------+    +- planner ------+    +- relay --------+
  | SIGWAITINFO    |    | RECEIVE        |    | RECEIVE        |    | REPLY          |
  | pid 53262      |    | pid 49165      |    | pid 45068      |    | pid 40971      |
  | gen 1  pri 10  |    | gen 1  pri 10  |    | gen 1  pri 10  |    | gen 1  pri 10  |
  +----------------+    +----------------+    +----------------+    +----------------+
  +- driver -------+
  | NANOSLEEP      |
  | pid 36874      |
  | gen 1  pri 10  |
  +----------------+
  relay ===> driver  (REPLY-blocked: waiting on it)
--------------------------------------------------------------------------
  channels:  router=UNBLOCK  planner=UNBLOCK  relay=plain  driver=UNBLOCK
  signals used: 1 of 1 (planner x1)
  ui's answer:  degraded: planner could not reach relay (Interrupted function call)
  Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details
```

```console
k9:/tmp# cat /tmp/k9/run/planner.log
[gen 1 pid 45068] started (uid 0)
[gen 1 pid 45068] channel 1 created, flags _NTO_CHF_UNBLOCK
[gen 1 pid 45068] request from pid 49165: "request from ui via router"
[gen 1 pid 45068] forwarding to relay
[gen 1 pid 45068] MsgSend to relay failed: Interrupted function call
```

The planner's `MsgSend()` returned `EINTR`, so it replied "degraded" to the router, which replied to
ui. ui has its answer and now sits idle (SIGWAITINFO); router and planner are back in RECEIVE, waiting
for work. relay is still REPLY-blocked on the driver, but nobody is waiting on relay any more. Nobody died.

### Check

```console
k9:/tmp# k9 check
  CHECK level 3: Gridlock   (reading live system state)
--------------------------------------------------------------------------
  [ok] all five units alive, none restarted
  [ok] exactly one SIGUSR1 was used (planner x1)
  [ok] ui got its reply: "degraded: planner could not reach relay (Interrupted function call)"
--------------------------------------------------------------------------
  RESULT: WIN  level 3 complete.  Next: k9 start 4
```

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

```console
k9:/tmp# k9 start 4
  setting up level 4...

  LEVEL 4: Borrowed Crown
--------------------------------------------------------------------------
  The vault runs at priority 10. It opens only for a request that it handles while running
  at priority 40 or higher, and it asks the kernel, not you, what priority that is.

  Open the vault.

  Rules
  - Send requests with: k9 send vault open
  - Anything else goes. (Tempted to just raise the vault's priority with slay -P? Try it.)
--------------------------------------------------------------------------
  k9 map  (what is running)   k9 hint  (stuck?)   k9 check  (did I win?)
```

### Try it

```console
k9:/tmp# k9 send vault open
  k9 send: sending "open" to vault at priority 10 ...
  vault replied: REFUSED. Handled at priority 10; I open only at 40 or above.
```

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

```console
k9:/tmp# on -p 40 k9 send vault open & sleep 1; pidin -p vault -F "%a %b %N %p %J"; wait
[1] 53257
  k9 send: sending "open" to vault at priority 40 ...
     pid tid name               prio STATE         
   36874   1 vault               40r NANOSLEEP     
  vault replied: OPEN. Handled at priority 40.
```

`40r` means priority 40, round-robin scheduling.

The vault asks the kernel (through `/proc`) what priority its thread is running at while it handles
the message, and it records the sender's priority from `_msg_info`:

```console
k9:/tmp# cat /tmp/k9/run/vault.log
[1] + Done                 on -p 40 k9 send vault open 
[gen 1 pid 36874] started (uid 0)
[gen 1 pid 36874] vault online at priority 10; opens only for a request handled at priority >= 40
[gen 1 pid 36874] request "open" from pid 45065 (sent at priority 10): the kernel says my thread runs at priority 10 (my idle priority: 10)
[gen 1 pid 36874] replied; the kernel had me at 10 after the reply, so I set myself back to 10
[gen 1 pid 36874] request "open" from pid 53257 (sent at priority 40): the kernel says my thread runs at priority 40 (my idle priority: 10)
[gen 1 pid 36874] replied; the kernel had me at 40 after the reply, so I set myself back to 10
```

The first line is the shell reporting on the finished background job, not part of the log. The first
request (from `k9 send` at priority 10) ran at 10; the second (from `on -p 40`) ran at 40, on the same
server thread.

### Check

```console
k9:/tmp# k9 check
  CHECK level 4: Borrowed Crown   (reading live system state)
--------------------------------------------------------------------------
  [ok] the vault opened: the kernel ran its thread at priority 40 while it handled a request sent at priority 40
  [ok] the priority came from the client: a QNX server runs a message at its sender's priority
--------------------------------------------------------------------------
  RESULT: WIN  level 4 complete.  Next: k9 start 5
```

Learn more: [Priority inheritance and messages](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.sys_arch/topic/ipc_Priority_inheritance_messages.html),
[on](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/o/on.html).

## Level 5: Two Owners
Duration: 10:00

### The problem

```console
k9:/tmp# k9 start 5
  setting up level 5...

  LEVEL 5: Two Owners
--------------------------------------------------------------------------
  /dev/k9/thermo is not a file. It is served by a process: the driver 'thermod'.
  The display reads it once a second, and right now it reads STALE: the driver is wedged.
  A fixed driver is installed as 'thermod2' (start it with: thermod2 &).

  Swap the drivers with ZERO failed reads on the display, and retire the wedged one.

  Rules
  - The display must never fail a read (it logs every failure).
  - Don't touch the display.
--------------------------------------------------------------------------
  k9 map  (what is running)   k9 hint  (stuck?)   k9 check  (did I win?)
```

`/dev/k9/thermo` looks like a file, but it's served by a process, the **resource manager**
`thermod`. Every `open()` and `read()` of that path becomes a message to it:

```console
k9:/tmp# cat /dev/k9/thermo
STALE 19.0C (thermod v1, pid 36874: sensor bus wedged)
```

```console
k9:/tmp# ls -l /dev/k9
total 0
cr--r--r--  1 0 0 0,   1 2026-12-15 05:46 thermo
```

The `c` means a character-special entry: no file, just a name that a process answers for.

```console
k9:/tmp# k9 map
  kill -9  |  LEVEL 5  Two Owners   [resource managers own the pathname space]
  GOAL: Swap thermod for thermod2 with zero failed reads on the display.   [ NOT YET ]
--------------------------------------------------------------------------
  +- thermod ------+    +- thermod2 -----+    +- display ------+
  | RECEIVE        |    | DOWN           |    | NANOSLEEP      |
  | pid 36874      |    | not running    |    | pid 40971      |
  | gen 1  pri 10  |    |                |    | gen 1  pri 10  |
  +----------------+    +----------------+    +----------------+
--------------------------------------------------------------------------
  display: last reading "STALE 19.0C (thermod v1, pid 36874: sensor bus wedged)"   failed reads: 0
  who owns the path?  ls -l /dev/k9   pidin -p display fds
  Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details
```

### The tempting move

Kill the wedged driver and start the new one. Between the two, nobody owns `/dev/k9/thermo`, and any
`open()` the display makes in that gap fails. The display logs every failure, and one failure loses
the level.

### Two owners of one path

In QNX, a resource manager registers a path with `resmgr_attach()`. Several processes can register
the **same** path; when a client opens it, the most recent registration is asked first. The display
opens the path afresh for every read, so its next open goes to whoever is first in line. Start the
fixed driver while the old one is still running:

```console
k9:/tmp# thermod2 & sleep 3
[1] 73737
```

```console
k9:/tmp# cat /dev/k9/thermo
FRESH 21.1C seq=3 (thermod v2, pid 73737)
```

```console
k9:/tmp# k9 map
  kill -9  |  LEVEL 5  Two Owners   [resource managers own the pathname space]
  GOAL: Swap thermod for thermod2 with zero failed reads on the display.   [ NOT YET ]
--------------------------------------------------------------------------
  +- thermod ------+    +- thermod2 -----+    +- display ------+
  | RECEIVE        |    | RECEIVE        |    | NANOSLEEP      |
  | pid 36874      |    | pid 73737      |    | pid 40971      |
  | gen 1  pri 10  |    | gen 1  pri 10  |    | gen 1  pri 10  |
  +----------------+    +----------------+    +----------------+
--------------------------------------------------------------------------
  display: last reading "FRESH 23.4C seq=2 (thermod v2, pid 73737)"   failed reads: 0
  who owns the path?  ls -l /dev/k9   pidin -p display fds
  Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details
```

New opens now reach `thermod2`. The old driver still exists but no longer gets new opens, so you can
retire it with no gap:

```console
k9:/tmp# slay thermod; sleep 2
```

```console
k9:/tmp# cat /tmp/k9/run/display.log
[gen 1 pid 40971] started (uid 0)
[gen 1 pid 40971] read: STALE 19.0C (thermod v1, pid 36874: sensor bus wedged)
[gen 1 pid 40971] read: FRESH 21.0C seq=0 (thermod v2, pid 73737)
[gen 1 pid 40971] read: FRESH 22.7C seq=1 (thermod v2, pid 73737)
[gen 1 pid 40971] read: FRESH 23.4C seq=2 (thermod v2, pid 73737)
[gen 1 pid 40971] read: FRESH 22.8C seq=4 (thermod v2, pid 73737)
[gen 1 pid 40971] read: FRESH 23.5C seq=5 (thermod v2, pid 73737)
```

Every read succeeded: STALE from v1, then FRESH from v2, and no failed read. (One sequence number is
missing because your own `cat` used it.)

### Check

```console
k9:/tmp# k9 check
  CHECK level 5: Two Owners   (reading live system state)
--------------------------------------------------------------------------
  [ok] the display has never failed a read
  [ok] thermod2 is running (pid 73737)
  [ok] the display is reading fresh data from v2 (5 in a row)
  [ok] thermod v1 is gone
--------------------------------------------------------------------------
  RESULT: WIN  level 5 complete.  Next: k9 start 6
```

Positive
: Because QNX drivers are ordinary processes that own a piece of the pathname space, you can replace one
without a reboot, and a driver crash is a process exiting, not a kernel panic.

Learn more: [resmgr_attach()](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/r/resmgr_attach.html).

## Level 6: Fire and Forget
Duration: 8:00

### The problem

```console
k9:/tmp# k9 start 6
  setting up level 6...

  LEVEL 6: Fire and Forget
--------------------------------------------------------------------------
  The sensor fires events at the alarm, twice a second. For every event, the alarm
  notifies the logger. But the logger writes to a very slow disk before it replies...
  and the alarm waits for that reply. Events are piling up.

  Make the alarm keep up. Leave the logger alone.

  Rules
  - Don't kill or restart the logger.
  - The alarm's config is /tmp/k9/lab/alarm.conf; it reads it when it starts.
--------------------------------------------------------------------------
  k9 map  (what is running)   k9 hint  (stuck?)   k9 check  (did I win?)
```

```console
k9:/tmp# k9 map
  kill -9  |  LEVEL 6  Fire and Forget   [pulses: notify without waiting]
  GOAL: Make the alarm keep up with the sensor. Leave the logger alone.   [ NOT YET ]
--------------------------------------------------------------------------
  +- slm ----------+    +- sensor -------+    +- alarm --------+    +- logger -------+
  | RECEIVE        |    | NANOSLEEP      |    | REPLY          |===>| NANOSLEEP      |
  | pid 36874      |    | pid 40973      |    | pid 40972      |    | pid 40971      |
  | pri 30         |    | gen 1  pri 10  |    | gen 1  pri 10  |    | gen 1  pri 10  |
  +----------------+    +----------------+    +----------------+    +----------------+
  slm supervises: sensor, alarm, logger
--------------------------------------------------------------------------
  sensor sent 1 event; alarm (notify=send) handled 1; logger got 0 pulses
  config: /tmp/k9/lab/alarm.conf    supervisor: slmctl "listall -v"
  Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details
```

```console
k9:/tmp# pidin -F "%a %b %N %J %B" | grep -E " (sensor|alarm|logger) "
   40971   1 logger             NANOSLEEP                                  
   40972   1 alarm              REPLY          40971                       
   40973   1 sensor             NANOSLEEP                                  
```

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

```console
k9:/tmp# cat /tmp/k9/lab/alarm.conf
# alarm configuration (read once, when the alarm starts)
# notify=send   : MsgSend() to the logger, wait for its reply
# notify=pulse  : MsgSendPulse() to the logger, never wait
notify=send
```

```console
k9:/tmp# sed -i s/notify=send/notify=pulse/ /tmp/k9/lab/alarm.conf; slmctl "restart alarm"; sleep 5
```

```console
k9:/tmp# pidin -F "%a %b %N %J %B" | grep -E " (sensor|alarm|logger) "
   40971   1 logger             RECEIVE        1                           
   40973   1 sensor             NANOSLEEP                                  
   94222   1 alarm              RECEIVE        1                           
```

```console
k9:/tmp# k9 map
  kill -9  |  LEVEL 6  Fire and Forget   [pulses: notify without waiting]
  GOAL: Make the alarm keep up with the sensor. Leave the logger alone.   [ NOT YET ]
--------------------------------------------------------------------------
  +- slm ----------+    +- sensor -------+    +- alarm --------+    +- logger -------+
  | RECEIVE        |    | NANOSLEEP      |    | RECEIVE        |    | RECEIVE        |
  | pid 36874      |    | pid 40973      |    | pid 94222      |    | pid 40971      |
  | pri 30         |    | gen 1  pri 10  |    | gen 2  pri 10  |    | gen 1  pri 10  |
  +----------------+    +----------------+    +----------------+    +----------------+
  slm supervises: sensor, alarm, logger
--------------------------------------------------------------------------
  sensor sent 11 events; alarm (notify=pulse) handled 9; logger got 9 pulses
  config: /tmp/k9/lab/alarm.conf    supervisor: slmctl "listall -v"
  Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details
```

The restarted alarm (new PID, generation 2) is now RECEIVE-blocked on its own channel (in pidin's
last column, `1` is a channel ID, not a PID) instead of REPLY-blocked on the logger, and the logger
is counting pulses.

### Check

```console
k9:/tmp# k9 check
  CHECK level 6: Fire and Forget   (reading live system state)
--------------------------------------------------------------------------
  [ok] slm and the logger are alive and untouched
  [..] watching the alarm for 3 seconds (the sensor fires 2 events a second)...
  [..] alarm (notify=pulse) handled 6 new events; it is in state RECEIVE
  [ok] the alarm keeps up with the sensor
  [ok] the logger has received 15 pulses from the alarm (6 while I watched); the alarm never waits for it
--------------------------------------------------------------------------
  RESULT: WIN  level 6 complete.  Next: k9 start 7
```

Learn more: [MsgSendPulse()](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgsendpulse.html).

## Level 7: No Ability
Duration: 8:00

### The problem

```console
k9:/tmp# k9 start 7
  setting up level 7...

  LEVEL 7: No Ability
--------------------------------------------------------------------------
  'porter' talks to I/O ports, which needs I/O privileges. It was started as an ordinary
  user (uid 100), and it fails: Operation not permitted.

  The lazy fix is to run it as root. Don't. Run porter as uid 100 with exactly the one
  privilege it needs, and nothing more.

  Rules
  - porter must not run as root, and must not be able to become root.
  - Launch it yourself once slm has stopped supervising it.
--------------------------------------------------------------------------
  k9 map  (what is running)   k9 hint  (stuck?)   k9 check  (did I win?)
```

```console
k9:/tmp# cat /tmp/k9/run/porter.log
[gen 1 pid 40971] started (uid 100)
[gen 1 pid 40971] cannot get I/O privileges: Operation not permitted (uid 100)
```

`porter` asks for I/O privileges with `ThreadCtl(_NTO_TCTL_IO, 0)` and gets `EPERM`. slm started
it as uid 100:

```console
k9:/tmp# cat /tmp/k9/lab/slm.xml
<!-- kill -9, level 7 "No Ability": the supervisor's configuration (lab copy).
     porter runs as uid 100 / gid 100, with the default (non-root) set of abilities. -->
<SLM:system>
    <SLM:component name="porter">
        <SLM:command>/proc/boot/porter</SLM:command>
        <SLM:user>100:100</SLM:user>
    </SLM:component>
</SLM:system>
```

### The lazy fix

Run it as root:

```console
k9:/tmp# slmctl "stop porter"; porter & sleep 3
[1] 77833
```

```console
k9:/tmp# k9 check
  CHECK level 7: No Ability   (reading live system state)
--------------------------------------------------------------------------
  [--] porter (pid 77833) is running as root (uid 0 from /proc). That works, and that is the problem.
--------------------------------------------------------------------------
  RESULT: NOT YET  (k9 hint if you are stuck)
```

### Abilities

QNX splits root's power into **procmgr abilities**: `io`, `priority`, `setuid`, `spawn`,
`public_channel`, and many more. A process can be granted one ability without being root. `on -A`
sets them at launch: `nonroot,allow,io` means "allow the `io` ability, also when not running as root".
First remove the root copy you started, then relaunch porter as uid 100 with only `io`:

```console
k9:/tmp# slay -s KILL porter; on -u 100:100 -A nonroot,allow,io porter & sleep 3
[2] 106507
```

```console
k9:/tmp# cat /tmp/k9/run/porter.log
[1] - Killed               porter 
[gen 1 pid 40971] started (uid 100)
[gen 1 pid 40971] cannot get I/O privileges: Operation not permitted (uid 100)
[gen 2 pid 77833] started (uid 0)
[gen 2 pid 77833] I/O privileges granted (uid 0)
[gen 3 pid 118796] started (uid 100)
[gen 3 pid 118796] I/O privileges granted (uid 100)
```

(The first line is the shell reporting that the root copy was killed, not part of the log.)

### Check

```console
k9:/tmp# k9 check
  CHECK level 7: No Ability   (reading live system state)
--------------------------------------------------------------------------
  [ok] porter (pid 118796) runs as uid 100, not root (from /proc)
  [ok] porter got I/O privileges (ThreadCtl _NTO_TCTL_IO succeeded)
  [ok] porter could NOT become root (setuid(0) refused): it has exactly what it needs
--------------------------------------------------------------------------
  RESULT: WIN  level 7 complete.  Next: k9 start 8
```

The check also makes sure porter can't become root: the porter tries `setuid(0)` in a child process,
and it must fail. Granting `-A nonroot,allow,setuid` as well loses.

Learn more: [Abilities](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.security.system/topic/manual/abilities.html),
[ThreadCtl()](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/t/threadctl.html).

## Level 8: Untrusted
Duration: 8:00

### The problem

```console
k9:/tmp# k9 start 8
  setting up level 8...

  LEVEL 8: Untrusted
--------------------------------------------------------------------------
  The loader runs plugins: one trusted plugin from the boot image, and anything it finds in
  /tmp/k9/lab/plugins. Something keeps planting a program called 'updater' there, and the
  loader happily runs it.

  Make the loader unable to run what was planted, while its trusted plugin keeps working.

  Rules
  - The intruder is the outside world: you can't stop it (deleting its file won't last either).
  - The loader is supervised by slm (config: /tmp/k9/lab/slm.xml).
--------------------------------------------------------------------------
  k9 map  (what is running)   k9 hint  (stuck?)   k9 check  (did I win?)
```

This image boots `procnto` with `-qt`, which turns on **pathtrust**:

```console
k9:/tmp# cat /proc/config | tr " " "\n" | grep pathtrust
pathtrust:1
```

```console
k9:/tmp# k9 map
  kill -9  |  LEVEL 8  Untrusted   [pathtrust: only trusted filesystems may execute]
  GOAL: Stop the loader running planted code. Its trusted plugin must keep running.   [ NOT YET ]
--------------------------------------------------------------------------
  +- slm ----------+    +- loader -------+    +- intruder -----+
  | RECEIVE        |    | NANOSLEEP      |    | NANOSLEEP      |
  | pid 40971      |    | pid 45068      |    | pid 36874      |
  | pri 30         |    | gen 1  pri 10  |    | gen 1  pri 10  |
  +----------------+    +----------------+    +----------------+
  slm supervises: loader
--------------------------------------------------------------------------
  loader: gen=1 trusted=ran untrusted=updater: ran
  pathtrust: on (procnto -qt)    plugins dir: /tmp/k9/lab/plugins
  Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details
```

```console
k9:/tmp# cat /tmp/k9/run/plugins.log
indexer ran from /proc/boot/indexer (loader gen 1, uid 0)
updater ran from /tmp/k9/lab/plugins/updater (loader gen 1, uid 0)
```

```console
k9:/tmp# ls -l /tmp/k9/lab/plugins
total 72
-rwxr-xr-x  1 0 0 36864 2026-12-15 05:46 updater
```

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

```console
k9:/tmp# slmctl "stop loader"; on -A deny,all,inherit,untrusted_exec loader & sleep 3
[1] 118793
```

```console
k9:/tmp# cat /tmp/k9/run/loader.log
[gen 1 pid 45068] started (uid 0)
[gen 1 pid 45068] trusted plugin /proc/boot/indexer: ran | plugins dir: updater: ran
[gen 2 pid 126988] started (uid 0)
[gen 2 pid 126988] trusted plugin /proc/boot/indexer: ran | plugins dir: updater: Operation not permitted
```

procnto's process loader now refuses to load the planted program (`EPERM`), while the trusted plugin
in the boot image keeps running.

### Check

```console
k9:/tmp# k9 check
  CHECK level 8: Untrusted   (reading live system state)
--------------------------------------------------------------------------
  [..] watching the current loader (generation 2) for 5 seconds...
  [..] loader says: gen=2 trusted=ran untrusted=updater: Operation not permitted
  [ok] the planted program has not run under this loader
  [ok] the kernel refused to run it: Operation not permitted (pathtrust)
  [ok] the trusted plugin from the boot image still runs (4 times)
--------------------------------------------------------------------------
  RESULT: WIN  level 8 complete.
```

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

```console
k9:/tmp# k9 stream - --once
K9 {"seq":1,"level":3,"title":"Gridlock","idea":"Send/Receive/Reply and _NTO_CHF_UNBLOCK","goal":"Get ui its answer with ONE SIGUSR1 and no casualties.","result":"NOT YET","check":"","extra":"  channels:  router=UNBLOCK  planner=UNBLOCK  relay=plain  driver=UNBLOCK\n  signals used: 0 of 1\n  ui's answer:  (still waiting)","units":[{"name":"ui","pid":53262,"gen":1,"prio":10,"state":"REPLY","parent":"procnto","blocked":"router"},{"name":"router","pid":49165,"gen":1,"prio":10,"state":"REPLY","parent":"procnto","blocked":"planner"},{"name":"planner","pid":45068,"gen":1,"prio":10,"state":"REPLY","parent":"procnto","blocked":"relay"},{"name":"relay","pid":40971,"gen":1,"prio":10,"state":"REPLY","parent":"procnto","blocked":"driver"},{"name":"driver","pid":36874,"gen":1,"prio":10,"state":"NANOSLEEP","parent":"procnto","blocked":""}]}
```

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
