"""Rebuild Cinderella's finger crease weights on a freshly exported skin.

Run once on the original glTF and write a candidate skeletal buffer to a
separate location. Skin and SkinOutline use the same accessors. The base
mesh, inverse binds, all other sections and all animation tracks stay intact.
"""
import argparse
import json
from pathlib import Path

import numpy as np


DIGITS = ('index', 'middle', 'ring', 'pinky')


def finger_space(points, rest, side):
    # Mirrored hand axes on this rig. In this space +X leads to the fingertip
    # and -Z faces into the crease when the joint flexes around Y.
    local = (points - rest[:3, 3]) @ rest[:3, :3]
    return local if side == 'l' else -local


def smooth_web(points, joints, weights, names, rest, side):
    """Relax discontinuities at the knuckles without assigning new fingers."""
    bones = [f'hand_{side}'] + [f'{digit}_01_{side}' for digit in DIGITS]
    indices = [names.index(name) for name in bones]
    w = np.stack([(weights * (joints == i)).sum(1) for i in indices], axis=1)
    total = w.sum(1)
    active = (total > .85) & (w[:, 0] > 0) & (w[:, 0] < total - .015)
    ids = np.flatnonzero(total > .85)
    xyz, nearby = points[ids], w[ids]
    # The web spans neighbouring finger bases. Use a weighted local axis
    # and blend a quarter of the way toward a continuous flexion gradient.
    axes = np.stack([finger_space(xyz, rest[n], side) for n in bones[1:]], axis=1)
    fingers = nearby[:, 1:]
    finger_sum = np.maximum(1.e-9, fingers.sum(1)[:, None])
    local = (axes * fingers[:, :, None]).sum(1) / finger_sum
    blend = np.clip((-local[:, 2] - .001) / .005, 0., 1.)
    blend *= np.clip((.022 - abs(local[:, 0])) / .008, 0., 1.)
    target = total[ids] * np.clip(.5 - local[:, 0] / (.024 * 1.35), 0., 1.)
    correction = (target - nearby[:, 0]) * blend * .25 * active[ids]
    nearby[:, 1:] -= correction[:, None] * fingers / finger_sum
    nearby[:, 0] += correction

    # A 4 mm rest-space kernel also reaches duplicated vertices at UV seams.
    centers = np.flatnonzero(active[ids])
    d2 = ((xyz[centers, None] - xyz[None]) ** 2).sum(-1)
    kernel = np.exp(-.5 * d2 / .004 ** 2)
    mean = (kernel @ nearby) / kernel.sum(1, keepdims=True)
    for i, new in zip(ids[centers], nearby[centers] * .05 + mean * .95):
        new[w[i] <= 0] = 0
        new *= total[i] / new.sum()
        for k, index in enumerate(indices):
            if w[i, k] > 0:
                weights[i, np.argmax(joints[i] == index)] = new[k]


def smooth_crease(points, joints, weights, names, rest, digit, segment):
    """Limit the inner weight gradient using the local thickness at the joint."""
    sides = []
    for side in ('l', 'r'):
        first, second = [names.index(f'{digit}_0{i}_{side}') for i in (segment-1, segment)]
        local = finger_space(points, rest[names[second]], side)
        section = ((joints == second) & (weights > 0)).any(1) & (abs(local[:, 0]) < .003)
        radius = np.percentile(-local[section, 2], 98)
        if radius <= 0:
            raise ValueError(f'Unexpected finger axes for {names[second]}')
        sides.append((first, second, local, radius))
    # The same radius on both sides prevents tiny bind-pose asymmetries
    # from giving one hand a sharper crease.
    thickness = np.mean([s[-1] for s in sides])
    for first, second, local, _ in sides:
        axial = local[:, 0] / thickness
        inward = -local[:, 2] / thickness
        a = (weights * (joints == first)).sum(1)
        b = (weights * (joints == second)).sum(1)
        total = a + b
        width = 1.4
        # Extend only into free influence slots. Never evict another joint.
        available = ((a > 0) & (b > 0)) | ((weights == 0).any(1) & (abs(axial) < width))
        blend = np.clip((inward - .04) / .75, 0., 1.)
        blend = blend * blend * (3 - 2 * blend)
        blend *= np.clip((width * 1.45 - abs(axial)) / (.45 * width), 0., 1.)
        ideal = total * np.clip(.5 + .5 * axial / width, 0., 1.)
        distal = b + blend * (ideal - b)
        for i in np.flatnonzero(available & (total > .86) & (abs(distal - b) > 1e-5)):
            u = np.argmax(joints[i] == first) if a[i] else np.argmin(weights[i])
            v = np.argmax(joints[i] == second) if b[i] else np.argmin(weights[i])
            joints[i, u], joints[i, v] = first, second
            weights[i, u], weights[i, v] = total[i] - distal[i], distal[i]


def rebuild(character, output):
    model = json.loads((character / 'Cinderella-Skeletal.gltf').read_bytes())
    skin, = model['skins']
    names = [model['nodes'][i]['name'] for i in skin['joints']]
    bones = json.loads((character / skin['extras']['mikuSkeleton']).read_bytes())['bones']
    rest = {'': np.eye(4)}
    for b in bones:
        rest[b['name']] = rest[b['parent']] @ np.reshape(b['localBind'], (4, 4)).T
    attrs, = [p['attributes'] for mesh in model['meshes'] for p in mesh['primitives']
              if model['materials'][p['material']]['name'] == 'Skin']
    source = character / 'Cinderella-Skeletal.bin'
    if source.resolve() == output.resolve():
        raise ValueError('Write a separate candidate buffer for comparison')
    data = bytearray(source.read_bytes())

    def view(name, code, size):
        accessor = model['accessors'][attrs[name]]
        block = model['bufferViews'][accessor['bufferView']]
        dtype = {5123: '<u2', 5126: '<f4'}[code]
        if (accessor['type'] != f'VEC{size}' or accessor['componentType'] != code or
                model['buffers'][block['buffer']]['uri'] != source.name or
                'sparse' in accessor or 'byteStride' in block):
            raise ValueError(f'Unexpected skeletal buffer layout for {name}')
        offset = block.get('byteOffset', 0) + accessor.get('byteOffset', 0)
        return np.frombuffer(data, dtype, accessor['count'] * size, offset).reshape(-1, size)

    points, joints, weights = view('POSITION', 5126, 3), view('JOINTS_0', 5123, 4), view('WEIGHTS_0', 5126, 4)
    old = weights.copy()
    for side in ('l', 'r'):
        smooth_web(points, joints, weights, names, rest, side)
    for digit in DIGITS:
        for segment in (2, 3):
            smooth_crease(points, joints, weights, names, rest, digit, segment)
    changed = np.flatnonzero((old != weights).any(1))
    order = np.argsort(-weights[changed], axis=1, kind='stable')
    for array in (joints, weights):
        array[changed] = np.take_along_axis(array[changed], order, axis=1)
    if (np.min(weights) < 0 or not np.isfinite(weights).all() or
            not np.allclose(weights.sum(1), old.sum(1), atol=1e-6, rtol=0)):
        raise ValueError('Invalid hand influences')
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(data)
    print(f'{len(changed)} of {len(weights)} Skin vertices adjusted in {output}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--character', type=Path, default=Path('Projects/HatsuneMiku/Content/Characters/Cinderella'))
    parser.add_argument('--output', type=Path, required=True, help='Path for the candidate Cinderella-Skeletal.bin')
    args = parser.parse_args()
    rebuild(args.character, args.output)
