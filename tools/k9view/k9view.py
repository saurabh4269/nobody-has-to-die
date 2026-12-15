#!/usr/bin/env python3
"""Nobody Has To Die live view: renders the game running inside QEMU, in a browser (Critter Colony or Photon look).

The guest runs `k9 stream /dev/ser2`, which writes one JSON line ("K9 {...}") every half second to
QEMU's second serial port. Start QEMU with that port as a TCP server, e.g.
    -serial stdio -serial tcp:127.0.0.1:5590,server=on,wait=off
and this script connects to it, keeps the latest frame and serves:
    http://127.0.0.1:5591/          the live view, Critter Colony look (fun/index.html; redirects to /fun/)
    http://127.0.0.1:5591/photon    the same view, Photon look (index.html next to this file)
    http://127.0.0.1:5591/events    Server-Sent Events, one frame per message
    http://127.0.0.1:5591/state     the latest frame as JSON

Python standard library only.  Usage:  k9view.py [--serial HOST:PORT] [--port 5591] [--replay FILE [--at SECONDS] [--once]]
"""
import argparse, json, os, re, socket, threading, time
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler

HERE = os.path.dirname(os.path.abspath(__file__))
latest = {'frame': {'level': 0, 'waiting': True}, 'seq': 0}
cond = threading.Condition()


def publish(frame):
    with cond:
        latest['frame'] = frame
        latest['seq'] += 1
        cond.notify_all()


def feed_lines(lines):
    for line in lines:
        line = line.strip()
        i = line.find('K9 {')
        if i < 0:
            continue
        try:
            publish(json.loads(line[i + 3:]))
        except json.JSONDecodeError:
            pass


def serial_reader(host, port):
    while True:
        try:
            with socket.create_connection((host, port), timeout=5) as s:
                s.settimeout(None)
                f = s.makefile('r', encoding='utf-8', errors='replace', newline='\n')
                feed_lines(f)
        except OSError:
            pass
        time.sleep(1)


def load_frames(path):
    """(time, line) pairs. A .k9t file (tests/film_takes.py) carries "<seconds>\t<K9 {...}>" lines;
    a raw capture has one frame per half second (the guest's stream cadence)."""
    out = []
    for n, l in enumerate(x for x in open(path) if 'K9 {' in x):
        t, _, rest = l.partition('\t')
        try:
            out.append((float(t), rest))
        except ValueError:
            out.append((n * 0.5, l))
    return out


def replay(path, loop=True, at=None):
    frames = load_frames(path)
    if at is not None:              # freeze on the last frame at or before `at` seconds (screenshots)
        feed_lines([max((f for f in frames if f[0] <= at), default=frames[0])[1]])
        return
    while True:
        start = time.time()
        for t, l in frames:
            time.sleep(max(0.0, t - (time.time() - start)))
            feed_lines([l])
        if not loop:
            return
        time.sleep(2)


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def do_GET(self):
        if self.path == '/':
            # Critter Colony is the default look; Photon stays at /photon.
            self.send_response(302)
            self.send_header('Location', '/fun/')
            self.send_header('Content-Length', '0')
            self.end_headers()
        elif self.path in ('/photon', '/photon/', '/index.html', '/fun', '/fun/', '/fun/index.html'):
            page = 'fun/index.html' if self.path.startswith('/fun') else 'index.html'
            body = open(os.path.join(HERE, page), 'rb').read()
            self.send_response(200)
            self.send_header('Content-Type', 'text/html; charset=utf-8')
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        elif re.fullmatch(r'/fun/img/[\w.-]+\.png', self.path) and os.path.isfile(os.path.join(HERE, self.path[1:])):
            # the optional "Critter Colony" theme's pictures
            body = open(os.path.join(HERE, self.path[1:]), 'rb').read()
            self.send_response(200)
            self.send_header('Content-Type', 'image/png')
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        elif self.path == '/state':
            body = json.dumps(latest['frame']).encode()
            self.send_response(200)
            self.send_header('Content-Type', 'application/json')
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        elif self.path == '/events':
            self.send_response(200)
            self.send_header('Content-Type', 'text/event-stream')
            self.send_header('Cache-Control', 'no-cache')
            self.end_headers()
            seen = -1
            try:
                while True:
                    with cond:
                        cond.wait_for(lambda: latest['seq'] != seen, timeout=15)
                        seen, frame = latest['seq'], latest['frame']
                    self.wfile.write(b'data: ' + json.dumps(frame).encode() + b'\n\n')
                    self.wfile.flush()
            except (BrokenPipeError, ConnectionResetError):
                pass
        else:
            self.send_error(404)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--serial', default='127.0.0.1:5590', help='QEMU serial TCP server carrying k9 stream')
    ap.add_argument('--port', type=int, default=5591)
    ap.add_argument('--replay', help='replay K9 lines from a file (.k9 capture or .k9t take) instead of QEMU')
    ap.add_argument('--at', type=float, help='with --replay: show only the frame at this many seconds')
    ap.add_argument('--once', action='store_true', help='with --replay: play once, do not loop')
    a = ap.parse_args()
    if a.replay:
        threading.Thread(target=replay, args=(a.replay, not a.once, a.at), daemon=True).start()
    else:
        host, port = a.serial.rsplit(':', 1)
        threading.Thread(target=serial_reader, args=(host, int(port)), daemon=True).start()
    print(f'kill -9 live view: http://127.0.0.1:{a.port}/', flush=True)
    ThreadingHTTPServer(('127.0.0.1', a.port), Handler).serve_forever()


if __name__ == '__main__':
    main()
