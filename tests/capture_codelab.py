#!/usr/bin/env python3
"""Capture the real console output of every command the codelab tells the reader to type.

Boots the image once per level, types the codelab's commands in order, and writes
codelab/transcripts/level<N>.txt. The codelab's "expected output" blocks are copied from these
files, so they show what QNX 8.0 really printed (PIDs differ from run to run).

Run:  python3 tests/capture_codelab.py [build/kill9.ifs] [-k N ...]
"""
import argparse, os, sys
sys.path.insert(0, os.path.dirname(__file__))
from qnxplay import Console

STEPS = {
    '0': ['k9 levels', 'pidin -F "%a %b %N %J" | head -12'],
    '1': [
        'k9 start 1',
        'k9 map',
        'kill -9 $(cat /tmp/k9/run/beacon.pid)',
        'k9 map --table',
        'pidin -p beacon -F "%a %e %N %J"; pidin -F "%a %N" | grep slm',
        'cat /tmp/k9/lab/slm.xml',
        "slog2info | grep beacon | tail -3 | sed 's/.*slm: /slm: /'",   # message text only: no timestamps on screen
        'slmctl "listall -v"',
        'k9 check',
        'slmctl "stop beacon"',
        'slmctl "listall -v"',
        'k9 check',
    ],
    '2': [
        'k9 start 2',
        'k9 map',
        'cat /tmp/k9/lab/slm.xml',
        'slmctl "usedby cache"',
        'k9 predict cache web',
        'sed -i s/v1/v2/ /tmp/k9/lab/cache.conf; cat /tmp/k9/lab/cache.conf',
        'slmctl "restart cache"; sleep 2',
        'k9 map',
        'k9 check',
    ],
    '3': [
        'k9 start 3',
        'k9 map',
        'pidin -F "%a %b %N %J %B" | grep -E " (ui|router|planner|relay|driver) "',
        'cat /tmp/k9/run/relay.log',
        'kill -USR1 $(cat /tmp/k9/run/planner.pid); sleep 1',
        'k9 map',
        'cat /tmp/k9/run/planner.log',
        'k9 check',
    ],
    '4': [
        'k9 start 4',
        'k9 send vault open',
        'on -p 40 k9 send vault open & sleep 1; pidin -p vault -F "%a %b %N %p %J"; wait',
        'cat /tmp/k9/run/vault.log',
        'k9 check',
    ],
    '5': [
        'k9 start 5',
        'cat /dev/k9/thermo',
        'ls -l /dev/k9',
        'k9 map',
        'thermod2 & sleep 3',
        'cat /dev/k9/thermo',
        'k9 map',
        'slay thermod; sleep 2',
        'cat /tmp/k9/run/display.log',
        'k9 check',
    ],
    '6': [
        'k9 start 6',
        'k9 map',
        'pidin -F "%a %b %N %J %B" | grep -E " (sensor|alarm|logger) "',
        'cat /tmp/k9/lab/alarm.conf',
        'sed -i s/notify=send/notify=pulse/ /tmp/k9/lab/alarm.conf; slmctl "restart alarm"; sleep 5',
        'pidin -F "%a %b %N %J %B" | grep -E " (sensor|alarm|logger) "',
        'k9 map',
        'k9 check',
    ],
    '7': [
        'k9 start 7',
        'cat /tmp/k9/run/porter.log',
        'cat /tmp/k9/lab/slm.xml',
        'slmctl "stop porter"; porter & sleep 3',
        'k9 check',
        'slay -s KILL porter; on -u 100:100 -A nonroot,allow,io porter & sleep 3',
        'cat /tmp/k9/run/porter.log',
        'k9 check',
    ],
    '8': [
        'k9 start 8',
        'cat /proc/config | tr " " "\\n" | grep pathtrust',
        'k9 map',
        'cat /tmp/k9/run/plugins.log',
        'ls -l /tmp/k9/lab/plugins',
        'slmctl "stop loader"; on -A deny,all,inherit,untrusted_exec loader & sleep 3',
        'cat /tmp/k9/run/loader.log',
        'k9 check',
    ],
    'live': [
        'k9 start 3 >/dev/null',
        'k9 stream - --once',
    ],
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('image', nargs='?', default='build/kill9.ifs')
    ap.add_argument('-k', action='append')
    a = ap.parse_args()
    os.makedirs('codelab/transcripts', exist_ok=True)
    for k in (a.k or list(STEPS)):
        with Console(a.image) as c:
            c.run('export K9_COLOR=0')
            with open(f'codelab/transcripts/level{k}.txt', 'w') as f:
                for cmd in STEPS[k]:
                    out = c.run(cmd, timeout=90)
                    f.write(f'k9:/tmp# {cmd}\n{out}\n\n')
        print(f'level {k}: captured {len(STEPS[k])} commands', flush=True)


if __name__ == '__main__':
    main()
