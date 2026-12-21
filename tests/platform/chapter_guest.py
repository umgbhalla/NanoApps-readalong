"""Stage a single text chapter, without an audio manifest, cue file or recording."""
import json
import shutil
import subprocess


def stage(ra, opts, work, reader=False, repeats=1):
    ra.stage_bootstrap(opts.kit, work)
    scripts = opts.repo / 'emulator-bootstrap'
    subprocess.run(['python3', scripts / 'patch_boot.py', '--kit-boot', opts.kit / 'boot.cjs',
                    '--out', work / 'boot.cjs'], check=True)
    package = work / 'text-only'
    book = 'the-lantern-keeper'
    fixture = opts.repo / 'fixture/dist' / book
    if reader:
        from vocalizer_book import build
        original = json.loads((fixture / 'manifest.json').read_text())
        book = 'lantern-voice'
        package = work / book
        build(package, original['book']['title'], original['book']['author'],
              [fixture / ch['text'] for ch in original['chapters']] * repeats)
    else:
        (package / 'chapters').mkdir(parents=True)
        shutil.copyfile(fixture / 'chapters/ch01.txt', package / 'chapters/ch01.txt')
        (package / 'manifest.json').write_text(json.dumps({'book': {'id': book}}))
    files = work / 'Files'
    subprocess.run(['python3', scripts / 'stage_demo.py', '--base-disk',
                    opts.kit / 'nanoapps-disk/Files', '--app', opts.app, '--package', package,
                    '--out', files, '--no-mock', '--no-autolaunch', '--no-autoopen'], check=True)
    (files / ra.PATH.lstrip('/')).write_bytes(ra.RESERVED)
    staged = files / 'Data/ReadAlong/books' / book
    if reader:
        assert sorted(str(p.relative_to(staged)) for p in staged.rglob('*') if p.is_file()) == [
            *(f'chapters/ch{i:02d}.txt' for i in range(1, 2*repeats+1)), 'manifest.json']
        return
    assert sorted(str(p.relative_to(staged)) for p in staged.rglob('*') if p.is_file()) == [
        'chapters/ch01.txt', 'manifest.json']


def cpu_windows(log, lo_us, hi_us):
    """Use only full HUD sample windows bracketed by timed display events."""
    import re
    samples, markers = [], []
    for line in log.splitlines():
        cpu = re.search(r'\[nano7-hud\] cpu ([\d.]+)', line)
        stamp = re.search(r'\[nano7-disp\] t=([\d.]+) s', line)
        if cpu:
            samples.append(float(cpu[1]))
        if stamp and lo_us+1000 < float(stamp[1])*1e6 < hi_us-1000:
            markers.append((len(samples), float(stamp[1])))
    # The window in progress at the first timestamp can straddle the phase.
    first, last = markers[0], markers[-1]
    busy = samples[first[0]+1:last[0]]
    if not busy:
        raise ValueError('no full HUD windows in phase')
    return dict(windows=len(busy), guest_s=[first[1], last[1]],
                busy_pct=round(100*sum(busy)/len(busy), 2), peak_pct=round(100*max(busy), 2))


def fingerprint(items):
    h = 2166136261
    for x in items:
        h = ((h ^ (x & 0xffff)) * 16777619) & 0xffffffff
    return h


def check(work):
    import array
    import sys
    import wave
    from PIL import Image
    from sfx_check import grade

    run, = work.glob('nano7-run-*')
    trace = (work / 'trace.txt').read_text().splitlines()

    def values(name):
        return [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, trace) if tag == name]

    text = (work / 'text-only/chapters/ch01.txt').read_bytes()
    lines = [s.strip() for s in text.splitlines() if s.strip()]
    assert not values('TTSFAIL') and len(lines) == 5
    assert values('SAYTEXT') == [(i, fingerprint(line)) for i, line in enumerate(lines)]
    (count, begin), = values('SAYBEGIN')
    (frames, play), = values('SAYPLAY')
    (duration, end), = values('SAYEND')
    pcm, costs, marks, pages = map(values, ('SAYPCM', 'SAYCOST', 'SAYMARK', 'SAYPAGE'))
    assert len(pcm) == len(costs) == count == len(lines)
    assert [i for i, _ in marks] == list(range(count)) + [0xffffffff]
    assert [page for page, _ in pages] == [0, 0, 0, 1, 1, 1]
    assert marks[-1][1] == duration == (frames*1000+22049)//22050
    wav = work / 'out.wav'
    stats = grade(wav, min_ms=10000, allow_end=True)
    assert not stats['issues'] and stats['frames'] == 2*frames, stats
    with wave.open(str(wav)) as f:
        audio = array.array('h', f.readframes(f.getnframes()))
    if sys.byteorder != 'little':
        audio.byteswap()
    mono = audio[::4]
    assert mono == audio[1::4] == audio[2::4] == audio[3::4]
    cursor, prior_tail = 0, 0
    silence, transitions = [], []
    for i, (size, expected) in enumerate(pcm):
        assert size == (costs[i][0]*441 + 319)//320
        chunk = mono[cursor:cursor+size]
        # Exclude only the SDK's initial 80 ms fade. Check every join.
        assert fingerprint(chunk[0 if i else 1764:]) == expected and max(chunk) > 500
        # A quiet sample has magnitude <=100 in signed 16-bit PCM.
        lead = next(k for k, x in enumerate(chunk) if abs(x) > 100)
        if i:
            silence.append(round((lead + prior_tail)/22.05, 2))
        prior_tail = next(k for k, x in enumerate(reversed(chunk)) if abs(x) > 100)
        boundary = (cursor*1000+22049)//22050
        observed = marks[i][1]
        assert 0 <= observed - boundary <= 80
        transitions.append([boundary, observed])
        cursor += size
    assert cursor == frames

    # Actual slate areas on the pinned 240x432 reader, excluding the HUD.
    # Two pages share the same top coordinate but have distinct heights.
    bands = []
    for path in sorted(run.glob('page*.png')):
        with Image.open(path) as im:
            rgb = im.convert('RGB')
            ys = [y for y in range(40, 342) if rgb.getpixel((19, y)) == (65, 84, 106)]
        if ys and (not bands or bands[-1] != (ys[0], ys[-1])):
            bands.append((ys[0], ys[-1]))
    assert bands == [(43, 165), (170, 241), (246, 322), (43, 137), (142, 241)], bands
    log = (run / 'boot.err').read_text()
    report = dict(startup_ms=round((play-begin)/1000, 2), boundaries_ms=transitions,
                  quiet_joins_ms=silence, synthesis=cpu_windows(log, begin, play),
                  playback=cpu_windows(log, play, end), audio=stats, highlight_bands=bands)
    print(json.dumps(report))
    (work / 'chapter-report.json').write_text(json.dumps(report, indent=2)+'\n')
