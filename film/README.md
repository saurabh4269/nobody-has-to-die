# Nobody Has To Die: demo film v2 (made under the earlier name, kill -9: The Game)

`kill9-film_v2.mp4`: 2:18, 1920x1080, H.264 + AAC 48 kHz. Rendered by `tools/video/render.py` from the
recorded takes in `ui/takes/`. The edit list is `tools/video/edl.json` and the plan is `docs/video-plan.md`.
Full audit of what is real, scripted and added: `docs/video-AUDIT.md`.

## Upload description (paste into YouTube)

Nobody Has To Die is a puzzle game where every piece is a real QNX 8.0 process, and kill -9 is never
the answer. You win by finding out who owns a process and who is waiting on whom. It ships with
a step-by-step codelab.

Disclosures:
- The voice-over is AI text-to-speech (Azure OpenAI gpt-4o-mini-tts). There is no music.
- Commands were typed by a script at human pace. Takes come from four separate QEMU boots and are joined, and
  one frame is held under the mid-film line.
- All console and live-view output is real output of the game on QNX 8.0 in QEMU x86_64.
- The driver, sensor, vault and thermod units, and thermod's temperature readings, are simulated game stand-ins.
