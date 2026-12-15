#!/usr/bin/env python3
"""Serve the garden with the existing k9view serial reader and SSE handler."""
import argparse
import importlib.util
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import sys
from threading import Thread
from urllib.parse import urlsplit

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("k9view", HERE.parents[1] / "tools/k9view/k9view.py")
k9 = importlib.util.module_from_spec(spec)
sys.dont_write_bytecode = True
spec.loader.exec_module(k9)


class GardenHandler(SimpleHTTPRequestHandler):
    def do_GET(self):
        path = urlsplit(self.path).path
        if path in ("/events", "/state"):
            self.path = path
            return k9.Handler.do_GET(self)
        if self.path == "/":
            self.send_response(302)
            self.send_header("Location", "/index.html?live" + ("&recorded" if self.server.recorded else ""))
            self.end_headers()
            return
        super().do_GET()

    def log_message(self, *_):
        pass


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--serial", default="127.0.0.1:5590")
    parser.add_argument("--port", type=int, default=5591)
    parser.add_argument("--replay", type=Path)
    parser.add_argument("--at", type=float)
    parser.add_argument("--once", action="store_true")
    args = parser.parse_args()
    server = ThreadingHTTPServer(("127.0.0.1", args.port), partial(GardenHandler, directory=HERE))
    server.recorded = bool(args.replay)
    if args.replay:
        if not args.replay.is_file():
            parser.error("recorded take does not exist")
        reader = Thread(target=k9.replay, args=(args.replay, not args.once, args.at))
    else:
        host, port = args.serial.rsplit(":", 1)
        reader = Thread(target=k9.serial_reader, args=(host, int(port)))
    reader.daemon = True
    reader.start()
    print(f"Critter garden at http://127.0.0.1:{args.port}/", flush=True)
    with server:
        server.serve_forever()


if __name__ == "__main__":
    main()
