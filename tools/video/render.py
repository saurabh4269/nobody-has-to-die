#!/usr/bin/env python3
"""Render the kill -9 film from the recorded takes. Runs on a burst VM (tools/video/vm.sh), not on a laptop.

Inputs (under $IN/video-in, a copy of the repo subset):
  build/takes/<take>.cast   console of one QEMU boot (asciinema v2)
  build/takes/<take>.k9t    live-view frames of the same boot, same clock
  tools/k9view/index.html   the live view page (it has a ?replay= mode)
  tools/video/edl.json      the edit list (beats, times, voice-over lines, captions)
  results/test-run.txt      the real test summary (for the montage card)
  codelab/kill9-process-puzzles/kill9-process-puzzles.md + img/   (for the codelab shot)

Output ($OUT): kill9-film.mp4, the voice-over takes in both voices, and per-beat clips.
Everything on screen is real game output; the only additions are captions and the end card.
"""
import functools, http.server, json, os, re, shutil, subprocess, sys, textwrap, threading, time, urllib.error, urllib.request

IN = os.path.join(os.environ.get('IN', '/work/in'), 'video-in')
OUT = os.environ.get('OUT', '/work/out')
TMP = '/work/tmp'
FPS = 30
CW, CH = 1920, 1080
PANE_W, PANE_Y = 936, 64           # two panes side by side, captions below
BG = '0x22323a'
EDL = json.load(open(os.path.join(IN, 'tools/video/edl.json')))
os.makedirs(TMP, exist_ok=True)
os.makedirs(OUT, exist_ok=True)


def sh(cmd, **kw):
    print('+', cmd if isinstance(cmd, str) else ' '.join(cmd), flush=True)
    return subprocess.run(cmd, shell=isinstance(cmd, str), check=True, **kw)


def duration(path):
    r = subprocess.run(['ffprobe', '-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', path],
                       capture_output=True, text=True, check=True)
    return float(r.stdout.strip())


def font(bold=False):
    r = subprocess.run(['fc-match', '-f', '%{file}', 'Noto Sans:bold' if bold else 'Noto Sans'], capture_output=True, text=True)
    return r.stdout.strip()


# ---------------------------------------------------------------- static server for the pages
def serve():
    h = functools.partial(http.server.SimpleHTTPRequestHandler, directory=IN)
    h.log_message = lambda *a: None
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', 8765), h)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return 'http://127.0.0.1:8765'


def take_len(take):
    last = json.loads(open(f'{IN}/build/takes/{take}.cast').read().splitlines()[-1])[0]
    return last + 6.0          # every take ends with a hold of 4-5 s after the last prompt


# ---------------------------------------------------------------- console: agg
def render_console(take):
    out = f'{TMP}/console_{take}.mp4'
    if os.path.exists(out):
        return out
    gif = f'{TMP}/console_{take}.gif'
    sh(['agg', '--font-family', 'Noto Sans Mono,DejaVu Sans Mono', '--font-size', '26', '--line-height', '1.25',
        '--theme', 'monokai', '--idle-time-limit', '1000', '--fps-cap', str(FPS), '--last-frame-duration', '6',
        f'{IN}/build/takes/{take}.cast', gif])
    sh(['ffmpeg', '-y', '-v', 'error', '-i', gif, '-vf', f'fps={FPS},scale={PANE_W}:-2:flags=lanczos,format=yuv420p',
        '-c:v', 'libx264', '-crf', '14', '-preset', 'medium', out])
    return out


