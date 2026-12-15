#!/usr/bin/env python3
"""Drive the kill -9 image in QEMU like a player at the serial console.

Library:   with Console('build/kill9.ifs') as c:  out = c.run('k9 start 1')
CLI:       qnxplay.py build/kill9.ifs 'cmd1' 'cmd2' ...    (prints each command's output)

The serial console is QEMU's stdio. Each command is followed by an echo of a unique marker so we
know exactly where its output ends. Takes a host-wide lock (/tmp/qnx-qemu.lock) so only one QEMU runs at a time
(one VM at a time on this Mac).
"""
import fcntl, os, re, select, subprocess, sys, time

LOCK = '/tmp/qnx-qemu.lock'
ANSI = re.compile(r'\x1b\[[0-9;]*[A-Za-z]')


class Console:
    def __init__(self, image, mem='1024', boot_timeout=40, prompt='k9:', log=None, extra=()):
        self.image, self.mem, self.boot_timeout, self.prompt = image, mem, boot_timeout, prompt
        self.log = log
        self.extra = list(extra)
        self.buf = b''
        self.n = 0
        self.transcript = []

    def __enter__(self):
        self.lockf = open(LOCK, 'w')
        fcntl.flock(self.lockf, fcntl.LOCK_EX)
        cmd = ['qemu-system-x86_64', '-cpu', 'max', '-m', self.mem, '-smp', '2', '-display', 'none',
               '-serial', 'stdio', '-no-reboot', '-net', 'none', '-kernel', self.image] + self.extra
        self.p = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        os.set_blocking(self.p.stdout.fileno(), False)
        self._read_until(self.prompt.encode(), self.boot_timeout)
        self.boot_text = self._take()
        return self

    def __exit__(self, *a):
        try:
            self.p.kill()
            self.p.wait(5)
        finally:
            fcntl.flock(self.lockf, fcntl.LOCK_UN)
            self.lockf.close()

    def _pump(self, timeout):
        r, _, _ = select.select([self.p.stdout], [], [], timeout)
        if r:
            chunk = self.p.stdout.read() or b''
            if self.log:
                self.log.write(chunk.decode(errors='replace'))
                self.log.flush()
            self.buf += chunk
            return bool(chunk)
        return False

    def _read_until(self, needle, timeout):
        end = time.time() + timeout
        while needle not in self.buf:
            if time.time() > end:
                raise TimeoutError(f'timed out waiting for {needle!r}; tail:\n' + self.buf[-2000:].decode(errors='replace'))
            if self.p.poll() is not None:
                self._pump(0.1)
                raise RuntimeError('QEMU exited; tail:\n' + self.buf[-2000:].decode(errors='replace'))
            self._pump(0.2)
        i = self.buf.index(needle) + len(needle)
        return i

    def _take(self, upto=None):
        upto = len(self.buf) if upto is None else upto
        out, self.buf = self.buf[:upto], self.buf[upto:]
        return out.decode(errors='replace')

    def send(self, line):
        self.p.stdin.write(line.encode() + b'\r')
        self.p.stdin.flush()

    def run(self, cmd, timeout=60):
        """Type cmd, return its output (ANSI stripped, echo removed)."""
        self.n += 1
        mark = f'__K9DONE{self.n}__'
        # The marker is built from two halves so the echoed command line never contains it whole.
        self.send(f"{cmd}; echo __K9DO''NE{self.n}__ rc=$?")
        i = self._read_until(f'{mark} rc='.encode(), timeout)
        end = time.time() + 5
        while b'\n' not in self.buf[i:] and time.time() < end:
            self._pump(0.1)
        j = self.buf.index(b'\n', i) + 1 if b'\n' in self.buf[i:] else len(self.buf)
        raw = self._take(j)
        text = ANSI.sub('', raw).replace('\r', '')
        lines = text.split('\n')
        # drop the echoed command line(s) and the marker line
        body = [l for l in lines if mark not in l and '__K9DO' not in l]
        rc = int(re.search(rf'{mark} rc=(\d+)', text).group(1))
        out = '\n'.join(body).strip('\n')
        self.transcript.append((cmd, out, rc))
        self.rc = rc
        return out


if __name__ == '__main__':
    image, cmds = sys.argv[1], sys.argv[2:]
    with Console(image) as c:
        for cmd in cmds:
            try:
                out = c.run(cmd, timeout=90)
            except TimeoutError as e:
                print(f'### {cmd}   TIMEOUT\n{e}\n', flush=True)
                break
            print(f'### {cmd}   (rc={c.rc})\n{out}\n', flush=True)
