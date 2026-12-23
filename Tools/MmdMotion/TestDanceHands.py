"""Check every integer sample of a 60 Hz BindPerformance.blend on the CPU.

blender -b --factory-startup -t 2 Performance.blend --python-exit-code 1 \
    -P Tools/MmdMotion/TestDanceHands.py -- --output HandContacts.json

Run in a disposable background process. The input must be the dense linear
action produced by BindPerformance.py. Only the JSON report is written.
Counts are triangle intersections on the selected hand material and rigid prop.
Use --material DressTrain for the gloves and cuffs instead of the default Skin.
Outline duplicates, topological neighbours and contacts shorter than 5 um
are excluded. These tests do not classify tangencies or fully enclosed meshes.
"""
import argparse
import hashlib
import json
import sys
from collections import Counter
from pathlib import Path

import bpy
import numpy as np
from bpy_extras.anim_utils import action_get_channelbag_for_slot
from mathutils.bvhtree import BVHTree

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from RetargetPmdDance import matrix


DIGITS = ('thumb', 'index', 'middle', 'ring', 'pinky')


def vertices(obj):
    xyz = np.empty((len(obj.data.vertices), 3), dtype=np.float32)
    obj.data.vertices.foreach_get('co', xyz.ravel())
    transform = np.asarray(obj.matrix_world)
    return xyz @ transform[:3, :3].T + transform[:3, 3]


def triangles(obj, material=None):
    tris = obj.data.loop_triangles
    indices = np.empty((len(tris), 3), dtype=np.int32)
    tris.foreach_get('vertices', indices.ravel())
    if material:
        slots = np.empty(len(tris), dtype=np.int32)
        tris.foreach_get('material_index', slots)
        indices = indices[slots == obj.data.materials.keys().index(material)]
    return indices


class Pose:
    """Evaluate the active Blender action independently of viewport playback."""
    def __init__(self, rig, frames):
        self.rig = rig
        self.frames = frames
        self.world = {}
        self.relative = {}
        ad = rig.animation_data
        if ad.nla_tracks or ad.drivers:
            raise ValueError('Expected only a baked action')
        self.curves = {}
        for curve in action_get_channelbag_for_slot(ad.action, ad.action_slot).fcurves:
            if curve.mute or curve.modifiers:
                raise ValueError('Muted or procedural curves require baking')
            xy = np.empty((len(curve.keyframe_points), 2), dtype=np.float32)
            curve.keyframe_points.foreach_get('co', xy.ravel())
            if np.array_equal(xy[:, 0], frames):
                values = xy[:, 1].copy()
            elif len(xy) <= 2 and np.ptp(xy[:, 1]) == 0:
                values = np.full(len(frames), xy[0, 1])
            else:
                raise ValueError('Expected dense channels or constant endpoints')
            self.curves[curve.data_path, curve.array_index] = values

    def channels(self, pb, name, default):
        path = pb.path_from_id(name)
        return np.column_stack([self.curves.get((path, i), np.full(len(self.frames), x))
                                for i, x in enumerate(default)])

    def bone(self, name):
        if name not in self.world:
            pb = self.rig.pose.bones[name]
            if pb.constraints or pb.rotation_mode != 'QUATERNION':
                raise ValueError(f'Unsupported pose control on {name}')
            bind = np.asarray(pb.bone.matrix_local)
            if pb.parent:
                parent = self.bone(pb.parent.name)
                bind = np.linalg.solve(np.asarray(pb.parent.bone.matrix_local), bind)
            else:
                parent = np.asarray(self.rig.matrix_world)
            q = self.channels(pb, 'rotation_quaternion', (1., 0., 0., 0.)).astype(float)
            xyz = self.channels(pb, 'location', (0., 0., 0.))
            delta = np.tile(np.eye(4), (len(self.frames), 1, 1))
            delta[:, :3, :3] = matrix(q[:, [1, 2, 3, 0]])
            delta[:, :3, 3] = xyz
            self.world[name] = (parent @ bind) @ delta
            self.relative[name] = delta
        return self.world[name]

    def deform(self, name):
        rest = np.asarray(self.rig.matrix_world) @ np.asarray(self.rig.data.bones[name].matrix_local)
        return self.bone(name) @ np.linalg.inv(rest)


