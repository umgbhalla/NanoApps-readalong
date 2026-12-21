"""Grade the actual reader in a text-only disk, including mixer PCM."""
import array
import csv
import sys
import wave
from PIL import Image
from chapter_guest import fingerprint


def check(work, controls=False, away=False, keys=False):
    if away or keys:
        from guest_trace import records
        trace = records(work)
    else:
        trace = (work / 'trace.txt').read_text().splitlines()
    run, = work.glob('nano7-run-*')

    def events(name):
        return [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, trace) if tag == name]

    assert not events('SAYFAIL') and not events('BGSTART')
    marks = events('P5MARK')
    starts = events('SAYSTART')
    if keys:
        print('Home keys', events('SAYKEY'), 'reattach', events('P5ATTACH'), 'starts', starts)
        assert [k for k, _ in events('SAYKEY')] == [1, 2, 3, 1]
        paused, nxt, prev, resumed = [i for _, i in events('SAYKEY')]
        assert nxt == paused+1 and prev == resumed == paused
        # The start single belongs to the reader. Every later key is
        # delivered only to speechd after surface teardown.
        tags = [row.split()[0] for row in trace]
        assert len(events('RAPHK')) == 1 and not events('BGKEY')
        assert tags.index('RAPHK') < tags.index('SAYAWAY') < tags.index('SAYKEY')
        assert tags.index('P5ATTACH') > max(i for i,t in enumerate(tags) if t == 'SAYKEY')
        assert len(events('SAYAWAY')) == len(events('P5ATTACH')) == 1
        assert len(events('LAUNCH')) == 2 and len(events('TTSINIT')) == 1
        assert events('UNLOAD') and len(starts) >= 2 and events('RALIBX')
        assert (run / 'away.png').read_bytes() == (run / 'still.png').read_bytes()
        with (work / 'out.wav.csv').open() as f:
            assert [r['event'] for r in csv.DictReader(f)][-2:] == ['empty', 'exit']
        return
    if controls:
        print('states', events('P5STATE'), 'starts', starts, 'drained', events('SAYDRAIN'))
        assert (0, 3) in events('P5STATE')
        assert starts[0] == (0, 0) and starts[1][0] == 0 and starts[1][1] > 0
        assert (1, 0) in starts and starts[-1] == (0, 0)
        # The first LAUNCH is asserted in the early replay snapshot.
        # It can wrap out of the final ring before the second launch.
        tags = [row.split()[0] for row in trace]
        unload = tags.index('UNLOAD')
        relaunch = tags.index('LAUNCH', unload+1)
        assert tags.index('SAYSTART', relaunch) > tags.index('SAYDRAIN', unload)
        assert len(events('RAOPEN')) == 2 and len(events('UNLOAD')) == 1
        assert len(events('TTSINIT')) == 1
        return
    expected = list(range(5))*2
    assert [i for i, _ in events('SAYREQ')] == expected
    book = bool(events('SAYLOAD'))
    if away:
        print('Home', events('SAYAWAY'), 'return', events('P5ATTACH'), marks)
        assert (run / 'away.png').read_bytes() == (run / 'still.png').read_bytes()
        assert book and len(events('SAYAWAY')) == len(events('P5ATTACH')) == 1
        assert events('SAYAWAY')[0][0] == 0 and events('P5ATTACH')[0][0] == 1
        assert events('UNLOAD') and len(events('LAUNCH')) == 2 and marks[-1] == (4, 1)
    else:
        assert marks == list(zip(expected, [0, 0, 1, 1, 2, 0, 0, 1, 1, 1])), marks
    assert starts == [(0, 0)] * (1 if book else 2), starts
    pcm = events('SAYPCM')
    assert len(pcm) == 10
    sizes = [sum(n for n, _ in pcm[i:i+5]) for i in (0, 5)]
    if book:
        assert events('SAYJOIN') == [(1, sizes[0])]
        assert events('SAYEND') == [(4, sum(sizes))]
    else:
        assert events('SAYEND') == [(4, n) for n in sizes]
    with (work / 'out.wav.csv').open() as f:
        rows = [r for r in csv.DictReader(f) if r['event'] not in ('take', 'complete', 'exit')]
    if book:
        assert [r['event'] for r in rows] == ['empty'], rows
        gap = 0
    else:
        assert [r['event'] for r in rows] == ['empty', 'gap', 'empty'], rows
        gap = int(rows[1]['frames'])
        assert int(rows[0]['frame']) == 2*sizes[0]
    assert int(rows[-1]['frame']) == 2*sum(sizes)+gap
    with wave.open(str(work / 'out.wav')) as f:
        assert f.getnchannels() == 2 and f.getframerate() == 44100
        audio = array.array('h', f.readframes(f.getnframes()))
    if sys.byteorder != 'little':
        audio.byteswap()
    cursor = 0
    for i, (size, signature) in enumerate(pcm):
        if i == 5:
            assert not any(audio[cursor:cursor+2*gap])
            cursor += 2*gap
        raw = audio[cursor:cursor+4*size]
        mono = raw[::4]
        assert mono == raw[1::4] == raw[2::4] == raw[3::4]
        fade = 1764 if i == 0 or (not book and i == 5) else 0
        assert max(mono) > 500 and fingerprint(mono[fade:]) == signature, i
        cursor += 4*size
    assert cursor == len(audio)
    bands = []
    for shot in sorted(run.glob('read*.png')):
        with Image.open(shot) as im:
            rgb = im.convert('RGB')
            ys = [y for y in range(38, 343) if rgb.getpixel((14, y)) == (74, 94, 116)]
        if ys and (not bands or bands[-1] != (ys[0], ys[-1])):
            bands.append((ys[0], ys[-1]))
    assert away or len(bands) >= 8, bands
    print('highlights', marks, 'visible bands', bands, 'PCM frames', sizes,
          'chapter break ms', round(gap / 44.1, 1))


def dark(work):
    """Twelve chapters, no wake or surface poll after Home."""
    run, = work.glob('nano7-run-*')
    for name in ('dark', 'late'):
        with Image.open(run / f'{name}.png') as im:
            assert im.convert('RGB').getbbox() is None, name
    with (work / 'out.wav.csv').open() as f:
        edges = [row for row in csv.DictReader(f)
                 if row['event'] not in ('complete', 'take', 'exit')]
    assert [r['event'] for r in edges] == ['empty'], edges
    frames = int(edges[0]['frame'])
    print('dark speech output frames', frames, 'seconds', frames / 44100)
    assert frames == 6 * 1451730
    with wave.open(str(work / 'out.wav')) as f:
        assert f.getnframes() == frames and f.getnchannels() == 2
        first = f.readframes(1451730)
        for _ in range(5):
            # Exclude the single startup fade in the reference pass.
            assert f.readframes(1451730)[3528*4:] == first[3528*4:]
