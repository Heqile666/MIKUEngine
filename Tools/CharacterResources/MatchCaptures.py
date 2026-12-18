"""Compare original DXIL from the two RenderDoc exports with client shader archives.

python Tools/CharacterResources/MatchCaptures.py CharacterResources Build/Exports

Use the export layout in Docs/CharacterMaterialPrograms.md. SilverPalace provides
one VS/PS pair per character slot. The sibling CharacterMigration/Fidelity/DXIL
exports add pixel programs from other passes, keyed by draw event. PixelMaterials
lists candidates, not a unique assignment. Vertex programs are widely shared.
An empty Roles field means no byte-for-byte match in the three archives.
"""
import argparse
from collections import defaultdict
import csv
import hashlib
import json
from pathlib import Path

from ShaderArchive import ShaderArchive, check_container


TABLE = Path(__file__).with_name('CapturePrograms.csv')
FIELDS = ('Capture', 'Frame', 'Event', 'Slot', 'Stage', 'ResourceID', 'BytecodeSHA256',
          'Roles', 'ShaderHashes', 'PixelMaterials')


def client_index(resources):
    """Index complete containers. UE shader IDs alone cannot identify a capture."""
    hits = defaultdict(lambda: (set(), set(), set()))
    for role in ('Alf', 'Cinderella', 'Feisi'):
        archive = ShaderArchive(resources / role)
        for material, entry, digest in archive.material_programs('PCD3D_SM6'):
            roles, hashes, materials = hits[entry['Stage'], digest]
            roles.add(role)
            hashes.add(entry['ShaderHash'])
            if entry['Stage'] == 'Pixel':
                materials.add(material)
    return hits


def capture_rows(exports, role, hits):
    base = exports / 'SilverPalace' / role
    fidelity = exports.parent / 'CharacterMigration/Fidelity/DXIL' / role
    frame = json.loads((base / 'index.json').read_bytes())['frame']
    slots = json.loads((base / 'Shaders/index.json').read_bytes())
    draws = json.loads((exports / role / 'draw.json').read_bytes())
    programs = {}

    def record(event, slot, stage, resource, file):
        key = event, slot, stage, resource
        if draws[str(event)]['ps' if stage == 'Pixel' else 'vs'] != resource:
            raise ValueError(f'{role} draw mismatch: {key}')
        blob = file.read_bytes()
        check_container(blob, 'dxil', stage)
        digest = hashlib.sha256(blob).hexdigest()
        if programs.setdefault(key, digest) != digest:
            raise ValueError(f'{role} conflicting bytecode: {key}')

    for slot, row in slots.items():
        for tag, stage in (('vs', 'Vertex'), ('ps', 'Pixel')):
            name = row[tag]
            record(row['event'], slot, stage, int(name.split('_')[1]), base / 'Shaders' / (name + '.dxil'))

    if not any(fidelity.glob('event*.json')):
        raise FileNotFoundError(f'Missing pixel shader exports in {fidelity}')
    for path in fidelity.glob('event*.json'):
        row = json.loads(path.read_bytes())
        resource = row['shader']
        for slot in slots.keys() & set(row['slots']):
            record(row['event'], slot, 'Pixel', resource, fidelity / f'{resource}.bin')

    for key, digest in sorted(programs.items()):
        groups = hits[key[2], digest]
        yield (role, frame, *key, digest, *('|'.join(sorted(values)) for values in groups))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('resources', type=Path)
    parser.add_argument('exports', type=Path)
    args = parser.parse_args()
    hits = client_index(args.resources)
    rows = []
    for role in ('Cinderella', 'Feisi'):
        captured = list(capture_rows(args.exports, role, hits))
        matched = sum(role in row[7].split('|') for row in captured)
        print(f'{role}: {matched}/{len(captured)} slot/event/stage rows match this client archive')
        rows.extend(captured)
    with TABLE.open('w', encoding='utf-8', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow(FIELDS)
        writer.writerows(rows)


if __name__ == '__main__':
    main()
