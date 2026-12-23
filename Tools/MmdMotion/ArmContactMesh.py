"""Offline intersections between skinned forearms, hands and a held prop.

Use the same skeleton-space bind and pose matrices as the dance baker. Only
proper surface crossings at supplied samples count. Touching, coplanar faces,
containment without a crossing and live secondary motion are outside this test.
"""
from pathlib import Path

import numpy as np

from RetargetPmdDance import mesh_reader


def _cut(tri, distances, line):
    """Interval along the planes' intersection, for triangles straddling a plane."""
    # The vertex alone on one side connects to both vertices on the other
    # side. One endpoint may lie exactly on the plane.
    single = np.where((distances > 0).sum(1) == 1,
                      distances.argmax(1), distances.argmin(1))
    rows = np.arange(len(tri))
    projection = np.einsum('nij,nj->ni', tri, line)
    origin = projection[rows, single]
    distance = distances[rows, single]

    def end(step):
        j = (single + step) % 3
        t = distance / (distance - distances[rows, j])
        return origin + t * (projection[rows, j] - origin)

    a, b = end(1), end(2)
    return np.minimum(a, b), np.maximum(a, b)


def _crossing(a, b, eps=1.e-7):
    """Test paired triangles in metres, rejecting edge-only and point contact."""
    def normal(t):
        return np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])

    def plane(t, other, n):
        d = np.einsum('nij,nj->ni', t - other[:, :1], n)
        tolerance = eps * np.linalg.norm(n, axis=1)
        return d, (d.min(1) < -tolerance) & (d.max(1) > tolerance)

    na, nb = normal(a), normal(b)
    da, sa = plane(a, b, nb)
    db, sb = plane(b, a, na)
    k = sa & sb
    if not k.any():
        return False
    line = np.cross(na[k], nb[k])
    lo, hi = _cut(a[k], da[k], line)
    low, high = _cut(b[k], db[k], line)
    overlap = np.minimum(hi, high) - np.maximum(lo, low)
    return bool(np.any(overlap > eps * np.linalg.norm(line, axis=1)))


def _intersects(a, b):
    """Bound temporary arrays even when two dense meshes overlap completely."""
    if len(a) > len(b):
        a, b = b, a
    alo, ahi = a.min(1), a.max(1)
    blo, bhi = b.min(1), b.max(1)
    for i in range(0, len(a), 128):
        for j in range(0, len(b), 512):
            x, y = np.nonzero(((alo[i:i+128, None] < bhi[j:j+512]) &
                               (ahi[i:i+128, None] > blo[j:j+512])).all(2))
            if len(x) and _crossing(a[i+x], b[j+y]):
                return True
    return False


def _candidates(points, triangles, lo, hi):
    vertices = points.T[triangles]
    return vertices[((vertices.min(1) < hi) & (vertices.max(1) > lo)).all(1)]


class _Part:
    """Pre-factor four-weight LBS into joint-local weighted positions."""
    def __init__(self, triangles, p, j, w, names, rest):
        ids, indices = np.unique(triangles, return_inverse=True)
        self.triangles = indices.reshape(-1, 3)
        j, w = j[ids], w[ids]
        rows, slots = np.nonzero(w > 0)
        joints, local = np.unique(j[rows, slots], return_inverse=True)
        self.names = tuple(names[i] for i in joints)
        inverse = np.stack([np.linalg.inv(rest[n]) for n in self.names])
        positions = np.column_stack((p[ids], np.ones(len(ids))))
        weighted = np.zeros((len(joints), 4, len(ids)))
        np.add.at(weighted, (local, slice(None), rows), positions[rows] * w[rows, slots, None])
        self.coeff = (inverse @ weighted).reshape(-1, len(ids))

    def skin(self, transforms, frames):
        rows = np.stack([transforms[n][frames] for n in self.names], axis=2)
        p = rows.reshape(len(frames)*3, -1) @ self.coeff
        p = p.reshape(len(frames), 3, -1)
        return p.min(2), p.max(2), p, self.triangles


def _regions(nodes):
    """Propagate side from each forearm through its helpers and fingers."""
    sides = np.zeros(len(nodes), dtype=np.int8)
    for i, node in enumerate(nodes):
        name = node.get('name', '')
        if name not in ('lowerarm_l', 'lowerarm_r', 'hand_l', 'hand_r'):
            continue
        stack = [i]
        while stack:
            k = stack.pop()
            if sides[k]:
                continue
            sides[k] = 1 if name.endswith('_l') else -1
            stack.extend(nodes[k].get('children', ()))
    return sides


