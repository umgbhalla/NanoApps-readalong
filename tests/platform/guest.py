"""NanoEmu only. Invoke through trochia run after reserving the QEMU slot."""
import argparse
import csv
import json
import os
from pathlib import Path
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[2]
EMU = ROOT.parent / 'NanoEmu'
sys.path[:0] = [str(EMU / 'emulator/tools'), str(ROOT / 'tools')]
import readalong as ra
from wrap_resident_slot import wrap_slot


def copy_marks(previous, dest):
    from disk_patch import Fat32
    import re
    with next(previous.glob("nano7-run-*/retail-disk.raw")).open("rb") as disk:
        fat = Fat32(disk, 0xc040 + 63)
        for name, cluster, size, _ in fat.entries(fat.lookup("/Data")[0]):
            if re.fullmatch(r"[0-9a-f]{8}\.hb[01]", name, re.I):
                assert size == 148
                (dest / name).write_bytes(fat.read(fat.coff(cluster), size))
    assert len(list(dest.glob("*.[hH][bB]?"))) == 2


parser = argparse.ArgumentParser()
parser.add_argument('app', type=Path, help='ZIP from start package')
parser.add_argument('scenario', type=Path)
parser.add_argument('--runtime', type=Path, help='use all five wrapped files directly from a release ZIP')
parser.add_argument('--audiod', action='store_true')
parser.add_argument('--cold-from', type=Path, help='previous readalong guest directory')
args = parser.parse_args()
scenario = args.scenario.stem
if args.cold_from and scenario != 'readalong':
    parser.error('--cold-from requires readalong.json')
steps = json.loads(args.scenario.read_text())
ra.validate(steps)
build = ROOT / 'build'
build.mkdir(exist_ok=True)
work = Path(tempfile.mkdtemp(prefix='guest-', dir=build))
print(work, flush=True)
with zipfile.ZipFile(args.app) as archive:
    archive.extractall(work / 'bundle')
app, = (work / 'bundle').glob('*.nanoapp')
opts = argparse.Namespace(kit=ra.KIT, repo=ra.APP, package=None, app=app,
    read_us=250, shift=2, timeout=240,
    qemu=Path(os.environ.get('QEMU_ARM', EMU / 'emulator/vendor/qemu-9.1.2/build/qemu-system-arm')))
if scenario.startswith('vocalizer') or scenario in ('now_playing', 'home', 'snapshot', 'landscape'):
    from readalong_perf import SESSION_1
    opts.fixed, opts.model = True, SESSION_1
    opts.read_us, opts.shift = SESSION_1["read_us"], SESSION_1["shift"]
if scenario.startswith('vocalizer'):
    import chapter_guest
    chapter_guest.stage(ra, opts, work, reader=True, repeats=6 if scenario == 'vocalizer_dark' else 1)
elif scenario == 'chapter':
    import chapter_guest
    os.environ.update(NANO7_HUD='1', NANO7_HUD_LOG='1')
    chapter_guest.stage(ra, opts, work)
else:
    ra.stage(opts, work)
boot = work / "boot.cjs"
boot.write_text(boot.read_text().replace("../../emulator/tools/", str(ra.TOOLS) + "/"))
files = work / 'Files'
if args.runtime:
    from wrap_resident_slot import validate_slot
    with zipfile.ZipFile(args.runtime) as z:
        version = json.loads(z.read('build.json'))['resident_version']
        for name in ('resident', 'audiod', 'positiond', 'resumed', 'speechd'):
            key = f'Library/{name}.hbapp'
            slot = z.read(key)
            assert validate_slot(slot)[1] == version
            (files / key).write_bytes(slot)
        print('Staged release', args.runtime, version, flush=True)
