#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["playwright>=1.50,<2"]
# ///
"""Reshoot a scene from its original recorded frame at 1920 by 1080."""
import argparse
from pathlib import Path

from playwright.sync_api import sync_playwright

HERE = Path(__file__).resolve().parent
page_url = (HERE / "index.html").as_uri()
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("scene", help="scene ID, 'list', or 'all'")
parser.add_argument("--browser", default="chrome", help="installed Playwright browser channel, e.g. chrome or chromium")
args = parser.parse_args()
with sync_playwright() as pw:
    browser = pw.chromium.launch(channel=args.browser, headless=True)
    page = browser.new_page(viewport={"width": 1920, "height": 1080}, device_scale_factor=1, reduced_motion="reduce")
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    page.goto(page_url)
    catalog = page.evaluate("scenes.map(s => s[0])")
    if args.scene == "list":
        print("\n".join(catalog))
    else:
        if args.scene != "all" and args.scene not in catalog:
            parser.error(f"Unknown scene {args.scene!r}. Use 'list' for the catalog.")
        out = HERE / "screenshots"
        out.mkdir(exist_ok=True)
        for name in catalog if args.scene == "all" else [args.scene]:
            page.goto(page_url + "?scene=" + name)
            page.wait_for_function("window.__k9ready && document.fonts.status === 'loaded'")
            page.evaluate("document.fonts.ready")
            page.locator("#friends .friend").first.wait_for()
            page.evaluate("Promise.all([...document.images].filter(i => i.src).map(i => i.decode()))")
            if errors:
                raise RuntimeError("\n".join(errors))
            page.screenshot(path=out / (name + ".png"), animations="disabled")
            print(out / (name + ".png"))
    browser.close()