# ---------------------------------------------------------------- live view: screenshot the replay page
def render_view(take, base, browser):
    out = f'{TMP}/view_{take}.mp4'
    if os.path.exists(out):
        return out
    d = f'{TMP}/view_{take}'
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    page = browser.new_page(viewport={'width': 1280, 'height': 800})
    page.goto(f'{base}/tools/k9view/index.html?replay=/build/takes/{take}.k9t')
    page.wait_for_function('window.__k9t0 !== undefined', timeout=20000)
    t0 = page.evaluate('window.__k9t0') / 1000.0
    total = take_len(take)
    shots = []
    while True:
        t = time.time() - t0
        if t > total:
            break
        p = f'{d}/{len(shots):05d}.jpg'
        page.screenshot(path=p, type='jpeg', quality=93)
        shots.append((t, p))
    page.close()
    # concat with real durations; the first shot also covers t=0
    with open(f'{d}/list.txt', 'w') as f:
        for i, (t, p) in enumerate(shots):
            nxt = shots[i + 1][0] if i + 1 < len(shots) else total
            start = 0.0 if i == 0 else t
            f.write(f"file '{p}'\nduration {max(0.001, nxt - start):.4f}\n")
        f.write(f"file '{shots[-1][1]}'\n")
    print(f'{take}: {len(shots)} live-view frames over {total:.1f} s of take', flush=True)
    sh(['ffmpeg', '-y', '-v', 'error', '-f', 'concat', '-safe', '0', '-i', f'{d}/list.txt',
        '-vf', f'fps={FPS},scale={PANE_W}:-2:flags=lanczos,format=yuv420p', '-c:v', 'libx264', '-crf', '14', '-preset', 'medium', out])
    return out


# ---------------------------------------------------------------- one 1920x1080 track per take
def compose_take(take, console, view):
    out = f'{TMP}/split_{take}.mp4'
    if os.path.exists(out):
        return out
    total = take_len(take)
    f = font(True)
    label = lambda text, x: (f"drawtext=fontfile={f}:text='{text}':fontcolor=0xd5e4e8:fontsize=24:x={x}:y=24")
    fc = (f'color=c={BG}:s={CW}x{CH}:r={FPS}:d={total}[bg];'
          f'[0:v]tpad=stop_mode=clone:stop_duration={total}[c];[1:v]tpad=stop_mode=clone:stop_duration={total}[v];'
          f'[bg][c]overlay=16:{PANE_Y}:shortest=0[t];[t][v]overlay={CW - PANE_W - 16}:{PANE_Y}:shortest=0,'
          f"{label('QNX 8.0 serial console (QEMU)', 18)},{label('live view of the same boot', CW - PANE_W - 14)}[o]")
    sh(['ffmpeg', '-y', '-v', 'error', '-i', console, '-i', view, '-filter_complex', fc, '-map', '[o]', '-t', f'{total:.3f}',
        '-r', str(FPS), '-c:v', 'libx264', '-crf', '15', '-preset', 'medium', '-pix_fmt', 'yuv420p', out])
    return out


# ---------------------------------------------------------------- voice-over
def tts(text, voice, path):
    if os.path.exists(path):
        return path
    body = json.dumps({'model': 'gpt-4o-mini-tts', 'voice': voice, 'input': text,
                       'instructions': EDL['voice_instructions'], 'response_format': 'wav'}).encode()
    req = urllib.request.Request(os.environ['AZURE_FOUNDRY_OPENAI_V1'] + 'audio/speech', data=body,
                                 headers={'api-key': os.environ['AZURE_FOUNDRY_KEY'], 'content-type': 'application/json'})
    for attempt in range(4):
        try:
            data = urllib.request.urlopen(req, timeout=120).read()
            open(path, 'wb').write(data)
            return path
        except urllib.error.HTTPError as e:
            if e.code == 400 and voice != 'alloy':     # voice not offered by this deployment
                print(f'voice {voice} refused, using alloy', flush=True)
                return tts(text, 'alloy', path)
            print('tts retry', attempt, e, flush=True)
            time.sleep(5 * (attempt + 1))
        except Exception as e:      # rate limits, timeouts: back off and retry
            print('tts retry', attempt, e, flush=True)
            time.sleep(5 * (attempt + 1))
    raise SystemExit(f'TTS failed for: {text[:40]}')


