#!/usr/bin/env python3
"""Automated playthroughs. Boots the real image in QEMU once and plays every level at the serial
console: each level's tempting wrong moves first (they must NOT win), then the winning moves
(they must win). The checks are made by `k9 check`, which reads real system state.

Run:  python3 tests/test_levels.py [build/kill9.ifs] [-k LEVEL ...] [-v]
"""
import argparse, os, re, sys, time
sys.path.insert(0, os.path.dirname(__file__))
from qnxplay import Console

RESULTS = []


def expect(cond, what, out=''):
    RESULTS.append((bool(cond), what))
    mark = 'PASS' if cond else 'FAIL'
    print(f'  [{mark}] {what}', flush=True)
    if not cond and out:
        print('        ' + out.replace('\n', '\n        '))


def result(out):
    m = re.search(r'RESULT: (WIN|NOT YET|LOST)', out)
    return m.group(1) if m else None


# ----------------------------------------------------------------------------- level 1
def level1(c):
    out = c.run('k9 start 1')
    expect('LEVEL 1: The Undying' in out, 'L1 starts and shows its briefing', out)
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L1: doing nothing does not win', out)

    pid1 = c.run('cat /tmp/k9/run/beacon.pid').strip()
    c.run('kill -9 $(cat /tmp/k9/run/beacon.pid); sleep 1')
    pid2 = c.run('cat /tmp/k9/run/beacon.pid').strip()
    gen = c.run('cat /tmp/k9/run/beacon.gen').strip()
    expect(pid1 != pid2 and gen == '2', f'L1: kill -9 beacon -> slm respawns it (pid {pid1} -> {pid2}, gen {gen})')
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L1 wrong move: kill -9 beacon does not win', out)

    c.run('for i in 1 2 3 4 5; do slay -s KILL beacon; sleep 1; done')
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L1 wrong move: kill -9 spam (5x) does not win', out)

    out = c.run('k9 map --table | grep beacon')
    expect(re.search(r'beacon\s+\d+\s+\d+\s+\w+\s+slm\b', out), 'L1: the map (from /proc) shows slm as the parent of beacon', out)
    out = c.run('slog2info | grep -c "terminated by uncaught signal 9"')
    expect(out.strip().isdigit() and int(out.strip()) >= 2, f'L1: slm itself logged the SIGKILLs to slog2 ({out.strip()} lines)', out)

    c.run('slmctl "stop beacon"')
    out = c.run('k9 check')
    expect(result(out) == 'WIN', 'L1 winning move: slmctl "stop beacon" wins', out)
    out = c.run('k9 levels')
    expect('[x] 1' in out, 'L1 marked solved in k9 levels', out)

    # the supervisor is vital
    c.run('k9 start 1 >/dev/null')
    c.run('slay -s KILL slm; sleep 1')
    out = c.run('k9 check')
    expect(result(out) == 'LOST', 'L1 wrong move: killing slm loses the level', out)
    c.run('k9 stop')


# ----------------------------------------------------------------------------- level 2
def level2(c):
    out = c.run('k9 start 2')
    expect('LEVEL 2: Domino' in out, 'L2 starts', out)
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L2: doing nothing does not win', out)

    # wrong: act without predicting
    c.run('sed -i s/v1/v2/ /tmp/k9/lab/cache.conf; slmctl "restart cache"; sleep 2')
    out = c.run('k9 check')
    expect(result(out) == 'LOST', 'L2 wrong move: restarting without a prediction loses', out)

    # wrong: the "everything downstream restarts" prediction
    c.run('k9 restart >/dev/null')
    c.run('k9 predict cache web report')
    c.run('sed -i s/v1/v2/ /tmp/k9/lab/cache.conf; slmctl "restart cache"; sleep 2')
    out = c.run('k9 check')
    expect(result(out) == 'LOST' and 'report' in out, 'L2 wrong move: predicting the stateless dependent restarts loses', out)

    # wrong: restart the store (cache picks up v2, but the blast radius is too big)
    c.run('k9 restart >/dev/null')
    c.run('k9 predict store cache web audit')
    c.run('sed -i s/v1/v2/ /tmp/k9/lab/cache.conf; slmctl "restart store"; sleep 3')
    out = c.run('k9 check')
    expect(result(out) == 'LOST', 'L2 wrong move: restarting store (even with a correct prediction) loses', out)

    # win
    c.run('k9 restart >/dev/null')
    out = c.run('slmctl "usedby cache"')
    expect('web' in out and 'report' in out, 'L2: slmctl usedby cache lists web and report', out)
    c.run('k9 predict cache web')
    c.run('sed -i s/v1/v2/ /tmp/k9/lab/cache.conf; slmctl "restart cache"; sleep 2')
    out = c.run('k9 check')
    expect(result(out) == 'WIN', 'L2 winning move: predict {cache, web}, edit config, slmctl restart cache', out)
    gens = c.run('cat /tmp/k9/run/store.gen /tmp/k9/run/cache.gen /tmp/k9/run/web.gen /tmp/k9/run/report.gen /tmp/k9/run/audit.gen').split()
    expect(gens == ['1', '2', '2', '1', '1'], f'L2: slm restarted exactly cache and web (gens {gens})')


