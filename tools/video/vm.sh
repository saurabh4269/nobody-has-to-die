#!/usr/bin/env bash
# Runs on a burst VM:  burst run -s d16 -t 60 --foundry -i build/video-in -o build/video -- 'bash $IN/video-in/tools/video/vm.sh'
set -euo pipefail
cd /work
python3 -m venv /work/venv && . /work/venv/bin/activate
pip install -q playwright==1.48.0 markdown==3.7
python -m playwright install chromium >/dev/null
sudo -E env "PATH=$PATH" python -m playwright install-deps chromium >/dev/null 2>&1 || python -m playwright install-deps chromium >/dev/null
mkdir -p /work/bin
curl -fsSL -o /work/bin/agg https://github.com/asciinema/agg/releases/download/v1.5.0/agg-x86_64-unknown-linux-gnu
chmod +x /work/bin/agg
export PATH=/work/bin:$PATH
agg --version
fc-list | grep -c "Noto Sans Mono" || true
python "$IN/video-in/tools/video/render.py"
