"""Build a ReadAlong Vocalizer edition from ordered UTF-8 sentence files."""
import argparse
import json
from pathlib import Path
import re


def build(dest, title, author, chapters):
    if not re.fullmatch(r'[a-z0-9][a-z0-9_-]{0,39}', dest.name):
        raise ValueError('use a new lowercase book ID of up to 40 characters')
    if not 1 <= len(chapters) <= 128:
        raise ValueError('expected 1 to 128 chapter files')
    book = dict(id=dest.name, title=title, author=author, language='en')
    manifest = dict(format='ipod-readalong', version=1, narration='vocalizer',
                    book=book, chapters=[])
    texts = {}
    for i, path in enumerate(chapters, 1):
        text = path.read_text(encoding='utf-8-sig')
        lines = [line.strip() for line in text.splitlines()]
        if not 1 <= sum(bool(line) for line in lines) <= 768 or '\0' in text:
            raise ValueError(f'{path} needs 1 to 768 nonempty sentence lines without NUL')
        key = f'ch{i:02d}'
        name = f'chapters/{key}.txt'
        texts[name] = ('\n'.join(lines) + '\n').encode()
        if len(texts[name]) >= 98304:
            raise ValueError(f'{path} exceeds the chapter text buffer')
        manifest['chapters'].append(dict(id=key, title=path.stem, text=name))
    for value in (title, author, *(path.stem for path in chapters)):
        if not 0 < len(value.encode()) < 96 or not value.isprintable():
            raise ValueError('use printable titles and author of 1 to 95 UTF-8 bytes')
    dest.mkdir(parents=True, exist_ok=False)
    (dest / 'chapters').mkdir()
    for name, data in texts.items():
        (dest / name).write_bytes(data)
    (dest / 'manifest.json').write_text(json.dumps(manifest, ensure_ascii=False, indent=2)
                                        + '\n', encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('dest', type=Path, help='new directory named for the book ID')
    parser.add_argument('--title', required=True)
    parser.add_argument('--author', required=True)
    parser.add_argument('chapters', type=Path, nargs='+', help='one sentence per line')
    args = parser.parse_args()
    try:
        build(args.dest, args.title, args.author, args.chapters)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
