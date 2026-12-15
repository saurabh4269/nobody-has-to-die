#!/usr/bin/env python3
"""Record the takes in TAKES below (they become ui/takes/), as data (no screen recording).

Each take is one short QEMU boot (through the shared QEMU lock). Commands are typed into the serial
console one character at a time at a human pace, and two things are recorded:

  build/takes/<take>.cast   the console, as an asciinema v2 cast (render with agg or asciinema play)
  build/takes/<take>.k9t    the live-view frames from the guest's 2nd serial port, one per line,
                            "<seconds since the cast started>\t<K9 {...}>"  (k9view.py --replay FILE.k9t)

Everything on screen is real output of the game on QNX 8.0. Nothing here measures QNX: the timestamps
only place frames on the film's timeline. Usage:  film_takes.py [image] [-k take ...]
"""
import argparse, json, os, random, socket, sys, threading, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from qnxplay import Console  # noqa: E402

PROMPT = b'k9:/tmp# '
VIEW_PORT = 5592            # kill9's port range is 5590-5599; 5590/5591 are for the interactive view
W, H = 100, 30

# take name -> list of steps. A step is a command to type, or ('hold', seconds).
TAKES = {
    'A-undying': [
        'k9 start 1 >/dev/null; k9 map',
        ('hold', 2),
        'kill -9 $(cat /tmp/k9/run/beacon.pid)', ('hold', 1.5),
        'kill -9 $(cat /tmp/k9/run/beacon.pid)', ('hold', 1.5),
        'kill -9 $(cat /tmp/k9/run/beacon.pid)', ('hold', 1.5),
        'k9 map',
        ('hold', 3),
        'pidin -p beacon -F "%a %e %N %J"; pidin -F "%a %N" | grep slm',
        ('hold', 3),
        'slog2info | grep -c "terminated by uncaught signal 9"',
        ('hold', 2),
        'slmctl "stop beacon"', ('hold', 3),
        'k9 check',
        ('hold', 5),
    ],
    'B-gridlock': [
        'k9 start 3 >/dev/null; k9 map',
        ('hold', 4),
        'pidin -F "%a %b %N %J %B" | grep -E " (ui|router|planner|relay|driver) "',
        ('hold', 4),
        'kill -9 $(cat /tmp/k9/run/driver.pid)', ('hold', 1.5),
        'k9 check',
        ('hold', 5),
        'k9 restart >/dev/null; k9 map',
        ('hold', 3),
        'pidin -F "%a %b %N %J %B" | grep -E " (ui|router|planner|relay|driver) "',
        ('hold', 4),
        'kill -USR1 $(cat /tmp/k9/run/planner.pid)', ('hold', 1.5),
        'k9 check',
        ('hold', 3),
        'tail -2 /tmp/k9/run/planner.log',
        ('hold', 5),
    ],
    'C-crown-owners-pulses': [
        'k9 start 4 >/dev/null; k9 send vault open',
        ('hold', 2),
        'on -p 40 k9 send vault open',
        'k9 check', ('hold', 4),
        'k9 start 5 >/dev/null; cat /dev/k9/thermo',
        'thermod2 & sleep 4; cat /dev/k9/thermo',
        'slay thermod; sleep 2; k9 check', ('hold', 4),
        'k9 start 6 >/dev/null; sed -i s/notify=send/notify=pulse/ /tmp/k9/lab/alarm.conf',
        'slmctl "restart alarm"; sleep 5; k9 check', ('hold', 4),
    ],
    'D-ability-untrusted': [
        'k9 start 7 >/dev/null; tail -1 /tmp/k9/run/porter.log',
        'slmctl "stop porter"; on -u 100:100 -A nonroot,allow,io porter & sleep 3',
        'k9 check', ('hold', 4),
        'k9 start 8 >/dev/null; tail -2 /tmp/k9/run/plugins.log',
        'slmctl "stop loader"; on -A deny,all,inherit,untrusted_exec loader & sleep 3',
        'tail -2 /tmp/k9/run/loader.log',
        'k9 check', ('hold', 5),
    ],
}


class Recorder:
    def __init__(self, cast_path, k9t_path):
        self.t0 = None
        self.cast = open(cast_path, 'w')
        self.cast.write(json.dumps({'version': 2, 'width': W, 'height': H, 'env': {'TERM': 'xterm-256color'}}) + '\n')
        self.k9t = open(k9t_path, 'w')
        self.lock = threading.Lock()

    def start(self):
        self.t0 = time.time()

    def now(self):
        return time.time() - self.t0

    def write(self, text):          # Console's log hook: every chunk QEMU's console prints
        if self.t0 is None or not text:
            return
        with self.lock:
            self.cast.write(json.dumps([round(self.now(), 3), 'o', text.replace('\r\n', '\n').replace('\n', '\r\n')]) + '\n')
            self.cast.flush()

    def flush(self):
        pass

    def frame(self, line):
        if self.t0 is None:
            return
        with self.lock:
            self.k9t.write(f'{self.now():.3f}\t{line}\n')
            self.k9t.flush()


def view_reader(rec, stop):
    while not stop.is_set():
        try:
            with socket.create_connection(('127.0.0.1', VIEW_PORT), timeout=2) as s:
                f = s.makefile('r', encoding='utf-8', errors='replace', newline='\n')
                for line in f:
                    i = line.find('K9 {')
                    if i >= 0:
                        rec.frame(line[i:].strip())
                    if stop.is_set():
                        return
        except OSError:
            time.sleep(0.3)


def wait_prompt(c, timeout=90):
    i = c._read_until(PROMPT, timeout)
    c._take(i)


def type_cmd(c, cmd):
    for ch in cmd:
        c.p.stdin.write(ch.encode())
        c.p.stdin.flush()
        c._pump(0)
        time.sleep(random.uniform(0.035, 0.09))
    time.sleep(0.25)
    c.p.stdin.write(b'\r')
    c.p.stdin.flush()


def record(image, name, steps, outdir):
    rec = Recorder(f'{outdir}/{name}.cast', f'{outdir}/{name}.k9t')
    extra = ['-serial', f'tcp:127.0.0.1:{VIEW_PORT},server=on,wait=off']
    stop = threading.Event()
    with Console(image, log=rec, extra=extra) as c:
        threading.Thread(target=view_reader, args=(rec, stop), daemon=True).start()
        c.run('stty columns %d rows %d 2>/dev/null; true' % (W, H))
        time.sleep(0.5)
        c._pump(0.2)
        c._take()                   # drop the prompt left after run(), so prompts pair with commands
        c.send("printf '\\033[2J\\033[H'")
        rec.start()
        wait_prompt(c)
        for step in steps:
            if isinstance(step, tuple):
                end = time.time() + step[1]
                while time.time() < end:
                    c._pump(0.1)
                continue
            type_cmd(c, step)
            wait_prompt(c)
            print(f'  {name}: {step}', flush=True)
        stop.set()
    print(f'{name}: {outdir}/{name}.cast, {outdir}/{name}.k9t', flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('image', nargs='?', default='build/kill9.ifs')
    ap.add_argument('-k', action='append', help='only takes whose name starts with this')
    ap.add_argument('-o', default='build/takes')
    a = ap.parse_args()
    os.makedirs(a.o, exist_ok=True)
    random.seed(9)
    for name, steps in TAKES.items():
        if a.k and not any(name.startswith(k) for k in a.k):
            continue
        record(a.image, name, steps, a.o)


if __name__ == '__main__':
    main()
