"""Fit a glove to a held microphone when rebuilding the dance skin.

Work in the gripping hand's frame, in metres. Only the glove's bind positions
change, leaving the rig, grip, skin weights and rigid prop untouched.
"""
import json

import numpy as np

from ArmContactMesh import _crossing
from RetargetPmdDance import matrix, mesh_reader


def norm(x):
    return np.linalg.norm(x, axis=-1)


def intersections(left, right):
    """Return triangle pairs so an old seam never hides a new skin crossing."""
    lo, hi = right.min(1), right.max(1)
    pairs = set()
    for start in range(0, len(left), 64):
        batch = left[start:start+64]
        a, b = batch.min(1), batch.max(1)
        overlap = (a[:, :1] < hi[:, 0]) & (b[:, :1] > lo[:, 0])
        for k in (1, 2):
            overlap &= (a[:, k, None] < hi[:, k]) & (b[:, k, None] > lo[:, k])
        i, j = np.nonzero(overlap)
        if len(i) and _crossing(batch[i], right[j]):
            for u, v in zip(i, j):
                if _crossing(batch[u:u+1], right[v:v+1]):
                    pairs.add((start+int(u), int(v)))
    return pairs


def handle(character, hand, rest):
    model, read = mesh_reader(character/'Microphone/Microphone-Left-Skeletal.gltf')
    names = np.array([model['nodes'][i]['name'] for i in model['skins'][0]['joints']])
    faces = []
    for part in model['meshes'][0]['primitives']:
        attrs = part['attributes']
        if np.any(names[read(attrs['JOINTS_0'])][read(attrs['WEIGHTS_0']) > 0] != hand):
            raise ValueError('Expected a rigid hand-bound prop')
        p = read(attrs['POSITION'])
        faces.append(p[read(part['indices']).reshape(-1, 3)])
    inverse = np.linalg.inv(rest[hand])
    return np.concatenate(faces) @ inverse[:3, :3].T + inverse[:3, 3]


def shaft_planes(prop):
    # Fit the actual long tube facets. A single radius from the broad collar
    # would push the glove away even where the handle is much narrower.
    points = prop.reshape(-1, 3)
    center = points.mean(0)
    axis = np.linalg.eigh(np.cov(points.T))[1][:, -1]
    axial = (prop - center) @ axis
    span = axial[np.ptp(axial, axis=1).argmax()]
    lo, hi = span.min(), span.max()
    band = (axial.min(1) <= lo+.001) & (axial.max(1) >= hi-.001)
    shell = prop[band]
    a, b, c = shell.transpose(1, 0, 2)
    n = np.cross(b-a, c-a)
    n /= norm(n)[:, None]
    n[np.sum(n*(a-center), axis=1) < 0] *= -1
    plane = np.sum(n*a, axis=1)
    if (len(shell) < 6 or not np.isfinite(n).all()
            or (shell.reshape(-1, 3) @ n.T - plane).max() > .00002):
        raise ValueError('Expected a convex microphone shaft')
    return center, axis, lo, hi, n, plane


def project(glove, faces, fixed, skin, prop):
    cuts = intersections(glove[faces], prop)
    if not cuts:
        return np.zeros_like(glove)
    center, axis, lo, hi, planes, bounds = shaft_planes(prop)
    # Weld UV splits and keep the wrist, sewn skin edges and the rest of
    # the material fixed. The same material may include a dress and train.
    used = np.unique(faces)
    p, weld = np.unique(glove[used].round(8), axis=0, return_inverse=True)
    ids = np.full(len(glove), -1, int)
    ids[used] = weld.ravel()
    tri = ids[faces]
    near = np.unique(tri[[i for i, _ in cuts]])
    distance = norm(p[:, None]-p[near]).min(1)
    mobility = np.clip(2.-distance/.006, 0., 1.)
    mobility[ids[used[fixed[used]]]] = 0.
    active = np.flatnonzero(mobility)
    seam = norm(p[active, None]-skin).min(1)
    mobility[active] *= np.clip((seam-.00008)/.0012, 0., 1.)
    active = np.flatnonzero(mobility)

    # Inverse of the anchored graph Laplacian spreads a local normal push
    # along adjacent glove edges, without coupling spatially close fingers.
    edges = np.concatenate([tri[:, [k, (k+1)%3]] for k in range(3)])
    i, j = np.unique(np.sort(edges, axis=1), axis=0).T
    lap = np.zeros((len(p), len(p)))
    lap[i, j] = lap[j, i] = -np.clip(.003/np.maximum(norm(p[i]-p[j]), .001), .2, 2.)
    np.fill_diagonal(lap, 0.)
    np.fill_diagonal(lap, -lap.sum(1))
    block = np.ix_(active, active)
    kernel = np.zeros_like(lap)
    kernel[block] = np.linalg.inv(np.diag(1./mobility[active]**2) + 1.8*lap[block])
    delta = np.zeros_like(p)
    # Contact can be deepest inside a triangle even with all corners clear.
    level = 12
    samples = np.array([[i, j, level-i-j] for i in range(level+1)
                        for j in range(level+1-i)]) / level
    band = tri[(mobility[tri] > 0).any(1)]
    for _ in range(24):
        worst = 0.
        for t in band:
            x = samples @ (p[t]+delta[t])
            depth = (x-center) @ axis
            valid = (depth > lo) & (depth < hi)
            if not valid.any():
                continue
            gaps = x @ planes.T - bounds
            index = np.argmin(np.where(valid, gaps.max(1), np.inf))
            plane = gaps[index].argmax()
            push = .00012 - gaps[index, plane]
            if push <= 1.e-7:
                continue
            w = samples[index]
            influence = kernel[:, t] @ w
            scale = w @ influence[t]
            if scale < 1.e-12:
                raise ValueError('The shaft crosses a fixed skin seam')
            delta += influence[:, None] * planes[plane] * (push/scale)
            worst = max(worst, push)
        if worst == 0.:
            break
    if not np.isfinite(delta).all() or norm(delta).max() > .0015:
        raise ValueError('Grip requires more than a local glove correction')
    result = np.zeros_like(glove)
    result[used] = delta[ids[used]]
    return result


