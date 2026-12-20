"""NanoEmu only. Invoke through trochia run after reserving the QEMU slot."""
import argparse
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
if args.audiod:
    (files / 'Library/audiod.hbapp').write_bytes(wrap_slot(
        (ROOT / 'system/audiod/build/audiod.hbapp').read_bytes()))
ra.launch(opts, work, steps)
print('PASS', work)
