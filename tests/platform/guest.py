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

parser = argparse.ArgumentParser()
parser.add_argument('app', type=Path, help='ZIP from start package')
parser.add_argument('scenario', type=Path)
parser.add_argument('--audiod', action='store_true')
args = parser.parse_args()
scenario = args.scenario.stem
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
ra.stage(opts, work)
boot = work / "boot.cjs"
boot.write_text(boot.read_text().replace("../../emulator/tools/", str(ra.TOOLS) + "/"))
files = work / 'Files'
(files / 'Library/resident.hbapp').write_bytes(wrap_slot(
    (ROOT / 'system/silver_resident/build/silver_resident.hbapp').read_bytes()))
if scenario == 'speech':
    (files / 'Data/speech-guest.flag').write_bytes(b'NanoEmu')
if scenario == 'services':
    (files / 'Library/positiond.hbapp').write_bytes(wrap_slot(
        (ROOT / 'system/positiond/build/positiond.hbapp').read_bytes()))
if scenario == 'resume':
    (files / 'Library/resumed.hbapp').write_bytes(wrap_slot(
        (ROOT / 'system/resumed/build/resumed.hbapp').read_bytes()))
if args.audiod or scenario in ('resume', 'services', 'unplug'):
    (files / 'Library/audiod.hbapp').write_bytes(wrap_slot(
        (ROOT / 'system/audiod/build/audiod.hbapp').read_bytes()))
ra.launch(opts, work, steps)
if scenario == "speech":
    from speech_check import check
    check(work)
elif scenario == "unplug":
    lines = (work / 'trace.txt').read_text().splitlines()
    events = [(int(a, 16), int(b, 16)) for tag, a, b in map(str.split, lines) if tag == "ANTENNA"]
    assert events == [(0x60001, 1), (0x60003, 1), (0x60003, 0), (0x60002, 1), (0x60003, 0)]
    held, replug = [line.split()[1:] for line in lines if line.startswith(("JACKHOLD", "REPLUG "))]
    assert held == replug and 1600 <= int(held[0], 16) <= 2000 and int(held[1], 16) == 1
    assert sum(line.startswith("UNPLUG ") for line in lines) == 1
    print("tuner events", events, "held", held)
elif scenario == "resume":
    from disk_patch import Fat32
    import re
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
    with next(work.glob("nano7-run-*/retail-disk.raw")).open("rb") as disk:
        fat = Fat32(disk, 0xc040 + 63)
        for name, cluster, size, _ in fat.entries(fat.lookup("/Data")[0]):
            if re.fullmatch(r"[0-9a-f]{8}\.hb[01]", name, re.I):
                assert size == 148
                (cold / 'Files/Data' / name).write_bytes(fat.read(fat.coff(cluster), size))
    assert len(list((cold / 'Files/Data').glob("*.[hH][bB]?"))) == 2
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
