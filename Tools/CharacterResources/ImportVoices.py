"""Import every resolved voice and SFX sample as a project-local PCM asset."""
import argparse
import collections
import json
from pathlib import Path
import re
import shutil
import wave


def import_library(source, content):
    manifest = json.loads((source / 'audio-manifest.json').read_text(encoding='utf-8-sig'))
    name = source.name
    if name != manifest['Character']:
        raise ValueError(f"Unexpected character in {source}")
    root = Path("Characters", name, "Audio")
    clips = []
    ids = set()
    totals = collections.Counter()
    for entry in manifest['Audio']:
        path = Path(entry['File'])
        locale = entry['Locale']
        if (path.parts != ('Client', 'Audio', locale, path.name) or path.suffix != '.wav'
                or locale in ('.', '..') or not (source / path).resolve().is_relative_to(source.resolve())):
            raise ValueError(path)
        with wave.open(str(source / path), 'rb') as f:
            if (f.getcomptype() != 'NONE' or f.getsampwidth() != 2 or f.getnframes() == 0
                    or f.getnchannels() != entry['Channels'] or f.getframerate() != entry['SampleRate']):
                raise ValueError(f"Unexpected PCM data in {path}")
        key = locale + '/' + path.stem
        if key in ids:
            raise ValueError(f"Duplicate clip {key}")
        ids.add(key)
        file = root / locale / path.name
        (content / file).parent.mkdir(parents=True, exist_ok=True)
        if not (content / file).exists() or (content / file).read_bytes() != (source / path).read_bytes():
            shutil.copyfile(source / path, content / file)
        label = path.stem.split('__')[0]
        label = re.sub(r'^VO_Game_(Battle_Dia_|Explore_)?', '', label)
        label = re.sub(r'^C\d+_', '', label).replace('_', ' ')
        events = sorted({event['Event'] for event in entry['Events']})
        clips.append(dict(id=key, name=label, locale=locale, file=file.as_posix(), events=events))
        totals[locale, label] += 1
    if len(clips) != manifest['VerifiedWav'] or len(clips) != len(list((source / 'Client/Audio').rglob('*.wav'))):
        raise ValueError(f"Source manifest count mismatch for {name}")
    clips.sort(key=lambda c: (c['locale'] != 'Chinese', c['locale'] != 'Japanese',
                              c['locale'], c['name'], c['id']))
    numbers = collections.Counter()
    for clip in clips:
        key = clip['locale'], clip['name']
        if totals[key] > 1:
            numbers[key] += 1
            clip['name'] += f" ({numbers[key]})"
    output = content / root / (name + '.voices')
    output.write_text(json.dumps({'clips': clips}, indent=2, ensure_ascii=False) + '\n', encoding='utf-8', newline='\n')
    print(f"{name}: {len(clips)} clips, first {clips[0]['id']}")


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('resources', type=Path)
    parser.add_argument('--content', type=Path, default=Path('Projects/HatsuneMiku/Content'))
    args = parser.parse_args()
    for item in sorted(args.resources.glob('*/audio-manifest.json')):
        import_library(item.parent, args.content)