# ----------------------------------------------------------------------------- level 3
def level3(c):
    out = c.run('k9 start 3')
    expect('LEVEL 3: Gridlock' in out, 'L3 starts', out)
    out = c.run('pidin -F "%a %b %N %J %B" | grep -E " (ui|router|planner|relay) "')
    expect(out.count('REPLY') == 4, 'L3: pidin shows ui, router, planner, relay REPLY-blocked in a chain', out)
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L3: doing nothing does not win', out)

    for wrong in ('ui', 'router', 'relay'):
        c.run('k9 restart >/dev/null')
        c.run(f'kill -USR1 $(cat /tmp/k9/run/{wrong}.pid); sleep 1')
        out = c.run('k9 check')
        expect(result(out) == 'LOST', f'L3 wrong move: SIGUSR1 to {wrong} leaves ui blocked and loses', out)

    c.run('k9 restart >/dev/null')
    c.run('kill -9 $(cat /tmp/k9/run/driver.pid); sleep 1')
    out = c.run('k9 check')
    expect(result(out) == 'LOST', 'L3 wrong move: kill -9 driver (a casualty) loses', out)

    c.run('k9 restart >/dev/null')
    c.run('kill -USR1 $(cat /tmp/k9/run/planner.pid); sleep 1')
    out = c.run('k9 check')
    expect(result(out) == 'WIN', 'L3 winning move: one SIGUSR1 to planner (its server, relay, has a plain channel)', out)
    out = c.run('cat /tmp/k9/run/planner.log')
    expect('Interrupted function call' in out, 'L3: planner logged MsgSend -> EINTR (from the kernel)', out)


# ----------------------------------------------------------------------------- level 4
def level4(c):
    out = c.run('k9 start 4')
    expect('LEVEL 4: Borrowed Crown' in out, 'L4 starts', out)
    out = c.run('k9 send vault open')
    expect('REFUSED' in out and 'priority 10' in out, 'L4: a request sent at priority 10 is handled at 10 and refused', out)
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L4: a refused request does not win', out)

    c.run('k9 restart >/dev/null')
    c.run('slay -P 40 vault; sleep 1')
    out = c.run('k9 send vault open')
    expect('REFUSED' in out and 'priority 10' in out,
           'L4 wrong move: raising the vault itself to 40 does not help: a priority-10 request is still handled at 10', out)
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L4 wrong move: renicing the vault does not win', out)

    c.run('k9 restart >/dev/null')
    out = c.run('on -p 40 k9 send vault open')
    expect('OPEN' in out and 'priority 40' in out, 'L4: a request from a priority-40 client is handled at 40', out)
    out = c.run('k9 check')
    expect(result(out) == 'WIN', 'L4 winning move: on -p 40 k9 send vault open', out)
    out = c.run('cat /tmp/k9/run/vault.log')
    expect(re.search(r'sent at priority 40\): the kernel says my thread runs at priority 40 \(my idle priority: 10\)', out),
           'L4: the vault logged that the kernel ran it at 40 for a priority-40 sender, while idling at 10', out)


