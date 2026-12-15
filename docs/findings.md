# What we found by experiment in QEMU

Three things we learned from the QNX 8.0 kernel while building the levels. Each one changed a level's
design. You can repeat each check on the game's own image (`make`, then boot `build/kill9.ifs` as the
README shows). The output below was copied from a boot of a fresh clone of this repository; the
full log is [`results/findings-run.txt`](../results/findings-run.txt). Pids will differ on your machine.

## 1. A borrowed (inherited) priority stays after the reply

The level 4 vault runs at priority 10. When a client sends to it at priority 40, the kernel runs the
vault's thread at 40 while the vault handles the message (priority inheritance). The vault reads its own
priority straight after `MsgReply()`, and it is still 40. It keeps the borrowed priority until it
changes it, so the vault sets itself back to 10 (see `src/k9u.c`, role vault).

```
k9:/tmp# k9 start 4
k9:/tmp# pidin -p vault -F "%a %b %N %p %J"
     pid tid name               prio STATE
   36874   1 vault               10r RECEIVE
k9:/tmp# on -p 40 k9 send vault open
  vault replied: OPEN. Handled at priority 40.
k9:/tmp# tail -2 /tmp/k9/run/vault.log
[gen 1 pid 36874] request "open" from pid 53257 (sent at priority 40): the kernel says my thread runs at priority 40 (my idle priority: 10)
[gen 1 pid 36874] replied; the kernel had me at 40 after the reply, so I set myself back to 10
```

Raising the vault itself doesn't help either. After `slay -P 40 vault`, a request sent at priority 10
is still handled at 10. The test suite checks this (`tests/test_levels.py`, level 4 "wrong move").

**What it changed:** level 4 doesn't forbid touching the vault. The win checks the priority the vault
actually ran at and the sender's priority.

## 2. `/dev/shmem` has no directories

```
k9:/tmp# mkdir /dev/shmem/k9probe
mkdir: '/dev/shmem/k9probe': Function not implemented
k9:/tmp# mount | grep -E " /tmp |shmem"
/dev/hd0 on /tmp type qnx6
/dev/shmem on /dev/shmem type shmem
```

**What it changed:** the game's lab (`/tmp/k9/...`) lives on a qnx6 RAM disk (`devb-ram`), mounted
on `/tmp` by the boot script in `image/kill9.build`.

## 3. To `slmctl`, "stopped" and "gave up" look the same

Stop the level 1 beacon the right way:

```
k9:/tmp# k9 start 1
k9:/tmp# slmctl "stop beacon"; slmctl "listall -v" | grep beacon
beacon  /proc/boot/beacon  INACTIVE  DEAD
```

Now start level 1 again and kill the beacon 3000 times in a row, which is more restarts than slm's
budget (the game runs slm with `-R 1000/min`):

```
k9:/tmp# k9 start 1
k9:/tmp# i=0; while [ $i -lt 3000 ]; do kill -9 $(cat /tmp/k9/run/beacon.pid) 2>/dev/null; i=$((i+1)); done
k9:/tmp# cat /tmp/k9/run/beacon.gen
1001
k9:/tmp# slmctl "listall -v" | grep beacon
beacon  /proc/boot/beacon  INACTIVE  DEAD
```

`slmctl` shows the same line both times. Only slm's log tells them apart:

```
k9:/tmp# slog2info | grep beacon | tail -2
... slm: Component 'beacon': Mark inactive (repair stop)
... slm: [STOP] Component 'beacon'
```

**What it changed:** if `slmctl` were the only check, a player could "win" level 1 with `kill -9`
spam. The game gives slm a large restart budget, so a few kills only bring the beacon back. The win
also needs proof that the last beacon exited on slm's stop (SIGTERM). After the 3000-kill storm,
`k9 check` refuses the win:

```
k9:/tmp# k9 check
  [ok] slm is alive (pid 36874, the same one the level started)
  [ok] no beacon process right now (it was started 1001 times)
  [ok] still no beacon after 3 seconds
  [ok] slm itself reports the beacon component as stopped (slmctl inactive)
  [--] the last beacon did not shut down cleanly (it was killed, not stopped). slm gave up on it rather than being told.
  RESULT: NOT YET  (k9 hint if you are stuck)
```

The test suite's edge-case group also checks that a 20-kill storm doesn't win and that slm keeps the
same pid (`python3 tests/test_levels.py -k edge`).