class ArmContactMesh:
    """Keep the geometry fixed and reskin it on every query.

    body_path and prop are external-buffer glTF skins in the rest skeleton's
    model space. JOINTS_0 indices are local to each skin. hand identifies the
    fixed side and determines which arm may intentionally touch the prop.
    """
    def __init__(self, body_path, rest, hand='hand_l', prop=None):
        if hand not in ('hand_l', 'hand_r'):
            raise ValueError('Expected hand_l or hand_r')
        self.held, self.free = [], []
        holder = 1 if hand == 'hand_l' else -1
        self._load(body_path, rest, holder, False)
        if not self.held or not self.free:
            raise ValueError('Both forearms or hands must have skinned triangles')
        if prop is not None:
            before = len(self.held)
            self._load(prop, rest, holder, True)
            if len(self.held) == before:
                raise ValueError('Held prop must have skinned triangles')
        self.joints = tuple(sorted({n for part in self.held + self.free for n in part.names}))

    def _load(self, path, rest, holder, attached):
        model, read = mesh_reader(Path(path))
        nodes = model['nodes']
        regions = _regions(nodes)
        seen = {}
        for node in nodes:
            if 'mesh' not in node or 'skin' not in node:
                continue
            skeleton = model['skins'][node['skin']]['joints']
            names = [nodes[i]['name'] for i in skeleton]
            sides = regions[skeleton]
            for primitive in model['meshes'][node['mesh']]['primitives']:
                if primitive.get('mode', 4) != 4:
                    continue
                attrs = primitive['attributes']
                if 'WEIGHTS_1' in attrs:
                    raise ValueError('Expected a four-weight skin')
                accessors = tuple(attrs[k] for k in ('POSITION', 'JOINTS_0', 'WEIGHTS_0'))
                p, j, w = map(read, accessors)
                if w.dtype.kind == 'u':
                    w = w / np.iinfo(w.dtype).max
                indices = read(primitive['indices']) if 'indices' in primitive else np.arange(len(p))
                triangles = indices.reshape(-1, 3)
                if not len(triangles):
                    continue
                # Outline passes can reuse the exact surface with reversed winding.
                faces = np.sort(triangles, axis=1)
                previous = seen.setdefault((node['skin'], accessors), [])
                if any(np.array_equal(faces, old) for old in previous):
                    continue
                previous.append(faces)
                primary = sides[j[np.arange(len(j)), w.argmax(1)]]
                if attached:
                    if np.any(primary == -holder):
                        raise ValueError('Prop is skinned to the opposite hand')
                    self.held.append(_Part(triangles, p, j, w, names, rest))
                    continue
                # Include faces meeting the sleeve boundary, but never assign
                # a triangle to both sides at a shared seam.
                vote = primary[triangles].sum(1) * holder
                for parts, mask in ((self.held, vote > 0), (self.free, vote < 0)):
                    if mask.any():
                        parts.append(_Part(triangles[mask], p, j, w, names, rest))

    @staticmethod
    def _transforms(pose, names, count, fixed=None):
        values = dict(fixed or {})
        for name in names:
            if name not in values:
                m = np.asarray(pose(name))
                if m.ndim not in (2, 3) or m.shape[-2:] != (4, 4) or not np.isfinite(m).all():
                    raise ValueError(f'Expected finite 4x4 pose matrices for {name}')
                values[name] = m[..., :3, :]
        if count is None:
            count = max(len(m) if m.ndim == 3 else 1 for m in values.values())
        return count, {n: np.broadcast_to(m, (count, 3, 4)) for n, m in values.items()}

    def fixed(self, pose, count=None):
        """Snapshot only held-side transforms for repeated free-arm trials."""
        names = {n for part in self.held for n in part.names}
        _, transforms = self._transforms(pose, names, count)
        return {n: m.copy() for n, m in transforms.items()}

    def query(self, pose, count=None, *, active=None, fixed=None):
        """Return a bool per sample. pose(name) gives [N,4,4] or a static [4,4].

        Inactive samples are not evaluated and return False. Supply fixed only
        if all joints influencing the held arm and prop remain unchanged.
        """
        count, transforms = self._transforms(pose, self.joints, count, fixed)
        result = np.zeros(count, bool)
        if active is None:
            active = np.ones(count, bool)
        if np.shape(active) != (count,):
            raise ValueError('Expected one activity flag per pose sample')
        indices = np.flatnonzero(active)
        for start in range(0, len(indices), 32):
            frames = indices[start:start+32]
            free = [part.skin(transforms, frames) for part in self.free]
            for part in self.held:
                lo, hi, p, t = part.skin(transforms, frames)
                for low, high, q, u in free:
                    overlap = ((low < hi) & (high > lo)).all(1)
                    for k in np.flatnonzero(overlap & ~result[frames]):
                        a = _candidates(q[k], u, lo[k], hi[k])
                        if not len(a):
                            continue
                        b = _candidates(p[k], t, low[k], high[k])
                        if len(b) and _intersects(a, b):
                            result[frames[k]] = True
        return result
