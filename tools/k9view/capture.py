#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["playwright>=1.50,<2"]
# ///
"""Re-shoot ui/screenshots/ (Photon look) and ui/screenshots/fun/ (Critter Colony) from the recorded
takes in ui/takes/, in a headless browser at 1280x800.

    uv run tools/k9view/capture.py            # all 12
    uv run tools/k9view/capture.py 2 fun/2    # only these

Each shot is a page opened with ?replay=<take>&at=<seconds>: the frames recorded from QEMU up to that
moment. 7-console-board-gridlock.png is a console capture and is not made here.
"""
import functools, http.server, sys, threading
from pathlib import Path

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]
SHOTS = {  # name: (take, seconds into it)
    '1-undying-respawned': ('A-undying', 20),
    '2-gridlock-blocked-chain': ('B-gridlock', 12),
    '3-gridlock-lost-after-kill9': ('B-gridlock', 23),
    '4-gridlock-won-one-sigusr1': ('B-gridlock', 48),
    '5-undying-won': ('A-undying', 44),
    '6-pulses-alarm-blocked': ('C-crown-owners-pulses', 41),
}
FUN_AT = {'1-undying-respawned': 17.5, '4-gridlock-won-one-sigusr1': 47}  # moments that catch a speech bubble


def jobs():
    for name, (take, at) in SHOTS.items():
        yield name[0], 'tools/k9view/index.html', take, at, f'ui/screenshots/{name}.png'
        yield 'fun/' + name[0], 'tools/k9view/fun/index.html', take, FUN_AT.get(name, at), f'ui/screenshots/fun/{name}.png'


def main():
    want = set(sys.argv[1:])
    class Quiet(http.server.SimpleHTTPRequestHandler):
        def log_message(self, *a):
            pass
    handler = functools.partial(Quiet, directory=str(ROOT))
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), handler)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    base = f'http://127.0.0.1:{srv.server_port}'
    with sync_playwright() as pw:
        browser = pw.chromium.launch(channel='chrome', headless=True)
        page = browser.new_page(viewport={'width': 1280, 'height': 800}, device_scale_factor=1)
        errors = []
        page.on('pageerror', lambda e: errors.append(str(e)))
        for key, html, take, at, out in jobs():
            if want and key not in want:
                continue
            page.goto(f'{base}/{html}?replay=/ui/takes/{take}.k9t&at={at}')
            page.wait_for_load_state('networkidle')
            page.evaluate('document.fonts.ready')
            page.wait_for_timeout(1200)   # cables are re-drawn once the layout settles
            if errors:
                raise RuntimeError(f'{key}: ' + '\n'.join(errors))
            page.screenshot(path=str(ROOT / out))
            print(out)
        browser.close()
    srv.shutdown()


if __name__ == '__main__':
    main()
