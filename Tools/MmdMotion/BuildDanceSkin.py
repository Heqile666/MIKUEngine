"""Build a dance skin from the original export, without changing other scenes.

Each regional pass starts at the original mesh. Merge complete influences per
vertex and reject overlap, unrelated binary edits and non-normalized weights.
Run again after re-exporting the character.
"""
import argparse
import json
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np

import ElbowSkin
import HandSkin
import ShoulderSkin


def build(character, grip=None, output_bin=None):
    source = character / 'Cinderella-Skeletal.gltf'
    doc = json.loads(source.read_bytes())
    skin, = [p for p in doc['meshes'][0]['primitives']
             if doc['materials'][p['material']]['name'] == 'Skin']
    body, = [b for b in doc['buffers'] if b['uri'] == 'Cinderella-Skeletal.bin']
    original = (character / body['uri']).read_bytes()
    result = bytearray(original)
    if len(original) != body['byteLength']:
        raise ValueError('Truncated character data')

    def views(buffer):
        for key, code, dtype in [('JOINTS_0', 5123, '<u2'), ('WEIGHTS_0', 5126, '<f4')]:
            a = doc['accessors'][skin['attributes'][key]]
            v = doc['bufferViews'][a['bufferView']]
            if (doc['buffers'][v['buffer']] != body or a['componentType'] != code
                    or a['type'] != 'VEC4' or 'byteStride' in v):
                raise ValueError('Unexpected layout for '+key)
            offset = v.get('byteOffset', 0)+a.get('byteOffset', 0)
            yield np.frombuffer(buffer, dtype, 4*a['count'], offset).reshape(-1, 4)

    before_ids, before = views(original)
    ids, weights = views(result)
    assigned = np.zeros(len(ids), dtype=bool)
    with TemporaryDirectory() as directory:
        temp = Path(directory)
        hands = temp / 'hands.bin'
        elbows = temp / 'elbows.bin'
        HandSkin.rebuild(character, hands)
        ElbowSkin.build_candidate(source, elbows)
        shoulders = Path(ShoulderSkin.stage(source, temp)['file'])
        for path in (hands, elbows, shoulders):
            block = bytearray(path.read_bytes())
            joints, values = views(block)
            changed = ((joints != before_ids) | (values != before)).any(1)
            if (changed & assigned).any():
                raise ValueError('Regional weight edits overlap at '+path.name)
            assigned |= changed
            ids[changed], weights[changed] = joints[changed], values[changed]
            print(path.name, int(changed.sum()), 'skin vertices')
            joints[:], values[:] = before_ids, before
            if block != original:
                raise ValueError('Unexpected changes outside skinning: '+path.name)
    if (not np.isfinite(weights).all() or weights.min() < 0
            or not np.allclose(weights.sum(1), 1., atol=1.e-6, rtol=0)
            or ids.max() >= len(doc['skins'][0]['joints'])):
        raise ValueError('Invalid skin influences')
    if grip is not None:
        import GloveSkin
        GloveSkin.fit(character, doc, result, grip)
    if output_bin is not None:
        # Keep the character and its descriptor untouched for a candidate build.
        with output_bin.open('xb') as stream:
            stream.write(result)
        return
    body['uri'] = 'Cinderella-Dance.bin'
    (character / body['uri']).write_bytes(result)
    out = character / 'Cinderella-Dance.gltf'
    out.write_text(json.dumps(doc, ensure_ascii=False, separators=(',', ':')), encoding='utf8')
    print(out, int(assigned.sum()), 'of', len(ids), 'skin vertices')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--character', type=Path,
                        default=Path('Projects/HatsuneMiku/Content/Characters/Cinderella'))
    parser.add_argument('--grip', type=Path, help='Fit the glove to the left microphone using MicrophoneGrip.json')
    parser.add_argument('--output-bin', type=Path, help='Write only a new candidate buffer at this path')
    args = parser.parse_args()
    build(args.character, args.grip, args.output_bin)