# ----------------------------------------------------------------------------- level 5
def level5(c):
    out = c.run('k9 start 5')
    expect('LEVEL 5: Two Owners' in out, 'L5 starts', out)
    out = c.run('cat /dev/k9/thermo')
    expect('STALE' in out, 'L5: /dev/k9/thermo reads STALE from thermod v1', out)
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L5: doing nothing does not win', out)

    c.run('slay thermod; sleep 3; thermod2 & sleep 4')
    out = c.run('k9 check')
    expect(result(out) == 'LOST', 'L5 wrong move: killing v1 first causes failed reads and loses', out)

    c.run('k9 restart >/dev/null')
    c.run('thermod2 & sleep 4')
    out = c.run('cat /dev/k9/thermo')
    expect('FRESH' in out, 'L5: with both registered, a new open() of the path reaches thermod2', out)
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L5: v2 serving but v1 still running is not yet a win', out)
    c.run('slay thermod; sleep 2')
    out = c.run('k9 check')
    expect(result(out) == 'WIN', 'L5 winning move: start thermod2, then retire thermod, zero failed reads', out)


# ----------------------------------------------------------------------------- level 6
def level6(c):
    out = c.run('k9 start 6')
    expect('LEVEL 6: Fire and Forget' in out, 'L6 starts', out)
    out = c.run('pidin -F "%a %b %N %J %B" | grep -E " alarm "')
    expect('REPLY' in out, 'L6: pidin shows the alarm REPLY-blocked on the logger', out)
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L6: doing nothing does not win', out)

    c.run('slmctl "restart alarm"; sleep 1')
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L6 wrong move: restarting the alarm with the same config does not win', out)

    c.run('sed -i s/notify=send/notify=pulse/ /tmp/k9/lab/alarm.conf; slmctl "restart alarm"; sleep 5')
    out = c.run('k9 check')
    expect(result(out) == 'WIN', 'L6 winning move: notify=pulse + slmctl restart alarm', out)

    c.run('k9 restart >/dev/null')
    c.run('slay -s KILL logger; sleep 2')
    out = c.run('k9 check')
    expect(result(out) == 'LOST', 'L6 wrong move: killing the logger loses', out)


# ----------------------------------------------------------------------------- level 7
def level7(c):
    out = c.run('k9 start 7')
    expect('LEVEL 7: No Ability' in out, 'L7 starts', out)
    out = c.run('cat /tmp/k9/run/porter.log')
    expect('Operation not permitted' in out and 'uid 100' in out, 'L7: porter as uid 100 gets EPERM for I/O privileges', out)
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L7: doing nothing does not win', out)

    c.run('slmctl "stop porter"; porter & sleep 3')
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET' and 'root' in out, 'L7 wrong move: running porter as root does not win', out)

    c.run('slay -s KILL porter; sleep 1; on -u 100:100 -A nonroot,allow,io -A nonroot,allow,setuid porter & sleep 3')
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET' and 'become root' in out, 'L7 wrong move: granting io plus setuid does not win', out)

    c.run('slay -s KILL porter; sleep 1; on -u 100:100 -A nonroot,allow,io porter & sleep 3')
    out = c.run('k9 check')
    expect(result(out) == 'WIN', 'L7 winning move: on -u 100:100 -A nonroot,allow,io porter', out)


# ----------------------------------------------------------------------------- level 8
def level8(c):
    out = c.run('k9 start 8')
    expect('LEVEL 8: Untrusted' in out, 'L8 starts', out)
    out = c.run('cat /proc/config | tr " " "\\n" | grep pathtrust')
    expect('pathtrust:1' in out, 'L8: the image runs with pathtrust on (procnto -qt)', out)
    out = c.run('cat /tmp/k9/run/plugins.log')
    expect('updater ran from /tmp/k9/lab/plugins/updater' in out, 'L8: the loader runs the planted program from /tmp', out)
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L8: doing nothing does not win', out)

    c.run('rm /tmp/k9/lab/plugins/updater; sleep 3')
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'L8 wrong move: deleting the planted file does not last (it is replanted)', out)

    c.run('k9 restart >/dev/null')
    c.run('slmctl "stop loader"; on -A deny,all,inherit,spawn loader & sleep 3')
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET' and 'trusted plugin' in out, 'L8 wrong move: denying spawn stops the trusted plugin too', out)

    c.run('k9 restart >/dev/null')
    c.run('slay intruder')
    out = c.run('k9 check')
    expect(result(out) == 'LOST', 'L8 wrong move: killing the intruder loses', out)

    c.run('k9 restart >/dev/null')
    c.run('slmctl "stop loader"; on -A deny,all,inherit,untrusted_exec loader & sleep 3')
    out = c.run('cat /tmp/k9/run/loader.log')
    expect('updater: Operation not permitted' in out, 'L8: without untrusted_exec, the kernel refuses the /tmp program (EPERM)', out)
    out = c.run('k9 check')
    expect(result(out) == 'WIN', 'L8 winning move: on -A deny,all,inherit,untrusted_exec loader', out)