def make_tree(v, f):
    return BVHTree.FromPolygons(v.tolist(), f, all_triangles=True)


def dot(a, b):
    return (a * b).sum(-1)


def normalize(a):
    return a / np.maximum(1e-15, np.linalg.norm(a, axis=-1, keepdims=True))


def interval(t, origin, normal, line):
    # Intersect the edges of each triangle with the other triangle's plane.
    d = dot(t - origin[:, None], normal[:, None])
    e = np.roll(d, -1, axis=1)
    mask = (d * e <= 0.) & (abs(d-e) > 1e-8)
    fraction = np.divide(d, d-e, out=np.zeros_like(d), where=mask)
    x = dot(t, line[:, None])
    x += (np.roll(x, -1, axis=1) - x) * fraction
    return np.where(mask, x, np.inf).min(1), np.where(mask, x, -np.inf).max(1)


def crossings(a, b, weld=None):
    """A BVH overlap is a candidate. Test actual cut length in mm."""
    av, af, at = a
    bv, bf, bt = b
    pairs = at.overlap(bt)
    if not pairs:
        return ()
    i, j = np.asarray(pairs, dtype=int).T
    if at is bt:
        i, j = i[i < j], j[i < j]
    if weld is not None:
        distinct = ~np.any(weld[af[i, :, None]] == weld[bf[j, None, :]], axis=(1, 2))
        i, j = i[distinct], j[distinct]
    if not len(i):
        return ()
    u, v = av[af[i]], bv[bf[j]]
    nu = normalize(np.cross(u[:, 1]-u[:, 0], u[:, 2]-u[:, 0]))
    nv = normalize(np.cross(v[:, 1]-v[:, 0], v[:, 2]-v[:, 0]))
    line = normalize(np.cross(nu, nv))
    x, y = interval(u, v[:, 0], nv, line)
    z, w = interval(v, u[:, 0], nu, line)
    hits = np.minimum(y, w) - np.maximum(x, z) > .005
    return zip(i[hits], j[hits])


def labels(tri, groups):
    def part(bone):
        digit = bone.split('_')[0]
        if digit not in DIGITS:
            return 'palm'
        return digit + ('.tip' if '_03_' in bone else '')
    return [Counter(part(groups[i]) for i in t).most_common(1)[0][0] for t in tri]