else:
    (files / 'Library/resident.hbapp').write_bytes(wrap_slot(
        (ROOT / 'system/silver_resident/build/silver_resident.hbapp').read_bytes()))
    if scenario.startswith('vocalizer') or scenario in ('now_playing', 'home', 'snapshot'):
        (files / 'Library/speechd.hbapp').write_bytes(wrap_slot(
            (ROOT / 'system/speechd/build/speechd.hbapp').read_bytes()))
    if scenario in ('services', 'readalong', 'background_keys', 'now_playing', 'home', 'snapshot'):
        (files / 'Library/positiond.hbapp').write_bytes(wrap_slot(
            (ROOT / 'system/positiond/build/positiond.hbapp').read_bytes()))
    if scenario in ('resume', 'readalong', 'now_playing', 'home', 'snapshot'):
        (files / 'Library/resumed.hbapp').write_bytes(wrap_slot(
            (ROOT / 'system/resumed/build/resumed.hbapp').read_bytes()))
    if args.audiod or scenario in ('resume', 'services', 'unplug', 'unplug_away', 'readalong', 'background_keys', 'now_playing', 'home', 'snapshot'):
        (files / 'Library/audiod.hbapp').write_bytes(wrap_slot(
            (ROOT / 'system/audiod/build/audiod.hbapp').read_bytes()))
if scenario in ('speech', 'chapter'):
    (files / 'Data/speech-guest.flag').write_bytes(b'NanoEmu')
if scenario == 'snapshot':
    (files / 'Data/snap.flg').write_bytes(b'NanoEmu')
if scenario == 'unplug_away':
    # Use the neighboring tile only on this disposable guest disk.
    from package_app import manifest_for, MANIFEST
    observer = files / 'Apps/Quiz.nanoapp'
    payload = (files / 'Apps/ReadAlong.nanoapp/app.hbapp').read_bytes()
    manifest = observer / 'manifest.napp'
    updated = manifest_for(manifest.read_bytes()[MANIFEST.size:], payload,
                           (observer / 'icon.bin').read_bytes())
    (observer / 'app.hbapp').write_bytes(payload)
    manifest.write_bytes(updated)
if args.cold_from:
    copy_marks(args.cold_from, files / 'Data')
    steps = steps[:steps.index(["wait", 6800])] + [
        ["wait", 3500], ["assert-trace", "^P8LOAD "], ["shot", "held.png"],
        ["key", "play-pause", 210], ["wait", 3000], ["assert-trace", "^RATICK "]]
    ra.validate(steps)
if scenario == 'landscape':
    os.environ.update(NANO7_TILT='0', NANO7_ACCEL_TRACE='1', NANO7_ACCEL='1')
ra.launch(opts, work, steps)
if args.cold_from:
    old = (args.cold_from / 'trace.txt').read_text().splitlines()
    mark = [row.split()[1:] for row in old if row.startswith("P8SAVE ")][-1]
    rows = (work / 'trace.txt').read_text().splitlines()
    load, = [row.split()[1:] for row in rows if row.startswith("P8LOAD ")]
    positions = [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, rows) if tag == 'RAPOS']
    assert load == mark and positions[:2] == [(int(mark[0], 16), 0)] * 2
    assert positions[-1][1] == 1 and positions[-1][0] > positions[0][0] + 1000
    print("ReadAlong cold mark", mark, "positions", positions)
elif scenario == "vocalizer_dark":
    import vocalizer_guest
    vocalizer_guest.dark(work)
elif scenario.startswith("vocalizer"):
    import vocalizer_guest
    vocalizer_guest.check(work, controls=scenario == "vocalizer_controls",
                          away=scenario == "vocalizer_away", keys=scenario == "vocalizer_keys")
elif scenario == "readalong":
    trace = (work / 'trace.txt').read_text()
    def pairs(name):
        return [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, trace.splitlines())
                if tag == name]
    live, = pairs("P8ATTACH")
    assert live[0] > 11000 and live[1] == 1
    assert pairs("RAEDGE") == [(3, 1), (4, 2)]
    timestamps = pairs("RAEDGET")
    assert [seq for seq, _ in timestamps] == [1, 2] and timestamps[1][1] > timestamps[0][1]
    assert [code for code, _ in pairs("RAKEYEV")] == [1]
    assert pairs("RAPAUS")[-1][0] == pairs("P8SAVE")[-1][0]
    assert pairs("P8SAVE")[-1][0] > live[0] and pairs("P8SAVE")[-1][1] >= 2
    assert "LAUNCH   0x19e6e9f3" in trace and "UNLOAD " in trace
    with (work / "out.wav.csv").open() as f:
        events = list(csv.DictReader(f))
    assert int(events[-1]["frame"]) > 12*44100
    assert all(e["event"] in ("take", "complete") for e in events
               if int(e["frame"]) < 11*44100)
    print("reattached", live, "saved", pairs("P8SAVE"), "edges", pairs("RAEDGE"))