def fit(character, doc, buffer, grip):
    """Apply to the merged dance buffer, before its URI is changed."""
    hand = 'hand_l'
    angles = json.loads(grip.read_bytes())
    expected = {f'{digit}_0{i}' for digit in ('thumb', 'index', 'middle', 'ring', 'pinky')
                for i in (1, 2, 3)}
    if set(angles) != expected:
        raise ValueError('Expected fifteen finger joints without side suffixes')
    rotations = {k+'_l': np.asarray(v, float) for k, v in angles.items()}
    skin = doc['skins'][0]
    skeleton = json.loads((character/skin['extras']['mikuSkeleton']).read_bytes())
    rest, pose = {'': np.eye(4)}, {'': np.eye(4)}
    for bone in skeleton['bones']:
        name, parent = bone['name'], bone['parent']
        local = np.reshape(bone['localBind'], (4, 4)).T
        rest[name] = rest[parent] @ local
        pose[name] = pose[parent] @ local
        if name in rotations:
            q = rotations[name]
            if q.shape != (4,) or not np.isclose(norm(q), 1., atol=1.e-6):
                raise ValueError('Invalid finger rotation for '+name)
            pose[name][:3, :3] = pose[name][:3, :3] @ matrix(q[None])[0]
    names = np.array([doc['nodes'][i]['name'] for i in skin['joints']])
    held = np.isin(names, [hand, *rotations])
    inverse = np.linalg.inv(rest[hand])
    palette = np.stack([inverse @ pose[n] @ np.linalg.inv(rest[n]) if n in pose else np.eye(4)
                        for n in names])
    parts = {doc['materials'][p['material']]['name']: p for p in doc['meshes'][0]['primitives']}
    _, read = mesh_reader(character/'Cinderella-Skeletal.gltf')

    def draw(material):
        part = parts[material]
        def view(semantic, dtype, dim):
            acc = doc['accessors'][part['attributes'][semantic]]
            block = doc['bufferViews'][acc['bufferView']]
            if (doc['buffers'][block['buffer']]['uri'] != 'Cinderella-Skeletal.bin'
                    or 'byteStride' in block or acc['type'] != 'VEC'+str(dim)
                    or acc['componentType'] != (5123 if dtype == '<u2' else 5126)):
                raise ValueError('Unexpected '+material+' '+semantic+' layout')
            offset = block.get('byteOffset', 0)+acc.get('byteOffset', 0)
            return np.frombuffer(buffer, dtype, dim*acc['count'], offset).reshape(-1, dim)
        p, j, w = view('POSITION', '<f4', 3), view('JOINTS_0', '<u2', 4), view('WEIGHTS_0', '<f4', 4)
        blend = np.einsum('vi,vijk->vjk', w, palette[j])[:, :3]
        points = (blend[:, :, :3] @ p[..., None])[..., 0]+blend[:, :, 3]
        controlled = held[j[np.arange(len(p)), w.argmax(1)]]
        faces = read(part['indices']).reshape(-1, 3)
        fixed = ((w > 0) & ~held[j]).any(1)
        return points, faces[controlled[faces].all(1)], fixed, blend, p

    attrs = parts['DressTrain']['attributes']
    if parts['DressTrainOutline']['attributes'] != attrs:
        raise ValueError('The glove and outline must share their bind data')
    glove, faces, fixed, blend, positions = draw('DressTrain')
    body, triangles, *_ = draw('Skin')
    prop = handle(character, hand, rest)
    delta = project(glove, faces, fixed, body[np.unique(triangles)], prop)
    move = norm(delta) > 1.e-8
    if not move.any():
        return
    # Invert each vertex's blended linear transform. Inverting a single
    # dominant bone here would open a seam at the thumb web.
    positions[move] += np.linalg.solve(blend[move, :, :3], delta[move, :, None])[..., 0]
    corrected = (blend[:, :, :3] @ positions[..., None])[..., 0]+blend[:, :, 3]
    changed = faces[move[faces].any(1)]
    if intersections(corrected[faces], prop):
        raise ValueError('Residual glove and microphone crossing')
    previous = intersections(glove[changed], body[triangles])
    if intersections(corrected[changed], body[triangles]) - previous:
        raise ValueError('Glove adjustment introduced skin crossings')
    print('Glove vertices', int(move.sum()), 'maximum correction mm', norm(delta).max()*1000)
