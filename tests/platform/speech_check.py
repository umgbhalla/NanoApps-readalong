"""Check actual stereo samples against each firmware request's rendered PCM."""
import array
import csv
from pathlib import Path
import sys
import wave


def check(work):
    trace = (work / 'trace.txt').read_text().splitlines()

    def values(name):
        return [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, trace) if tag == name]

    assert not values('TTSFAIL')
    assert values('TTSPOST') == [(0, 5), (1, 6), (2, 4)]
    native, pcm = values('TTSWORD'), values('TTSPCM')
    assert len(native) == len(pcm) == 3
    with wave.open(str(work / 'out.wav')) as wav:
        assert (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) == (44100, 2, 2)
        audio = array.array('h', wav.readframes(wav.getnframes()))
    if sys.byteorder != 'little':
        audio.byteswap()
    with (work / 'out.wav.csv').open() as f:
        events = list(csv.DictReader(f))
    ends = [int(e['frame']) for e in events if e['event'] == 'empty']
    gaps = [e for e in events if e['event'] == 'gap']
    assert len(ends) == 2 and len(gaps) == 1 and int(gaps[0]['frame']) == ends[0]
    assert not any(e['event'] in ('invalid', 'replace', 'padding') for e in events)
    clock = values('TTSCLOCK')
    assert [i for i, _ in clock[:3]] == [0, 1, 2]
    print('first observed playback positions', clock[:3])
    start = native_end = 0
    for i, ((lo, hi), (n, expected)) in enumerate(zip(native, pcm)):
        assert lo == native_end and hi > lo and n == ((hi-lo)*441 + 319)//320
        native_end = hi
        assert 0 <= clock[i][1] - start/22.05 <= 80
        block = audio[4*start:4*(start+n)]
        assert len(block) == 4*n and max(block) > 500 and min(block) < -500
        assert block[::4] == block[1::4] == block[2::4] == block[3::4]
        h = 2166136261
        for sample in block[0 if i else 4*1764::4]:
            h = ((h ^ (sample & 65535))*16777619) & 0xffffffff
        print('word', i, 'frames', start*2, (start+n)*2, 'ms',
              round(start/22.05, 2), round((start+n)/22.05, 2), hex(h))
        assert h == expected, (h, expected)
        start += n
    assert ends[0] == 2*start and values('TTSPLAY') == [(start, 22050)]
    assert values('TTSEND') == [((start*1000+22049)//22050, start)]
    replay = ends[0] + int(gaps[0]['frames'])
    cancel, = values('TTSCANC')
    assert 100 < cancel[0] < 1000
    assert not any(audio[2*ends[0]:2*replay])
    assert audio[2*replay:2*replay+17640] == audio[:17640]
    assert cancel[0]*44 <= ends[1]-replay < ends[0]
    assert len(audio) == 2*ends[1]
    print('cancel at', cancel[0], 'ms, replay output frames', ends[1]-replay)


if __name__ == '__main__':
    check(Path(sys.argv[1]))
