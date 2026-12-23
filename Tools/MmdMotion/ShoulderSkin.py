"""Stage Cinderella's local skin-weight repairs in a separate directory.

Run once on an original skeletal glTF. Only the candidate skeletal .bin is
written. Mesh, rig, indices, UVs, texture references and bind pose stay fixed.
The operation uses bind geometry only and has no animation input.
"""
import argparse
import json
from pathlib import Path

import numpy as np


def _smooth(x):
    x = np.clip(x, 0., 1.)
    return x*x*(3. - 2.*x)


def _patch(points, edges, joints, weights, bones, side, center, span, passes, power, limit, fixed):
    """Return new influences for a small joint-root patch.

    Diffuse along real edges. Preserve every weight outside the specified group,
    including existing tissue and twist controls at the hip. Never blend weights
    across the two legs even if their surfaces touch.
    """
    distance = np.linalg.norm((points - center) / span, axis=1)
    influence = np.sum((joints[:, :, None] == bones) * weights[:, :, None], axis=1)
    mass = influence.sum(1)
    alpha = _smooth((1. - distance) / .48) * _smooth((mass - .2) / .65)
    active = (alpha > 0.) & (side > .001) & ~fixed
    src, dst = edges
    use = active[src] & (side[dst] >= 0.) & (mass[dst] > .25)
    src, dst = src[use], dst[use]
    # A short edge with a large weight gradient is a common source of pinching.
    factor = np.maximum(.002, np.linalg.norm(points[src] - points[dst], axis=1))**(-power)
    factor /= np.bincount(src, weights=factor, minlength=len(points))[src]
    movable = np.unique(src)
    field = influence / np.maximum(mass[:, None], 1.e-8)
    for _ in range(passes):
        average = np.stack([np.bincount(src, weights=factor*column[dst], minlength=len(points))
                            for column in field.T], axis=1)
        field[movable] += .52 * alpha[movable, None] * (average[movable] - field[movable])

    for k in movable:
        slots = np.flatnonzero(np.isin(joints[k], bones) | (weights[k] == 0))
        # Stay within the four available slots and protect unrelated influences.
        # Keep the original support when the projection would displace a joint.
        order = np.argsort(-field[k])[:len(slots)]
        if np.any((influence[k] > 0) & ~np.isin(np.arange(len(bones)), order)):
            order = np.argsort(-influence[k])[:len(slots)]
        desired = field[k, order]
        if desired.sum() <= 0.:
            continue
        desired = desired * (mass[k] / desired.sum())
        delta = desired - influence[k, order]
        amount = .5 * np.sum(np.abs(delta))
        if amount < .002:
            continue
        desired = influence[k, order] + delta * min(1., limit / amount)
        ids, w = joints[k].copy(), weights[k].copy()
        ids[slots], w[slots] = 0, 0.
        ids[slots[:len(order)]], w[slots[:len(order)]] = bones[order], desired
        ix = np.argsort(-w)
        yield k, ids[ix], w[ix]


def repair_skin(points, joints, weights, triangles, names, bind, anchors=()):
    """Build the changed bind-position map on the welded Skin surface."""
    pos, first, weld = np.unique(points, axis=0, return_index=True, return_inverse=True)
    fixed = np.array([tuple(p) in anchors for p in pos])
    weld = weld.ravel()
    tris = weld[triangles]
    pairs = tris[:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2)
    pairs = np.unique(np.sort(pairs, axis=1), axis=0)
    pairs = pairs[pairs[:, 0] != pairs[:, 1]]
    edges = np.vstack((pairs, pairs[:, ::-1])).T
    by_name = {name: i for i, name in enumerate(names)}
    changes = {}
    center_x = bind[by_name['pelvis'], 0, 3]
    # Local patch radii in metres for this rig, relative to the two joints.
    for suffix, sign in (('_l', 1.), ('_r', -1.)):
        side = (pos[:, 0] - center_x) * sign
        shoulder = bind[by_name['upperarm'+suffix], :3, 3]
        hip = bind[by_name['thigh'+suffix], :3, 3]
        patches = (
            (shoulder + [.007*sign, -.042, -.006], [.065, .083, .093], 6, 1., .13,
             ('spine_03', 'clavicle'+suffix, 'upperarm'+suffix, 'upperarm_twist_01'+suffix)),
            # The tightly spaced inner-thigh rings need a wider stencil.
            # Square-root falloff avoids isolating these from longer edges.
            (hip + [-.042*sign, -.067, -.016], [.115, .089, .111], 36, .5, .24,
             ('pelvis', 'thigh'+suffix)),
        )
        for center, span, passes, power, limit, labels in patches:
            bones = np.array([by_name[name] for name in labels])
            for k, ids, values in _patch(pos, edges, joints[first], weights[first], bones,
                                         side, center, span, passes, power, limit, fixed):
                if values.min() < 0. or abs(float(values.sum()) - 1.) > 2.e-6:
                    raise ValueError("Invalid projected weights")
                src = first[k]
                changes[tuple(pos[k])] = (joints[src], weights[src], ids, values)
    return changes


