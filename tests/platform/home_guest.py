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
