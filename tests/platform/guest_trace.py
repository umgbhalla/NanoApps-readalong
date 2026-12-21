"""Merge and validate the calibrated replay snapshots."""


def records(work):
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
    return trace
