from guest_trace import records


def check(work, scenario):
    trace = records(work)
    run, = work.glob('nano7-run-*')

    def events(name):
        return [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, trace) if tag == name]

    print({k: events(k) for k in ('HOMEKEY', 'HOMEREQ', 'HOMEGO', 'HOMEBAD', 'HOMEEXIT',
                                  'XEXIT', 'BGRETURN', 'BGKEY', 'BGRESULT', 'RAPHK')})
    assert events('HOMEREQ') == [(1, 0)] * 2
    assert len(events('HOMEGO')) == 2 and not events('HOMEBAD')
    assert len(events('HOMEEXIT')) == 3 and events('HOMEKEY') == [(1, 0)] * 3
    assert {v for _, v in events('XEXIT')} == {0x13}
    assert not events('STALETE') and not events('RAPHK') and not events('RAKEYEV')
    assert [k for k, _ in events('BGKEY')] == [1, 1]
    assert [play for _, play in events('BGRESULT')] == [0, 1]
    first, second = events('BGRETURN')
    assert second[0] > first[0] + 3500 and first[0] > 6000
    assert events('RACLOSE')
    assert len({(run / f'{k}.png').read_bytes()
                for k in ('before', 'requested', 'after', 'physical', 'closed')}) == 1
    if scenario == 'snapshot':
        snapshots(work, run, events)


def snapshots(work, run, events):
    import struct
    from disk_patch import Fat32
    from PIL import Image

    print('launch scanout', events('SNAPBASE'), events('SNAPSIZE'), events('SNAPDUMP'))
    assert events('SNAPDUMP') == [(1, 1)] * 3
    with (run / 'retail-disk.raw').open('rb') as f:
        fat = Fat32(f, 0xc040 + 63)
        for i, shot in enumerate(('before', 'after', 'physical'), 1):
            cluster, size = fat.lookup(f'/Data/snap{i}.bin')
            assert size == 240*432*2
            data = b''.join(fat.read(fat.coff(c), fat.csize) for c in fat.chain(cluster))[:size]
            with Image.open(run / f'{shot}.png') as im:
                ref = [(r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)
                       for r, g, b in struct.iter_unpack('BBB', im.convert('RGB').tobytes())]
            actual = struct.unpack('<103680H', data)
            preview = Image.new('RGB', (240, 432))
            preview.putdata([((c >> 11)*255//31, (c >> 5 & 63)*255//63, (c & 31)*255//31)
                             for c in actual])
            preview.save(work / f'launch{i}.png')
            diff = [j for j, (a, b) in enumerate(zip(actual, ref)) if a != b]
            print('launch', i, 'changed pixels', len(diff))
            # The tapped icon stays depressed until the launch transition.
            assert len(diff) == 6212
            assert all(132 <= j % 240 <= 219 and 164 <= j // 240 <= 252 for j in diff)
            assert all(actual[j] < ref[j] for j in diff)
