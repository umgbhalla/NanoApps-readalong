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
    # Stock Now Playing model, item identity and time parameters.
    code(0x084056d0, '10b5064ca068002806d14ff4627027f0b1fe61f65ffaa06010bd')
    assert word(0x084056ec) + 8 == 0x0881300c
    model = word(0x0881300c)
    assert word(model) == word(0x08266cc8) == 0x087af3c8
    assert at(word(0x082652fc), 22) == b'TMediaNowPlayingModel\0'
    code(0x082651d0, '7cb5044630300d460646a0f1b6fe')
    code(0x08405f4a, '01460120d1e90223d24372ea030200d10020')
    assert word(model+0x38) == word(model+0x3c) == 0xffffffff
    assert at(0x0829d408, 20) == b'NowPlayingStartTime\0'
    assert at(0x0829d41c, 18) == b'NowPlayingEndTime\0'
    code(0x0829d2cc, '7af19afb040002d1')
    code(0x0829d2ea, 'd0f8b8602046b047')
    # Touch controller -> player interface -> adjusted self -> state gate.
    assert at(0x0829c878, 16) == b'HandlePlayPause\0'
    code(0x0829c70e, '5aa130468ef18aeb5c4f002853d0')
    code(0x0829c7c4, 'bc4255d0d5f8d000c7f796fd')
    code(0x082642fc, '10b5b3f181fb0168d1f8c0200021bde810401047')
    code(0x08417a04, '10b5fdf79bfa002800d01c3010bd')
    assert word(word(player+0x1c)+0xc0) == 0x084b6539
    code(0x084b6538, '1c3840f507be')
    code(0x081f714c, '10b5044606f264fc00281cd02068d0f8001220468847002815d1')
    code(0x081f717a, 'd0f810212046bde810401047d0f818112046bde810400847')
    print('PASS Now Playing model, item sentinel, time parameters and touch transport')
    print('PASS stock player, raw state, navigation predicate, SFX entry and idle baseline')


if __name__ == '__main__':
    import sys
    inspect(Path(sys.argv[1]))


def check(work):
    import csv
    import wave
    import array
    from guest_trace import records
    run, = work.glob('nano7-run-*')
    trace = records(work)

    def events(name):
        return [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, trace) if tag == name]

    stock, states, voice = map(events, ('NPSTOCK', 'NPSTATE', 'NPVOICE'))
    print('player', set(stock), 'states', states, 'narration', voice)
    items = events('NPITEM')
    print('Now Playing model and empty flag', set(items))
    assert len(items) == len(states) and len(set(items)) == 1 and items[0][1] == 1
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
