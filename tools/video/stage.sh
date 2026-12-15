#!/usr/bin/env bash
# Stage the inputs the film renderer needs into build/video-in (then run tools/video/vm.sh on a burst VM).
set -euo pipefail
cd "$(dirname "$0")/../.."
rm -rf build/video-in
mkdir -p build/video-in/build/takes build/video-in/tools build/video-in/results build/video-in/codelab
cp ui/takes/*.cast ui/takes/*.k9t build/video-in/build/takes/
cp -R tools/video tools/k9view build/video-in/tools/
cp results/test-run.txt build/video-in/results/
cp -R codelab/kill9-process-puzzles build/video-in/codelab/
find build/video-in -name '__pycache__' -prune -exec rm -rf {} +
echo "staged: $(find build/video-in -type f | wc -l) files"