# ---------------------------------------------------------------- stills and pages
def still_video(png, dur, out):
    sh(['ffmpeg', '-y', '-v', 'error', '-loop', '1', '-i', png, '-t', f'{dur:.3f}', '-r', str(FPS),
        '-vf', f'scale={CW}:{CH}:flags=lanczos,format=yuv420p', '-c:v', 'libx264', '-crf', '15', out])
    return out


def tests_card(browser):
    lines = [l.rstrip() for l in open(f'{IN}/results/test-run.txt') if l.strip()]
    lines = [l for l in lines if not re.search(r'\b\d+(\.\d+)?\s*(ms|s|sec|seconds)\b', l)]  # never any timing
    tail = lines[-12:]
    html = ('<html><body style="margin:0;background:#1d1f21;color:#c5c8c6;font:30px/1.45 \'Noto Sans Mono\',monospace;'
            'padding:70px 90px;box-sizing:border-box;width:1920px;height:1080px">'
            '<div style="color:#8abeb7;margin-bottom:24px">$ python3 tests/test_levels.py build/kill9.ifs</div>' +
            ''.join(f'<div>{l.replace("&", "&amp;").replace("<", "&lt;").replace("[PASS]", "<span style=color:#b5bd68>[PASS]</span>")}</div>' for l in tail) +
            '</body></html>')
    open(f'{TMP}/tests.html', 'w').write(html)
    page = browser.new_page(viewport={'width': CW, 'height': CH})
    page.goto(f'file://{TMP}/tests.html')
    page.screenshot(path=f'{TMP}/tests.png')
    page.close()
    return f'{TMP}/tests.png'


def codelab_scroll(browser, dur):
    import markdown
    md = open(f'{IN}/codelab/kill9-process-puzzles/kill9-process-puzzles.md').read()
    md = md.split('\n# ', 1)[1] if '\n# ' in md else md      # drop the claat metadata header
    md = '\n'.join(l for l in md.split('\n') if not l.startswith('Duration:'))   # claat reading-time lines
    body = markdown.markdown('# ' + md, extensions=['fenced_code', 'tables'])
    css = ('body{margin:0;background:#fff;font:20px/1.6 "Noto Sans",sans-serif;color:#202124}'
           '.page{max-width:1100px;margin:0 auto;padding:40px 60px}h1{font-size:40px}h2{font-size:32px;border-top:1px solid #ddd;padding-top:28px}'
           'pre{background:#263238;color:#eceff1;padding:16px 20px;border-radius:6px;font:17px/1.45 "Noto Sans Mono",monospace;white-space:pre-wrap}'
           'code{font-family:"Noto Sans Mono",monospace}img{max-width:100%;border:1px solid #ccc}'
           '.bar{position:sticky;top:0;background:#1a73e8;color:#fff;font:600 22px "Noto Sans";padding:16px 40px}')
    open(f'{IN}/codelab/kill9-process-puzzles/view.html', 'w').write(
        f'<html><head><meta charset="utf-8"><style>{css}</style></head><body><div class="bar">kill -9: Learn QNX by Solving Process Puzzles</div>'
        f'<div class="page">{body}</div></body></html>')
    page = browser.new_page(viewport={'width': 1600, 'height': 900}, device_scale_factor=1.2)
    page.goto(f'http://127.0.0.1:8765/codelab/kill9-process-puzzles/view.html')
    y0 = page.evaluate("[...document.querySelectorAll('h2')].find(h => h.textContent.includes('Gridlock')).offsetTop - 70")
    d = f'{TMP}/codelab'
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    n = int(dur * FPS)
    for i in range(n):                      # deterministic smooth scroll: one screenshot per output frame
        e = i / (n - 1)
        ease = e * e * (3 - 2 * e)
        page.evaluate(f'window.scrollTo(0, {y0 + ease * 700:.1f})')
        page.screenshot(path=f'{d}/{i:05d}.png')
    page.close()
    out = f'{TMP}/codelab.mp4'
    sh(['ffmpeg', '-y', '-v', 'error', '-framerate', str(FPS), '-i', f'{d}/%05d.png',
        '-vf', f'scale={CW}:{CH}:flags=lanczos,format=yuv420p', '-c:v', 'libx264', '-crf', '15', out])
    return out