def stage(path, out):
    model = json.loads(path.read_bytes())
    skin, = model['skins']
    names = [model['nodes'][i]['name'] for i in skin['joints']]
    parts = model['meshes'][0]['primitives']
    body, = [p for p in parts if model['materials'][p['material']]['name'] == 'Skin']
    buffers = {}

    def view(index):
        return model['bufferViews'][model['accessors'][index]['bufferView']]

    def read(index):
        a, v = model['accessors'][index], view(index)
        buffer = v['buffer']
        if buffer not in buffers:
            buffers[buffer] = bytearray((path.parent / model['buffers'][buffer]['uri']).read_bytes())
        dim = {'SCALAR': 1, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]
        dtype = np.dtype({5121: 'u1', 5123: '<u2', 5125: '<u4', 5126: '<f4'}[a['componentType']])
        offset = v.get('byteOffset', 0) + a.get('byteOffset', 0)
        stride = v.get('byteStride', dim*dtype.itemsize)
        return np.ndarray((a['count'], dim), dtype, buffers[buffer], offset, (stride, dtype.itemsize))

    attrs = body['attributes']
    target = view(attrs['WEIGHTS_0'])['buffer']
    source = path.parent / model['buffers'][target]['uri']
    dest = out / source.name
    if dest.resolve() == source.resolve():
        raise ValueError("Use a separate staging directory")
    # Never pull a seam away from its neighbours in a different material.
    # Their bind positions constrain the solve, including the clothing hem.
    anchors = set()
    for position in {p['attributes']['POSITION'] for p in parts} - {attrs['POSITION']}:
        anchors.update(map(tuple, read(position)))
    inverse = read(skin['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1)
    bind = np.linalg.inv(inverse.astype(float))
    changes = repair_skin(read(attrs['POSITION']), read(attrs['JOINTS_0']).copy(),
                          read(attrs['WEIGHTS_0']).copy(), read(body['indices']).reshape(-1, 3),
                          names, bind, anchors)

    # Copy changes to UV duplicates. Outline draws often alias these arrays.
    updated, seen = {}, set()
    for part in parts:
        attr = part['attributes']
        if 'JOINTS_0' not in attr or attr['POSITION'] != attrs['POSITION']:
            continue
        key = (attr['POSITION'], attr['JOINTS_0'], attr['WEIGHTS_0'])
        if key in seen:
            continue
        seen.add(key)
        coords, joint_ids, weights = map(read, key)
        slot = model['materials'][part['material']]['name']
        count = 0
        for k, p in enumerate(coords):
            change = changes.get(tuple(p))
            if change is None:
                continue
            before_ids, before_weights, ids, values = change
            if not (np.array_equal(before_ids, joint_ids[k]) and np.array_equal(before_weights, weights[k])):
                if slot == 'Skin':
                    raise ValueError("A welded vertex has conflicting bind weights")
                continue
            if any(view(index)['buffer'] != target for index in key[1:]):
                raise ValueError("Skin data split across writable buffers")
            joint_ids[k], weights[k] = ids, values
            count += 1
        if count:
            updated[slot] = count
    out.mkdir(parents=True, exist_ok=True)
    dest.write_bytes(buffers[target])
    return dict(file=str(dest), positions=len(changes), vertices=updated)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mesh', type=Path)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    print(json.dumps(stage(args.mesh, args.out), ensure_ascii=False))
