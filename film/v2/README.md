# Nobody Has To Die: film v2 (final cut)

- **Film:** `nobody-has-to-die.mp4` (110.9 s, 1080p30, −14.0 LUFS). Captions: `nobody-has-to-die.srt`.
- **Checks:** `AUDIT.md` (claims → sources, first 10 s, loudness, QC rounds), `transcript-check.md`, `contact-sheet.jpg`.
- **Upload text:** `UPLOAD.md`.
- Director's drafts: `BRIEF.md`, `SCRIPT.md`, `LOOK.md`, `VOICE.md`, `AUDIT-PLAN.md`. The final words are in `vo/script.txt`, and the final
  timing is in `remotion/src/nhtd/data.ts`. These differ from SCRIPT.md: the cold open was tightened to 10 s, the film runs about 111 s, and the count is 98/98.

## Rebuild

```sh
tools/capture.sh                       # garden shots from the real replays -> remotion/public/nhtd/clips/*.mp4 (headless)
python3 tools/cast2json.py ../../ui/takes/B-gridlock.cast remotion/public/nhtd/console-b.json --from 5 --to 48 --last 16
# voice: vo/script.txt -> vo_seed23/ (el.py tts --voice ucgJ8SdlW1CZr9MIm8BP --stability 0 --seed 23), then atempo 1.07 -> vo_final/
# sfx/music: audio/sfx.txt + audio/music.log prompts, levelled into remotion/public/nhtd/audio/
cd ../../../.. && shared/video/prajna/render.sh -b burst -c 16 -p projects/kill9/film/v2/remotion NobodyHasToDie projects/kill9/film/v2/renders/nhtd_rN.mp4
python3 tools/mixcheck.py nobody-has-to-die.mp4 renders/mix_final   # transcribe every line from the final mix
```

`remotion/node_modules` is a symlink to `shared/video/remotion/node_modules` (same lockfile).
Previous cut kept: `renders/nhtd_r2.mp4` (r1 deleted to save disk; its mix check is in `renders/mix_r1/`).