def endcard(browser):
    page = browser.new_page(viewport={'width': CW, 'height': CH})
    page.goto('http://127.0.0.1:8765/tools/video/endcard.html')
    page.screenshot(path=f'{TMP}/endcard.png')
    page.close()
    return f'{TMP}/endcard.png'


# ---------------------------------------------------------------- beats
def cut(src, a, b, out):
    sh(['ffmpeg', '-y', '-v', 'error', '-ss', f'{a:.3f}', '-i', src, '-t', f'{b - a:.3f}', '-an', '-r', str(FPS),
        '-c:v', 'libx264', '-crf', '15', '-preset', 'medium', '-pix_fmt', 'yuv420p', out])
    return out


def concat(parts, out, audio=False):
    lst = out + '.txt'
    with open(lst, 'w') as f:
        f.writelines(f"file '{p}'\n" for p in parts)
    sh(['ffmpeg', '-y', '-v', 'error', '-f', 'concat', '-safe', '0', '-i', lst] +
       (['-c', 'copy'] if audio else ['-c:v', 'libx264', '-crf', '15', '-pix_fmt', 'yuv420p', '-an']) + [out])
    return out


def wrap(text, width):
    return '\n'.join(textwrap.wrap(text, width))


def finish_beat(beat, silent, vo_path, out):
    """Add voice-over (at vo_at), subtitles of the line, a caption, and freeze the last frame if the line runs long."""
    L = duration(silent)
    vo_at = beat.get('vo_at', 0.0)
    vo_len = duration(vo_path) if vo_path else 0.0
    D = max(L, vo_at + vo_len + 0.7) if vo_path else L
    fb, fr = font(True), font(False)
    filters = [f'tpad=stop_mode=clone:stop_duration={max(0.0, D - L) + 0.05:.3f}']
    y_cap = PANE_Y + 600 + 40
    if beat.get('vo'):
        big = beat.get('big')
        tf = f'{TMP}/sub_{beat["id"]}.txt'
        open(tf, 'w').write(wrap(beat['vo'], 34 if big else 78))
        size = 64 if big else 38
        filters.append(f"drawtext=fontfile={fb if big else fr}:textfile={tf}:fontcolor=white:fontsize={size}:line_spacing=14:"
                       f"x=(w-text_w)/2:y={y_cap + (30 if big else 50)}:box=1:boxcolor=black@0.85:boxborderw=22:"
                       f"enable='between(t,{vo_at:.2f},{vo_at + vo_len + 0.5:.2f})'")
    if beat.get('caption'):
        cf = f'{TMP}/cap_{beat["id"]}.txt'
        open(cf, 'w').write(beat['caption'])
        filters.append(f"drawtext=fontfile={fb}:textfile={cf}:fontcolor=0xffcc4d:fontsize=34:x=(w-text_w)/2:y={CH - 90}")
    vf = ','.join(filters)
    if vo_path:
        ms = int(vo_at * 1000)
        sh(['ffmpeg', '-y', '-v', 'error', '-i', silent, '-i', vo_path, '-filter_complex',
            f'[0:v]{vf}[v];[1:a]aresample=48000,adelay={ms}|{ms},apad[a]', '-map', '[v]', '-map', '[a]',
            '-t', f'{D:.3f}', '-r', str(FPS), '-c:v', 'libx264', '-crf', '15', '-pix_fmt', 'yuv420p',
            '-c:a', 'aac', '-b:a', '192k', '-ar', '48000', '-ac', '2', out])
    else:
        sh(['ffmpeg', '-y', '-v', 'error', '-i', silent, '-f', 'lavfi', '-i', 'anullsrc=r=48000:cl=stereo',
            '-filter_complex', f'[0:v]{vf}[v]', '-map', '[v]', '-map', '1:a', '-t', f'{D:.3f}', '-r', str(FPS),
            '-c:v', 'libx264', '-crf', '15', '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-b:a', '192k', '-ar', '48000', '-ac', '2', out])
    return out


