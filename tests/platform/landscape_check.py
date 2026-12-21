from guest_trace import records


def check(work):
    trace = records(work)
    pairs = [(tag, int(a,16), int(b,16)) for tag,a,b in map(str.split, trace)
             if tag.startswith('LAND')]
    print(pairs)
    from statistics import median
    from PIL import Image
    run, = work.glob('nano7-run-*')
    def values(k):
        return [(x, y) for tag, x, y in pairs if tag == k]
    assert len(values('LANDTAP')) == 2
    assert all(abs(x-366)<4 and abs(y-177)<4 for x,y in values('LANDTAP'))
    assert values('LANDDIR') == [(90, 0), (270, 0), (0, 1)]
    assert values('LANDMAP') == [(366, 177), (65, 62), (62, 366)]
    assert values('LANDSIZE') == [(432, 240), (432, 240), (240, 432)]
    assert values('LANDXY') == [(2**32-32768, 2**32-2048)]
    dt = values('LANDTURN')[0][1] - values('LANDTIME')[0][0]
    assert 200000 <= dt < 400000 and len(values('LANDTURN')) == 1
    for w in (0,90,270):
        times = [t for width,t in values('LANDFLUS') if width == w]
        assert len(times)==8 and min(times)>0
        print(w, 'median us', median(times), 'range', min(times), max(times))
    for shot, point, color in [('left', (43,345), (65,198,166)),
                               ('tapped', (43,345), (244,182,94)),
                               ('right', (196,86), (65,198,166)),
                               ('righttap', (196,86), (244,182,94)),
                               ('portrait', (145,350), (244,182,94))]:
        with Image.open(run / f'{shot}.png') as im:
            assert im.convert('RGB').getpixel(point) == color, shot
    assert (run / 'home.png').read_bytes() == (run / 'before.png').read_bytes()
