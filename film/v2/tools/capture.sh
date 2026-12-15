#!/bin/bash
# Capture every garden shot for the film from the real ui/v2 replays (headless, virtual clock), then
# encode each shot to a near-lossless H.264 clip for Remotion. Run from anywhere.
set -eo pipefail
ROOT="$(cd "$(dirname "$0")/../../../../.." && pwd)"
cd "$ROOT"
CAP="node shared/video/capture/capture.mjs --root projects/kill9 --page ui/v2/index.html --format jpeg --quality 90 --quiet"
RAW="${RAW:-${TMPDIR:-/tmp}/kill9-frames}"
OUT=projects/kill9/film/v2/remotion/public/nhtd/clips
mkdir -p "$OUT" "$RAW"
A="replay=/ui/takes/A-undying.k9t"; B="replay=/ui/takes/B-gridlock.k9t"
# planner picked: label butter-yellow, only its two strings (router->planner, planner->relay) stay bright
PICK='#friends .friend:nth-child(3) .state{background:#ffdb8b} #strings .rope-group{opacity:.24} #strings .rope-group:nth-child(2),#strings .rope-group:nth-child(3){opacity:1}'
shot() { # name, then capture args
  local n="$1"; shift
  [ -f "$OUT/$n.mp4" ] && [ -z "$FORCE" ] && { echo "skip $n"; return; }
  rm -rf "$RAW/$n"; $CAP "$@" --out "$RAW/$n"
  ffmpeg -v error -y -framerate 30 -pattern_type glob -i "$RAW/$n/f_*.jpg" -c:v libx264 -preset medium -crf 12 -pix_fmt yuv420p -g 15 "$OUT/$n.mp4"
  echo "done $n $(ls "$RAW/$n" | grep -c jpg) frames"
}
shot b_kill     --query "$B" --wait-selector "#stage" --start 17.0 --duration 6.0
shot b_rewind   --query "$B" --wait-selector "#stage" --start 3.5  --duration 18.0 --every 15
shot b_second   --query "$B" --wait-selector "#stage" --start 35.5 --duration 16.0
shot a_moment   --query "$A" --wait-selector "#stage" --start 2.6  --duration 5.0
shot a_respawn  --query "$A" --wait-selector "#stage" --start 6.0  --duration 21.0
shot a_won      --query "$A" --wait-selector "#stage" --start 35.0 --duration 9.5
shot b_chain    --query "$B" --wait-selector "#stage" --start 3.5  --duration 8.5
shot b_pick     --query "$B" --wait-selector "#stage" --start 8.0  --duration 7.5 --css "$PICK"
for s in domino-won crown-won owners-won pulses-won ability-won untrusted-won; do
  shot "s_$s" --query "scene=$s" --wait-selector "#friends .friend" --duration 2.5
done
shot s_gridlock-won --query "scene=gridlock-won" --wait-selector "#friends .friend" --duration 8
echo ALL DONE
