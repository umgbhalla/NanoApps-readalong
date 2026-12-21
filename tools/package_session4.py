"""Build the RC6 disk-only archive from clean ARM outputs and pinned fixtures."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import zipfile

from package_app import MANIFEST, identity, manifest_for
from vocalizer_book import build
from wrap_resident_slot import ABI, FIRMWARE, validate_slot, wrap_slot

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / 'docs/platform'
RELEASES = DOCS / 'releases'
READER = 'cdcdeeaf041658d768d45bc25b4c516fef51ae79'
APPS = {'ReadAlong': 'ReadAlong-Vocalizer-RC5.4.zip', 'Landscape': 'Landscape-RC5.5.zip'}


def git(repo, *args):
    return subprocess.check_output(['git', '-C', repo, *args])


def app_files(name, archive, version):
    prefix = name + '.nanoapp/'
    expected = [prefix + f for f in ('manifest.napp', 'app.hbapp', 'icon.bin')]
    with zipfile.ZipFile(archive) as z:
        if sorted(z.namelist()) != sorted(expected):
            raise ValueError(f'unexpected package contents in {name}')
        manifest, payload, icon = (z.read(f) for f in expected)
    bundle = manifest[MANIFEST.size:]
    minimum = MANIFEST.unpack_from(manifest)[4]
    if (minimum > version or identity(bundle) != 'hb.' + name.lower()
            or manifest != manifest_for(bundle, payload, icon, minimum)):
        raise ValueError(f'incompatible app or corrupt manifest in {name}')
    return dict(zip(expected, (manifest, payload, icon)))


def fixture(repo):
    with tempfile.TemporaryDirectory() as tmp:
        dest = Path(tmp) / 'lantern-voice'
        chapters = [Path(tmp) / name for name in ('ch01.txt', 'ch02.txt')]
        for ch in chapters:
            ch.write_bytes(git(repo, 'show', f'{READER}:fixture/dist/the-lantern-keeper/chapters/{ch.name}'))
        build(dest, 'The Lantern Keeper', 'ReadAlong Fixture Authors', chapters)
        return {p.relative_to(dest.parent).as_posix(): p.read_bytes()
                for p in dest.rglob('*') if p.is_file()}


def package(source, repo, output):
    commit = git(ROOT, 'rev-parse', '--verify', source + '^{commit}').decode().strip()
    version = int(git(ROOT, 'show', '-s', '--format=%ct', commit))
    files = {'SESSION4.md': git(ROOT, 'show', commit + ':docs/platform/SESSION4.md')}
    with zipfile.ZipFile(RELEASES / 'NanoApps-RC5.5.zip') as prior:
        for name in ('resident', 'audiod', 'positiond', 'resumed', 'speechd'):
            target = 'silver_resident' if name == 'resident' else name
            payload = (ROOT / 'system' / target / 'build' / (target + '.hbapp')).read_bytes()
            key = f'Library/{name}.hbapp'
            expected, old_version = validate_slot(prior.read(key))
            if payload != expected or version <= old_version:
                raise ValueError(f'{target} differs from the tested image or version is stale')
            files[key] = wrap_slot(payload, version)
            if validate_slot(files[key]) != (payload, version):
                raise ValueError(f'{target} failed slot validation')
    for name, archive in APPS.items():
        files.update({'optional/Apps/' + k: v for k, v in
                      app_files(name, RELEASES / archive, version).items()})
    files.update({'optional/Data/ReadAlong/books/' + k: v for k, v in fixture(repo).items()})
    meta = dict(release='RC6', source_commit=commit, resident_version=version,
                abi=ABI, firmware=hex(FIRMWARE), build='39A10023', apps=APPS,
                reader_base=READER, reader_patch='docs/platform/readalong-vocalizer-rc6.patch',
                compiler=subprocess.check_output(['arm-none-eabi-gcc', '-dumpfullversion'],
                                                 text=True).strip())
    files['build.json'] = (json.dumps(meta, indent=2, sort_keys=True) + '\n').encode()
    files['SHA256SUMS'] = ''.join(f'{hashlib.sha256(data).hexdigest()}  {key}\n'
                                  for key, data in sorted(files.items())).encode()
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        pending = Path(tmp) / 'RC6.zip'
        with zipfile.ZipFile(pending, 'w') as z:
            for key, data in sorted(files.items()):
                item = zipfile.ZipInfo(key)
                item.external_attr = 0o100644 << 16
                z.writestr(item, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
        with zipfile.ZipFile(pending) as z:
            if z.namelist() != sorted(files) or any(z.read(k) != v for k, v in files.items()):
                raise ValueError('archive failed readback')
        pending.replace(output)
    print(hashlib.sha256(output.read_bytes()).hexdigest(), output)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', help='RC6 source commit')
    parser.add_argument('output', type=Path)
    parser.add_argument('--reader-repo', type=Path, default=ROOT.parent / 'ipod-readalong')
    args = parser.parse_args()
    package(args.source, args.reader_repo, args.output)
