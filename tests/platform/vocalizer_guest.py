"""Grade the actual reader in a text-only disk, including mixer PCM."""
import array
import csv
import sys
import wave
from PIL import Image
from chapter_guest import fingerprint


def check(work, controls=False):
    trace = (work / 'trace.txt').read_text().splitlines()
    run, = work.glob('nano7-run-*')

    def events(name):
        return [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, trace) if tag == name]

    assert not events('SAYFAIL') and not events('BGSTART')
    marks = events('P5MARK')
    starts = events('SAYSTART')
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
    assert marks == list(zip(expected, [0, 0, 1, 1, 2, 0, 0, 1, 1, 1])), marks
    assert starts == [(0, 0), (0, 0)], starts
    pcm = events('SAYPCM')
    assert len(pcm) == 10
    sizes = [sum(n for n, _ in pcm[i:i+5]) for i in (0, 5)]
    assert events('SAYEND') == [(4, n) for n in sizes]
    with (work / 'out.wav.csv').open() as f:
        rows = [r for r in csv.DictReader(f) if r['event'] not in ('take', 'complete', 'exit')]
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
        assert max(mono) > 500 and fingerprint(mono[0 if i % 5 else 1764:]) == signature, i
        cursor += 4*size
    assert cursor == len(audio)
    bands = []
    for shot in sorted(run.glob('read*.png')):
        with Image.open(shot) as im:
            rgb = im.convert('RGB')
            ys = [y for y in range(38, 343) if rgb.getpixel((14, y)) == (74, 94, 116)]
        if ys and (not bands or bands[-1] != (ys[0], ys[-1])):
            bands.append((ys[0], ys[-1]))
    assert len(bands) >= 8, bands
    print('10 highlights', marks, 'visible bands', bands, 'PCM frames', sizes,
          'chapter break ms', round(gap / 44.1, 1))