class Hand:
    def __init__(self, body, pose, side, material):
        self.name = 'hand_' + side
        groups = [g.name for g in body.vertex_groups]
        dominant = np.array([groups[max(v.groups, key=lambda g: g.weight).group] if v.groups else ''
                             for v in body.data.vertices])
        # DressTrain also contains skirt panels. Include the glove cuffs
        # driven by wrist and forearm helpers without selecting the skirt.
        bones = ('hand', *DIGITS)
        if material == 'DressTrain':
            bones += ('wrist', 'lowerarm')
        selected = np.array([n.endswith('_' + side) and n.split('_')[0] in bones
                             for n in dominant])
        faces = triangles(body, material)
        faces = faces[selected[faces].any(1)]
        if not len(faces):
            raise ValueError(f'No {material} hand triangles for {self.name}')
        self.ids, reverse = np.unique(faces.ravel(), return_inverse=True)
        self.faces = reverse.reshape(-1, 3)
        self.labels = labels(self.faces, dominant[self.ids])
        rest = vertices(body)[self.ids]
        self.weld = np.unique(np.round(rest, 6), axis=0, return_inverse=True)[1].ravel()
        self.world = pose.bone(self.name)
        self.inverse = np.linalg.inv(self.world)
        joints = sorted({groups[g.group] for i in self.ids for g in body.data.vertices[int(i)].groups
                         if g.weight > 0})
        factors = np.zeros((len(self.ids), len(joints), 4))
        for k, i in enumerate(self.ids):
            for g in body.data.vertices[int(i)].groups:
                if g.weight > 0:
                    factors[k, joints.index(groups[g.group])] += np.append(rest[k], 1.) * g.weight
        factors /= factors[:, :, 3].sum(1, keepdims=True)[:, :, None]
        self.weights = np.ascontiguousarray(factors.reshape(len(self.ids), -1).T)
        self.skin = np.concatenate([(self.inverse @ pose.deform(n))[:, :3] for n in joints], axis=2)

        # A fixed finger pose gives the same triangles in wrist space. Keep
        # wrist correctives and forearm influences out of that cache.
        follows = {self.name}
        for n in joints:
            pb = pose.rig.pose.bones[n]
            if any(p.name == self.name for p in pb.parent_recursive):
                follows.update([n, *(p.name for p in pb.parent_recursive if
                                     any(q.name == self.name for q in p.parent_recursive))])
        extra = [i for i, n in enumerate(joints) if n not in follows]
        affected = factors[:, extra, 3].any(1)[self.faces].any(1)
        self.core, self.edge = self.faces[~affected], self.faces[affected]
        self.core_labels = np.asarray(self.labels)[~affected]
        self.edge_labels = np.asarray(self.labels)[affected]
        self.core_list = self.core.tolist()
        self.edge_ids, edge_index = np.unique(self.edge.ravel(), return_inverse=True)
        self.edge_list = edge_index.reshape(-1, 3).tolist()
        self.keys = np.unique(np.column_stack([pose.relative[n][:, :3].reshape(len(self.world), -1)
                                               for n in sorted(follows - {self.name})]),
                              axis=0, return_inverse=True)[1].ravel()
        self.cache = {}
        self.rigid_cache = {}
        self.previous = None

    def samples(self, start, end):
        return (self.skin[start:end] @ self.weights).transpose(0, 2, 1) * 1000.

    def self_contacts(self, i, xyz):
        key = self.keys[i]
        if self.previous != key:
            self.tree = make_tree(xyz, self.core_list)
            self.previous = key
        core = xyz, self.core, self.tree
        self.parts = [(core, self.core_labels)]
        if key not in self.cache:
            self.cache[key] = Counter('/'.join(sorted((self.core_labels[a], self.core_labels[b])))
                                      for a, b in crossings(core, core, self.weld))
        result = self.cache[key].copy()
        if len(self.edge):
            edge = xyz, self.edge, make_tree(xyz[self.edge_ids], self.edge_list)
            self.parts.append((edge, self.edge_labels))
            for sub, parts in [(edge, self.edge_labels), (core, self.core_labels)]:
                for a, b in crossings(edge, sub, self.weld):
                    result['/'.join(sorted((self.edge_labels[a], parts[b])))] += 1
        return result

    def rigid_contacts(self, i, prop_tree):
        # The prop and hand core share a wrist-local coordinate system.
        # The cuff still has to be refit and tested on every sample.
        key = self.keys[i]
        if key not in self.rigid_cache:
            self.rigid_cache[key] = Counter(self.core_labels[u]
                                            for u, _ in crossings(self.parts[0][0], prop_tree))
        result = self.rigid_cache[key].copy()
        for part, regions in self.parts[1:]:
            result.update(regions[u] for u, _ in crossings(part, prop_tree))
        return result


def overlap(a, b):
    return np.all(a.min(0) <= b.max(0)) and np.all(b.min(0) <= a.max(0))


def local_to(xyz, matrix):
    return xyz @ matrix[:3, :3].T + 1000. * matrix[:3, 3]


