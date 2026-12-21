"""Read-only 39A10023 player checks. No firmware distributed or modified."""
from pathlib import Path
import struct


def inspect(image):
    data = image.read_bytes()

    def at(addr, size):
        offset = addr - 0x08000000
        assert 0 <= offset <= len(data) - size, hex(addr)
        return data[offset:offset+size]

    def word(addr):
        return struct.unpack('<I', at(addr, 4))[0]

    def code(addr, signature):
        expected = bytes.fromhex(signature)
        assert at(addr, len(expected)) == expected, hex(addr)

    # SDK's front player query calls +0x84 then returns only (result == 1).
    code(0x082676cc, '10b5 0168 d1f88410 8847 0128 00d0 0020 10bd')
    front = word(word(0x083f35a8))
    assert word(front) == word(0x08267748) == 0x087af65c
    assert word(word(front)+0x84) == 0x08267423
    # Non-alternate path loads the lower player then tail-calls +0x1e8.
    code(0x0826743c, 'adf180fd 0168 d1f8e811 bde81040 0847')
    code(0x08414f40, '10b5 064c a068 0028')
    slot = word(0x08414f5c) + 8
    assert slot == 0x088132f8
    player = word(slot)
    vt = word(player)
    assert vt == 0x087a1af0 and word(vt+0x1e8) == 0x081f71db
    code(0x081f71da, '90f87900 7047')  # return byte at +0x79
    # Stock navigation consults the lower player's +0x200 (state == 0).
    code(0x082440ec, 'd0f128ff 0168 d1f80012 8847 30b1')
    assert word(vt+0x200) == 0x081f8fe9
    code(0x081f8fe8, '90f87900 08b1 0020 7047 0120 7047')
    code(0x08244108, '05aa 18a1 02a8 e9f1d5fb 0146 2068 0022 d0f89431')
    assert at(0x0824416c, 15) == b'GotoNowPlaying\0'
    code(0x083fda1c, '006f 0028 02d0 0168 4969 0847 7047')  # +0x70 dependency
    code(0x0841828c, '2de9ff5f 0646 0068 0c46 9146')  # SFX Play
    assert at(player+0x79, 1) == b'\0' and word(player+0x70) == 0
    print('PASS stock player, raw state, navigation predicate, SFX entry and idle baseline')


if __name__ == '__main__':
    import sys
    inspect(Path(sys.argv[1]))


def check(work):
    import csv
    import wave
    import array
    from readalong_trace import decode
    run, = work.glob('nano7-run-*')
    # Merge overlapping snapshots by sequence number. Never infer a
    # baseline from the final 256-entry ring after two Home transitions.
    trace = []
    boot = None
    for snap in sorted(run.glob('ring-*.bin'), key=lambda p: int(p.stem.split('-')[1])):
        seq, count, text = decode(snap.read_bytes())
        if boot is None:
            boot = seq
        assert seq == boot and len(trace) <= count
        rows = text.splitlines()
        first = count - len(rows)
        assert first <= len(trace) and trace[first:] == rows[:len(trace)-first]
        trace.extend(rows[len(trace)-first:])
    assert len(trace) == count
    print('trace records', count)

    def events(name):
        return [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, trace) if tag == name]

    stock, states, voice = map(events, ('NPSTOCK', 'NPSTATE', 'NPVOICE'))
    print('player', set(stock), 'states', states, 'narration', voice)
    assert not events('NPBAD') and len(set(stock)) == 1
    assert len(stock) == len(states) == len(voice) and all(state == 0 for _, state in states)
    phases = [i for i, _ in states]
    assert phases[0] == 0 and phases.count(2) == 1 and phases.count(3) == 1 and phases[-1] == 4
    pause = phases.index(2)
    returned = phases.index(3)
    assert 0 < pause < returned and voice[0] == voice[-1] == (0, 0)
    assert voice[pause][1] == 0 and voice[pause][0] > 2000
    assert voice[returned][0] > voice[pause][0] + 4500
    assert all(playing for phase, (_, playing) in zip(phases, voice) if phase in (1, 3))
    assert events('BGRETURN') and events('UNLOAD') and events('RACLOSE')
    assert len({(run / f'{name}.png').read_bytes() for name in ('home', 'stock', 'idle')}) == 1
    with (work / 'out.wav.csv').open() as f:
        rows = list(csv.DictReader(f))
    with wave.open(str(work / 'out.wav')) as f:
        assert f.getframerate() == 44100 and f.getnchannels() == 2
        samples = array.array('h', f.readframes(f.getnframes()))
    # Check each full second spanning the first Home and double Home.
    start = int(rows[0]['guest_ns']) / 1e9
    for sec in range(29, 33):
        lo = round((sec-start)*44100)*2
        span = samples[lo:lo+88200]
        assert len(span) == 88200 and max(span) > 500
    print('Home, double Home playing and double Home idle match, live SFX at 29..33 s')