def main():
    from playwright.sync_api import sync_playwright
    base = serve()
    takes = sorted({b['take'] for b in EDL['beats'] if 'take' in b} |
                   {p[0] for b in EDL['beats'] for p in b.get('parts', [])})
    # voice-over first (both voices, so a human can pick by ear)
    vo = {}
    os.makedirs(f'{OUT}/voice', exist_ok=True)
    for b in EDL['beats']:
        if b.get('vo'):
            for v in (EDL['voice'], EDL['voice_alt']):
                p = tts(b.get('say', b['vo']), v, f'{OUT}/voice/beat{b["id"]}-{v}.wav')   # 'say': spoken text, if it differs from the subtitle
            vo[b['id']] = f'{OUT}/voice/beat{b["id"]}-{EDL["voice"]}.wav'
    with sync_playwright() as pw:
        browser = pw.chromium.launch()
        split = {}
        for t in takes:
            split[t] = compose_take(t, render_console(t), render_view(t, base, browser))
        card = tests_card(browser)
        cl = codelab_scroll(browser, 7.0)
        end = endcard(browser)
        browser.close()

    clips = []
    for b in EDL['beats']:
        i = b['id']
        silent = f'{TMP}/beat{i}_silent.mp4'
        if b['kind'] == 'cut':
            cut(split[b['take']], b['in'], b['out'], silent)
        elif b['kind'] == 'freeze':
            fr = f'{TMP}/freeze{i}.png'
            sh(['ffmpeg', '-y', '-v', 'error', '-ss', f'{b["at"]:.3f}', '-i', split[b['take']], '-frames:v', '1', fr])
            still_video(fr, b['dur'], silent)
        elif b['kind'] == 'montage':
            parts = [cut(split[t], a, z, f'{TMP}/beat{i}_part{k}.mp4') for k, (t, a, z) in enumerate(b['parts'])]
            parts.append(still_video(card, b['card_dur'], f'{TMP}/beat{i}_card.mp4'))
            concat(parts, silent)
        elif b['kind'] == 'page':
            concat([cl, still_video(end, b['endcard_dur'], f'{TMP}/beat{i}_end.mp4')], silent)
        clips.append(finish_beat(b, silent, vo.get(i), f'{OUT}/beat{i}.mp4'))

    joined = concat(clips, f'{TMP}/joined.mp4', audio=True)
    D = duration(joined)
    sh(['ffmpeg', '-y', '-v', 'error', '-i', joined, '-vf', f'fade=t=in:st=0:d=0.4,fade=t=out:st={D - 0.8:.3f}:d=0.8',
        '-af', f'afade=t=out:st={D - 0.8:.3f}:d=0.8,loudnorm=I=-16:TP=-1.5:LRA=11', '-c:v', 'libx264', '-crf', '17',
        '-preset', 'slow', '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-b:a', '192k', '-ar', '48000', '-movflags', '+faststart', f'{OUT}/kill9-film.mp4'])
    # contact sheet: one frame per beat start, for review without playing the film
    starts, t = [], 0.0
    for c in clips:
        starts.append(t + 1.0)
        t += duration(c)
    for k, s in enumerate(starts):
        sh(['ffmpeg', '-y', '-v', 'error', '-ss', f'{s:.2f}', '-i', f'{OUT}/kill9-film.mp4', '-frames:v', '1', '-vf', 'scale=640:-2', f'{TMP}/sheet{k}.png'])
    sh(f'montage {TMP}/sheet*.png -tile 3x -geometry +6+6 -background "#222" {OUT}/contact-sheet.png')
    print(f'film: {duration(OUT + "/kill9-film.mp4"):.1f} s', flush=True)


if __name__ == '__main__':
    main()