def check(output, material='Skin'):
    scene = bpy.context.scene
    if not bpy.app.background or scene.render.fps / scene.render.fps_base != 60:
        raise ValueError('Run on a 60 Hz take in a background Blender process')
    body = bpy.data.objects['CinderellaBody']
    fingerprint = hashlib.sha256(Path(bpy.data.filepath).read_bytes()).hexdigest()
    mic = bpy.data.objects['Solstice']
    rig = body.find_armature()
    if mic.find_armature() != rig or len(mic.vertex_groups) != 1:
        raise ValueError('Expected a single rigid prop attached to the performer')
    frames = np.arange(scene.frame_start, scene.frame_end + 1)
    pose = Pose(rig, frames)
    left, right = (Hand(body, pose, side, material) for side in ('l', 'r'))
    holder = {h.name: h for h in (left, right)}[mic.vertex_groups[0].name]
    other = right if holder is left else left
    basis = holder.inverse @ pose.deform(holder.name)
    prop = local_to(vertices(mic) * 1000., basis[0])
    mf = triangles(mic)
    prop_tree = prop, mf, make_tree(prop, mf.tolist())
    relative = holder.inverse @ other.world
    checks = {int(t) for t in (0, 337, 365, 1052, 7650, 7704, 7715, frames[-1]) if t in frames}
    hits, candidates, errors = {}, Counter(), {}
    for start in range(0, len(frames), 128):
        end = min(start+128, len(frames))
        h, o = holder.samples(start, end), other.samples(start, end)
        for j in range(end-start):
            i = start+j
            frame = int(frames[i])
            a = h[j]
            b = local_to(o[j], relative[i])
            if frame in checks:
                scene.frame_set(frame)
                graph = bpy.context.evaluated_depsgraph_get()
                evaluated = vertices(body.evaluated_get(graph)) * 1000.
                reference = vertices(mic.evaluated_get(graph)) * 1000.
                delta = [np.linalg.norm(local_to(x, holder.world[i])-expected, axis=1).max()
                         for x, expected in [(a, evaluated[holder.ids]), (b, evaluated[other.ids]), (prop, reference)]]
                errors[frame] = float(max(delta))
                if errors[frame] > .05:
                    raise ValueError(f'CPU skin differs from Blender by {errors[frame]} mm at {frame}')
            result = {holder.name: holder.self_contacts(i, a), other.name: other.self_contacts(i, o[j])}
            hand_pair = overlap(a, b)
            if overlap(a, prop):
                candidates[holder.name+'_mic'] += 1
                result[holder.name+'_mic'] = holder.rigid_contacts(i, prop_tree)
            touch = overlap(b, prop)
            if hand_pair or touch:
                tree = b, other.faces, make_tree(b, other.faces.tolist())
            if hand_pair:
                candidates['hands'] += 1
                result['hands'] = Counter(regions[u]+'/'+other.labels[v]
                                          for part, regions in holder.parts
                                          for u, v in crossings(part, tree))
            if touch:
                candidates[other.name+'_mic'] += 1
                result[other.name+'_mic'] = Counter(other.labels[u] for u, _ in crossings(tree, prop_tree))
            contacts = {k: v for k, v in result.items() if v}
            if contacts:
                hits[frame] = contacts
        if end % 1024 == 0 or end == len(frames):
            print(end, '/', len(frames), 'samples,', len(hits), 'with contacts', flush=True)
    mic_hits = sum(any(k.endswith('_mic') for k in contact) for contact in hits.values())
    report = dict(blend=bpy.data.filepath, sha256=fingerprint, material=material,
                  fps=60, samples=len(frames), holder=holder.name, triangles=[len(left.faces), len(right.faces), len(mf)],
                  candidates=candidates, uniqueFingerPoses=[len(left.cache), len(right.cache)],
                  maxVertexErrorMm=errors, framesWithMicHits=mic_hits, framesWithHits=len(hits), hits=hits)
    output.parent.mkdir(exist_ok=True, parents=True)
    output.write_text(json.dumps(report, indent=2), encoding='utf8')
    print(output, 'maximum Blender deviation', max(errors.values()), 'mm')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--material', choices=('Skin', 'DressTrain'), default='Skin',
                        help='Check the hand skin or the gloves and cuffs against the prop and each other')
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    check(args.output, args.material)
