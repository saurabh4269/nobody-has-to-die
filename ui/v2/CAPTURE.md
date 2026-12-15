# Filming Critter garden

Run the commands from the root of the kill9 repository. Open `ui/v2/index.html` for the offline garden. It opens on Gridlock. Select the puzzle name in the top right to choose a recorded scene. The play button continues its original take. Click a critter or focus it and press Enter to highlight its threads.

## Reshoot a still

Each command writes a 1920 × 1080 PNG into [screenshots](screenshots/). The camera uses a 1× device scale, local fonts, the original guest frame and reduced motion. The capture script uses `uv`, Playwright and installed Chrome. With Playwright Chromium installed, append `--browser chromium`.

| Level | Frame | Command |
| --- | --- | --- |
| The Undying | Beacon supervised | `uv run ui/v2/capture.py undying-start` |
| The Undying | Fourth beacon generation | `uv run ui/v2/capture.py undying-respawn` |
| The Undying | Clean stop, won | `uv run ui/v2/capture.py undying-won` |
| Domino | Cache on v1 | `uv run ui/v2/capture.py domino-start` |
| Domino | Prediction includes report, lost | `uv run ui/v2/capture.py domino-lost` |
| Domino | Cache and web restarted, won | `uv run ui/v2/capture.py domino-won` |
| Gridlock | Four blocked callers | `uv run ui/v2/capture.py gridlock-blocked` |
| Gridlock | Driver casualty, lost | `uv run ui/v2/capture.py gridlock-lost` |
| Gridlock | One signal to planner, won | `uv run ui/v2/capture.py gridlock-won` |
| Borrowed Crown | Request handled at base priority | `uv run ui/v2/capture.py crown-refused` |
| Borrowed Crown | Sender’s priority inherited, won | `uv run ui/v2/capture.py crown-won` |
| Two Owners | Stale reading | `uv run ui/v2/capture.py owners-stale` |
| Two Owners | Both drivers online with fresh readings | `uv run ui/v2/capture.py owners-overlap` |
| Two Owners | Old driver retired, won | `uv run ui/v2/capture.py owners-won` |
| Fire and Forget | Alarm blocked on logger | `uv run ui/v2/capture.py pulses-blocked` |
| Fire and Forget | Logger receives pulses, won | `uv run ui/v2/capture.py pulses-won` |
| No Ability | I/O request refused | `uv run ui/v2/capture.py ability-denied` |
| No Ability | I/O granted and root refused, won | `uv run ui/v2/capture.py ability-won` |
| Untrusted | Loader ran the planted program | `uv run ui/v2/capture.py untrusted-ran` |
| Untrusted | Kernel refused the planted program, won | `uv run ui/v2/capture.py untrusted-won` |

Use `uv run ui/v2/capture.py all` for the full set. To stage a frame in a browser, append `?scene=gridlock-won` to the page URL, replacing the value with any ID above. `window.__k9ready` becomes true once the frame is displayed.

## Play a take for the film

Serve the repository on loopback.

```sh
python3 -m http.server 5593 --bind 127.0.0.1
```

Open this URL for the original Gridlock sequence, including both attempts.

```text
http://127.0.0.1:5593/ui/v2/index.html?replay=/ui/takes/B-gridlock.k9t
```

The page exposes `window.__k9t0` as the host playback origin used by the project’s film renderer. Add `&at=23` for a fixed position on the recording timeline. Keep the full viewport in frame so the objective, verdict and simulation disclosure stay visible. Use a named scene URL to start paused on its exact frame. Film rendering runs on the project’s Azure burst workflow.

## Connect a live guest

With the game running and its second serial port listening on loopback port 5590, start the garden host.

```sh
python3 ui/v2/serve.py
```

Open the printed address. The adapter serves these static assets and reuses the existing k9view serial reader and its `/events` and `/state` handlers. Its default HTTP port is 5591. A recorded stream can also travel through the same SSE handler.

```sh
python3 ui/v2/serve.py --port 5593 --replay ui/takes/B-gridlock.k9t --at 23
```

## Recording provenance

Takes A–D are the project’s QEMU serial recordings in [ui/takes](../takes/). The additional [Domino take](recordings/domino.k9t) came from the second serial port of the prebuilt `build/kill9.ifs` image. The first attempt predicted `cache web report`. The second predicted `cache web`. Both edited the cache config to v2, restarted cache through slm and ran `k9 check`.

[pack.py](pack.py) copies each frame and its host playback offset into [recordings.js](recordings.js) for offline use. Run `python3 ui/v2/pack.py` after replacing a source take. Each scene draws the live processes, kernel-derived poses, current waiting strings and caretaker links from the selected frame.