elif scenario == "chapter":
    chapter_guest.check(work)
elif scenario == "speech":
    from speech_check import check
    check(work)
elif scenario == "unplug_away":
    import wave
    lines = (work / 'trace.txt').read_text().splitlines()
    def values(tag):
        return [(int(a, 16), int(b, 16)) for name, a, b in map(str.split, lines) if name == tag]
    # Earlier launch and owner teardown are checked in the scenario
    # before Home registration overwrites the 256-entry trace.
    assert [a for a, _ in values("LAUNCH")][-2:] == [0x19e6e9f3, 0x1fb610f0]
    assert values("UNLOAD")[-1][0] == 0x1e
    assert values("ANTENNA") == [(0x60001, 1), (0x60003, 1), (0x60003, 0), (0x60002, 1)]
    lost, = values("UNPLUG")
    assert 5400 <= lost[0] <= 7900 and values("RAPAUS") == [(lost[0], 1)]
    assert values("BGRETURN") == [(lost[0], 0x1fb610f0)]
    assert values("BGPOS")[-1] == (lost[0], 0)
    with wave.open(str(work / 'out.wav')) as wav:
        assert wav.getnframes() > 10 * 44100 and wav.getframerate() == 44100
        wav.setpos(4 * 44100)
        assert any(wav.readframes(44100))
        wav.setpos(8 * 44100)
        assert not any(wav.readframes(wav.getnframes()))
    print('background unplug and silent reattachment', lost)
elif scenario == "unplug":
    lines = (work / 'trace.txt').read_text().splitlines()
    events = [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, lines) if tag == "ANTENNA"]
    assert events == [(0x60001, 1), (0x60003, 1), (0x60003, 0), (0x60002, 1), (0x60003, 0)]
    held, replug = [line.split()[1:] for line in lines if line.startswith(("JACKHOLD", "REPLUG "))]
    assert held == replug and 1600 <= int(held[0], 16) <= 2000 and int(held[1], 16) == 1
    assert sum(line.startswith("UNPLUG ") for line in lines) == 1
    print("tuner events", events, "held", held)
elif scenario == "resume":
    import shutil
    marks = [line.split()[1:] for line in (work / 'trace.txt').read_text().splitlines()
             if line.startswith("SAVED ")]
    assert len(marks) == 2 and int(marks[-1][1], 16) == 2
    # Stage only guest-written checkpoint bytes on the new boot. No RAM,
    # trace, or Python-generated position crosses the boundary.
    cold = Path(tempfile.mkdtemp(prefix='guest-', dir=build))
    ra.stage_bootstrap(opts.kit, cold)
    shutil.copyfile(boot, cold / 'boot.cjs')
    shutil.copytree(files, cold / 'Files')
    copy_marks(work, cold / 'Files/Data')
    cold_steps = steps[:steps.index(["wait", 3100])] + [
        ["wait", 2200], ["assert-trace", "^RESTORE "], ["shot", "held.png"],
        ["tap", 120, 172, 180], ["wait", 2400], ["assert-trace", "^BGPOS +0x[0-9a-f]+ +0x00000001"]]
    ra.launch(opts, cold, cold_steps)
    lines = (cold / 'trace.txt').read_text().splitlines()
    restored, = [line.split()[1:] for line in lines if line.startswith("RESTORE ")]
    assert marks[-1] == restored and not any(x.startswith("BGSTART ") for x in lines)
    positions = [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, lines) if tag == "BGPOS"]
    assert positions[0] == (int(restored[0], 16), 0)
    assert positions[-1][1] and positions[-1][0] > positions[0][0] + 1000
    print("cold boot", cold, restored, positions)