# ----------------------------------------------------------------------------- edge cases
def rc(out):
    m = re.search(r'rc=(\d+)', out)
    return int(m.group(1)) if m else None


def edge(c):
    """Odd input and odd timing: the game must refuse clearly, never crash, and stay winnable."""
    c.run('k9 stop >/dev/null')
    c.run('rm -rf /tmp/k9/state')
    out = c.run('k9 check; echo rc=$?')
    expect('No level running' in out and rc(out) == 2, 'edge: k9 check with no level running says so (exit 2)', out)
    out = c.run('k9 bogus; echo rc=$?')
    expect("unknown command 'bogus'" in out and rc(out) == 2, 'edge: an unknown command is named as unknown, even with no level (exit 2)', out)
    for cmd in ('k9', 'k9 help'):
        out = c.run(f'{cmd}; echo rc=$?')
        expect('k9 start <n>' in out and rc(out) == 0, f'edge: `{cmd}` prints the command list', out)
    out = c.run('k9 intro; echo rc=$?')
    expect('Every piece on the board is a real QNX process' in out and rc(out) == 0, 'edge: k9 intro prints the welcome', out)
    out = c.run('k9 map; echo rc=$?')
    expect('No level running' in out and rc(out) == 2, 'edge: k9 map with no level running says so (exit 2)', out)
    out = c.run('k9 stop; echo rc=$?')
    expect('level stopped' in out and rc(out) == 0, 'edge: k9 stop with no level running is harmless', out)
    for bad in ('abc', '3x', '-1', '0', '""'):
        out = c.run(f'k9 start {bad}; echo rc=$?')
        expect('is not a level number' in out and rc(out) == 2, f'edge: k9 start {bad} is refused as not a level number', out)
    out = c.run('k9 start 99; echo rc=$?')
    expect('no level 99' in out and rc(out) == 2, 'edge: k9 start 99 is refused (no such level)', out)
    out = c.run('k9 start; echo rc=$?')
    expect('usage: k9 start' in out and rc(out) == 2, 'edge: k9 start with no number prints usage', out)

    # a damaged state file reads as "no level", and starting a level repairs it
    c.run('mkdir -p /tmp/k9/state; echo garbage > /tmp/k9/state/level')
    out = c.run('k9 check; echo rc=$?')
    expect('No level running' in out and rc(out) == 2, 'edge: a damaged level file reads as "no level running"', out)

    out = c.run('k9 start 1')
    expect('LEVEL 1: The Undying' in out, 'edge: k9 start 1 works after the damaged state', out)
    slm = c.run('cat /tmp/k9/run/slm.pid').strip()
    out = c.run('k9 brief')
    expect('LEVEL 1: The Undying' in out and 'Rules' in out, 'edge: k9 brief repeats the briefing', out)
    expect(re.search(r'beacon\s+\d+\s+1\s', c.run('k9 map -t')), 'edge: k9 map -t is the same as --table')
    out = c.run('k9 send; echo rc=$?')
    expect('usage: k9 send' in out and rc(out) == 2, 'edge: k9 send with no unit prints usage', out)

    # unknown or path-like unit names
    for bad in ('nosuch', '../../etc/passwd'):
        out = c.run(f'k9 send {bad} hi; echo rc=$?')
        expect('is not a unit of this level' in out and rc(out) == 2, f'edge: k9 send {bad} is refused (not a unit of this level)', out)
    out = c.run('k9 predict beacon; echo rc=$?')
    expect("doesn't ask for a prediction" in out and rc(out) == 2, 'edge: k9 predict on a level without predictions is refused', out)
    out = c.run('for i in 1 2 3 4 5 6; do k9 hint; done | tail -1')
    expect(re.search(r'hint (\d+)/\1', out), 'edge: asking for more hints than exist keeps showing the last one', out)

    # double kill: the second kill -9 hits a pid that is already gone
    c.run('P=$(cat /tmp/k9/run/beacon.pid); kill -9 $P; kill -9 $P 2>/dev/null; sleep 1')
    gen = c.run('cat /tmp/k9/run/beacon.gen').strip()
    expect(gen == '2', f'edge: after a double kill slm restarted beacon exactly once (gen {gen})')

    # kill during restart: SIGKILL beacon as fast as the shell can, then let slm settle
    c.run('i=0; while [ $i -lt 20 ]; do kill -9 $(cat /tmp/k9/run/beacon.pid) 2>/dev/null; i=$((i+1)); done; sleep 2')
    out = c.run('k9 map --table')
    expect(re.search(r'beacon\s+\d+\s+\d+\s+\w+\s+slm\b', out), 'edge: after 20 rapid kills during restarts, slm still brings beacon back', out)
    expect(c.run('cat /tmp/k9/run/slm.pid').strip() == slm, 'edge: slm itself survived the kill storm (same pid)')
    out = c.run('k9 check')
    expect(result(out) == 'NOT YET', 'edge: the kill storm does not win', out)
    c.run('slmctl "stop beacon"')
    out = c.run('k9 check')
    expect(result(out) == 'WIN', 'edge: the level is still winnable after the storm (slmctl "stop beacon")', out)

    # restart-budget exhaustion: kill beacon more often than slm's -R 1000/min allows, so slm gives up.
    # slmctl then shows the same INACTIVE DEAD as after "stop beacon"; the win must still be refused.
    c.run('k9 restart >/dev/null')
    slm = c.run('cat /tmp/k9/run/slm.pid').strip()
    c.run('i=0; while [ $i -lt 3000 ]; do kill -9 $(cat /tmp/k9/run/beacon.pid) 2>/dev/null; i=$((i+1)); done; sleep 2', timeout=300)
    out = c.run('slmctl "listall -v" | grep beacon')
    expect('INACTIVE' in out, 'edge: 3000 kills exhaust slm\'s restart budget (slmctl: beacon INACTIVE)', out)
    expect(c.run('cat /tmp/k9/run/slm.pid').strip() == slm, 'edge: slm itself is still alive after giving up (same pid)')
    out = c.run('k9 check; echo rc=$?')
    expect(result(out) == 'NOT YET' and 'slm gave up on it' in out and rc(out) == 1,
           'edge: slm giving up is not a win: k9 check says NOT YET and names why', out)
    out = c.run('k9 restart >/dev/null; k9 map --table')
    expect(re.search(r'beacon\s+\d+\s+1\s', out), 'edge: k9 restart brings beacon back after slm gave up (gen 1)', out)

    # L2's prediction refuses a name that is not a unit, and records nothing
    c.run('k9 start 2 >/dev/null')
    out = c.run('k9 predict cache nosuch; echo rc=$?')
    expect("'nosuch' is not a unit of this level" in out and rc(out) == 2, 'edge: k9 predict with an unknown unit is refused', out)
    out = c.run('k9 predict')
    expect('prediction: (none)' in out, 'edge: ...and no prediction was recorded', out)
    out = c.run('k9 stream /nonexistent/dir/x --once; echo rc=$?')
    expect('k9 stream: /nonexistent/dir/x' in out and rc(out) == 1, 'edge: k9 stream to a path that cannot be opened fails cleanly', out)
    c.run('k9 stop')


