"""Check ReadAlong's fixed 39A10023 Art Home captures, including the controls."""
import argparse
import csv
from pathlib import Path
import wave

from PIL import Image


def check(folder, kind):
    trace = (folder / 'joined.txt').read_text().splitlines()

    def events(name):
        return [(int(row[1], 16), int(row[2], 16))
                for row in map(str.split, trace) if row and row[0] == name]

    assert events('UNLOAD') and len(events('P8OPEN')) == 1
    assert events('BGCUES') == [(events('P8OPEN')[0][0], 4621)]
    if kind != 'baseline':
        power, = events('BGPOWER')
        assert power[1] & 8
    steps = [line.split() for line in (folder / 'schedule.txt').read_text().splitlines()]
    actions = [(int(us), op, *map(int, args[:2])) for us, op, *args in steps
               if op in ('touch', 'key') and int(us) >= 36860000]
    expected = [(36860000, 'key', 0, 1), (37060000, 'key', 0, 0)]
    if kind == 'pause':
        expected += [(45000000, 'key', 2, 1), (45210000, 'key', 2, 0)]
    assert actions == expected, actions
    end_us = 223000000 if kind == 'pause' else 187000000
    assert steps[-1][:2] == [str(end_us), 'finish']
    for image in ('state125000', 'late', 'final'):
        with Image.open(folder / (image + '.png')) as im:
            assert not im.convert('RGB').getbbox(), image
    boot = (folder / 'boot.err').read_text()
    assert '[nano7-pc]' in boot
    suspended = boot.count('pc=0x22000230')
    with (folder / 'out.wav.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    last = rows[-1]
    assert last['event'] == 'exit'
    frames = int(last['frame'])
    with wave.open(str(folder / 'out.wav')) as audio:
        assert audio.getnframes() == frames and audio.getframerate() == 44100
        if kind == 'pause':
            # The SFX model can loop a silent descriptor after CPU suspend.
            key, = events('BGKEY')
            assert key[0] == 1 and events('BGRESULT') == [(events('RAPAUS')[-1][0], 0)]
            assert frames > 30 * 44100
            audio.setpos(30 * 44100)
            assert not any(audio.readframes(frames))
            assert suspended
        elif kind == 'baseline':
            assert suspended and frames == 5941152 and rows[-2]['event'] == 'empty'
        else:
            assert not suspended and not events('BGKEY')
            assert int(last['guest_ns']) >= 186990000000 and frames > 6900000
            assert all(row['event'] in ('take', 'complete') for row in rows[:-1])
            audio.setpos(frames - 10 * 44100)
            assert any(audio.readframes(10 * 44100))
    print(kind, folder.name, frames, 'frames, IRAM suspend samples', suspended)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('baseline', 'active', 'pause'):
        parser.add_argument(name, type=Path)
    for kind, folder in vars(parser.parse_args()).items():
        check(folder, kind)