elif scenario in ("narration", "services"):
    from sfx_check import grade
    result = grade(work / "out.wav", min_ms=11000, allow_end=True)
    print(result)
    if result["issues"]:
        raise RuntimeError("discontinuous background stream")
    trace = (work / 'trace.txt').read_text()
    if scenario == "services":
        mark, = [line.split() for line in trace.splitlines() if line.startswith("POSREAD ")]
        if not 1000 <= int(mark[1], 16) < 2000 or int(mark[2], 16) != 1:
            raise RuntimeError("wrong saved position or generation")
    if "LAUNCH   0x19e6e9f3" not in trace or "UNLOAD " not in trace:
        raise RuntimeError("expected Quiz launch and arena unload")
elif scenario == "audio_demo":
    # The subsequent key restarts the player after an intentional pause.
    with (work / "out.wav.csv").open() as f:
        for row in csv.DictReader(f):
            if row["event"] == "empty" and int(row["frame"]) == 264600:
                break
            if row["event"] not in ("take", "complete"):
                raise RuntimeError(f"PCM chain interruption: {row}")
        else:
            raise RuntimeError("missing six-second PCM drain")
elif scenario in ("home", "snapshot"):
    import home_guest
    home_guest.check(work, scenario)
elif scenario == "landscape":
    from landscape_check import check
    check(work)
elif scenario == "now_playing":
    import now_playing
    now_playing.check(work)
elif scenario == "background_keys":
    rows = (work / 'trace.txt').read_text().splitlines()
    def events(tag):
        return [(int(a, 16), int(b, 16)) for name, a, b in map(str.split, rows) if name == tag]
    registration, = events("BGPOWER")
    assert registration[1] & 8  # HB_SERVICE_AUDIO_POWER, once across re-entry
    assert events("BGCUES") == [(1, 9)]
    assert not events("RAPHK") and not events("BGFAIL") and not events("BGEDGE")
    keys, results = events("BGKEY"), events("BGRESULT")
    print("Home keys", keys, "results", results, "return", events("BGRETURN"))
    assert [code for code, _ in keys] == [1, 2, 3, 1, 2, 3]
    assert [playing for _, playing in results] == [0, 0, 0, 1, 1, 1]
    assert 4500 < results[0][0] < 7488 and keys[1][1] == results[0][0]
    assert results[1:3] == [(7488, 0), (0, 0)] and keys[3][1] == 0
    assert 0 < keys[4][1] < 6888 and 9488 < keys[5][1] < 11128
    assert all(7488 <= pos < 7600 for pos, _ in results[4:])
    assert events("BGRETURN")[0][0] > 8400
    assert sum(row.startswith("LAUNCH ") for row in rows) == 2
    run, = work.glob("nano7-run-*")
    assert (run / "home.png").read_bytes() == (run / "after.png").read_bytes()
elif scenario == "keys":
    lines = (work / 'trace.txt').read_text().splitlines()
    entries = [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, lines)
               if tag == "HBKEY"]
    if entries != [(1, 1), (2, 2), (3, 3), (5, 4), (4, 5)]:
        raise RuntimeError(f"unexpected gestures: {entries}")
    raw = [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, lines)
           if tag == "HBEDGE"]
    if raw != [(3 + i % 2, i+1) for i in range(14)]:
        raise RuntimeError(f"unexpected raw edges: {raw}")
    for tag in ("HBDOWN", "HBUP"):
        if sum(line.startswith(tag + " ") for line in lines) != 7:
            raise RuntimeError(f"expected seven {tag} edges")
elif scenario in ("touch2_demo", "feedback"):
    from PIL import Image
    run, = work.glob("nano7-run-*")
    def screenshot(name):
        return Image.open(run / (name + ".png")).convert("RGB")
    if scenario == "touch2_demo":
        def ink(name):
            im = screenshot(name).crop((0, 70, 240, 350))
            return sum(n for n, (r, g, b) in im.getcolors(100000) if b > 220 and r < 150)
        if not 800 < ink("before") < ink("after"):
            raise RuntimeError("arrow missing or failed to grow")
    else:
        # A corner of the center HUD and a point inside the left level bar.
        for name in ("custom", "custom2"):
            im = screenshot(name)
            if im.getpixel((60, 150)) != (16, 36, 42) or im.getpixel((8, 150))[1] < 200:
                raise RuntimeError("expected only the custom bar")
        if screenshot("stock").getpixel((60, 150)) == (16, 36, 42):
            raise RuntimeError("stock panel did not return")
print('PASS', work)