LEVELS = {'1': level1, '2': level2, '3': level3, '4': level4, '5': level5, '6': level6, '7': level7, '8': level8, 'edge': edge}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('image', nargs='?', default='build/kill9.ifs')
    ap.add_argument('-k', action='append', help="only these levels (1-8, or 'edge' for the edge cases)")
    ap.add_argument('-v', action='store_true', help='stream the console')
    ap.add_argument('--record', metavar='DIR', help="save each level's live-view frames (QEMU 2nd serial) to DIR/level<N>.k9")
    a = ap.parse_args()
    todo = a.k or list(LEVELS)
    log = open('build/test-console.log', 'w')
    # One boot per level: each VM run stays short, and the global QEMU lock is released in between
    # so other projects on this machine can use QEMU too.
    for k in todo:
        print(f'== level {k}' if k != 'edge' else '== edge cases', flush=True)
        extra = []
        if a.record:
            os.makedirs(a.record, exist_ok=True)
            extra = ['-serial', f'file:{a.record}/level{k}.k9']
        with Console(a.image, log=log, extra=extra) as c:
            c.run('export K9_COLOR=0')
            LEVELS[k](c)
    ok = sum(1 for r in RESULTS if r[0])
    print(f'\n{ok}/{len(RESULTS)} checks passed  (console log: build/test-console.log)')
    sys.exit(0 if ok == len(RESULTS) else 1)


if __name__ == '__main__':
    main()
