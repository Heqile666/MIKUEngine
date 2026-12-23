"""Fit a dense skeletal performance to the actual stage and target footwear.

The lower shoe always supports the dancer. This mode intentionally removes
both-feet-airborne hops. Use the original clip when jumps are required.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from RetargetPmdDance import apply, ease_samples, leg_weight, matrix, mesh_reader, quat, shoe_support, tr, unit
from RetargetCamera import world_transform
from LimbTwist import _roll, _x_quat


def surface_heights(triangles, points):
    """Intersect vertical lines with a stage mesh, grouped by XZ cell."""
    def cross(a, b):
        return a[..., 0]*b[..., 1] - a[..., 1]*b[..., 0]

    xz = triangles[:, :, [0, 2]]
    size = .2
    lo, hi = np.floor(xz.min(1)/size), np.floor(xz.max(1)/size)
    cells = {}
    for i, cell in enumerate(np.floor(points/size)):
        cells.setdefault(tuple(cell), []).append(i)
    height = np.full(len(points), -np.inf)
    for (x, z), ids in cells.items():
        mask = (lo[:, 0] <= x) & (lo[:, 1] <= z) & (hi[:, 0] >= x) & (hi[:, 1] >= z)
        if not mask.any():
            continue
        a, b, c = xz[mask].transpose(1, 0, 2)
        p = points[ids, None] - a
        area = cross(b-a, c-a)
        valid = abs(area) > 1e-12
        area = np.where(valid, area, 1.)
        u, v = cross(p, c-a)/area, cross(b-a, p)/area
        inside = valid & (u >= -1e-7) & (v >= -1e-7) & (u+v <= 1.0000001)
        y0, y1, y2 = triangles[mask, :, 1].T
        y = y0 + u*(y1-y0) + v*(y2-y0)
        height[ids] = np.max(np.where(inside, y, -np.inf), axis=1)
    return height


def stage(content, scene, actor_name, floor_slot):
    entities = json.loads(scene.read_bytes())['persistentLevel']['entities']
    actor, = [i for i, e in enumerate(entities) if e['name'] == actor_name]
    model = entities[actor]['components']['skeletalMesh']['asset']
    transform = world_transform(entities, actor)
    if not np.allclose(transform[1, :3], [0, 1, 0], atol=1e-6):
        raise ValueError('Grounding requires an upright actor at unit height scale')
    faces = []
    for i, entity in enumerate(entities):
        asset = entity['components'].get('staticMesh', {}).get('asset', '')
        if not asset.endswith('.gltf'):
            continue
        mesh, read = mesh_reader(content / asset)
        for part in mesh['meshes'][0]['primitives']:
            if mesh['materials'][part['material']]['name'] != floor_slot:
                continue
            frame = world_transform(entities, i)
            vertices = read(part['attributes']['POSITION']) @ frame[:3, :3].T + frame[:3, 3]
            faces.append(vertices[read(part['indices']).reshape(-1, 3)])
    if not faces:
        raise ValueError('No stage triangles for ' + floor_slot)
    return content / model, transform, np.concatenate(faces)


def distance(v):
    return np.linalg.norm(v, axis=-1)


def swing(a, b):
    a, b = unit(a), unit(b)
    return matrix(np.column_stack((np.cross(a, b), 1 + np.sum(a*b, axis=1))))


def support_point(ankle, rot, sole, frame, floor):
    # Start with the lowest rigid point. Refine against the local slope
    # so landing on a heel, an edge, or the ball all work on uneven sand.
    world = frame[:3, :3]
    placed = ankle @ world.T + frame[:3, 3]
    r = world @ rot
    normal = np.tile([0., 1., 0.], (len(ankle), 1))
    best = np.full(len(ankle), np.inf)
    for step in range(2):
        ids = np.argmin(apply(tr(r), normal) @ sole.T, axis=1)
        xyz = placed + apply(r, sole[ids])
        xz = xyz[:, [0, 2]]
        height = surface_heights(floor, xz)
        best = np.minimum(best, xyz[:, 1] - height)
        if not step:
            if not np.isfinite(height).all():
                raise ValueError('A foot left the stage surface')
            for j in (0, 2):
                tap = np.eye(3)[j, [0, 2]] * .01
                ahead = surface_heights(floor, xz + tap)
                # A supporting heel can be on the last centimetre of the
                # stage. Use an inward difference if the forward tap missed.
                edge = ~np.isfinite(ahead)
                if edge.any():
                    behind = surface_heights(floor, xz[edge] - tap)
                    ahead[edge] = np.where(np.isfinite(behind), 2*height[edge]-behind, height[edge])
                normal[:, j] = (height - ahead) / .01
    if not np.isfinite(best).all():
        raise ValueError('A foot left the stage surface')
    return best


def support_targets(clearance, tolerance=.0003):
    # Common vertical travel preserves the separation between feet. Both
    # feet settle at a weight transfer without switching the pelvis abruptly.
    least = np.min(clearance, axis=1, keepdims=True)
    gap = clearance - least
    free = leg_weight(gap / .028)
    drop = least[:, 0] - tolerance
    dy = tolerance + free*gap - clearance
    return drop, dy


def plant(ankle, rot, sole, gap):
    """Fit XZ offsets without snapping a turning shoe to a fixed ankle.

    Compare the same point on the previous sole in both frames. A heel
    roll can move the ankle even when its supporting vertex is stationary.
    Minimise squared error to the dance, slip on the ground, and change
    of correction in flight with one symmetric tridiagonal solve.
    """
    contact = sole[np.argmin(rot[:, 1] @ sole.T, axis=1)[:-1]]
    slip = np.diff(ankle, axis=0) + apply(np.diff(rot, axis=0), contact)
    confidence = 1.-leg_weight(np.maximum(gap[:-1], gap[1:])/.020)
    weight = 64.*confidence
    rhs = weight[:,None]*slip[:,[0,2]]
    rhs = np.diff(np.pad(rhs, ((1,1),(0,0))), axis=0)
    edge = 4.+weight
    diagonal = 1.+np.r_[0.,edge]+np.r_[edge,0.]
    for i in range(len(edge)):
        factor = edge[i]/diagonal[i]
        diagonal[i+1] -= edge[i]*factor
        rhs[i+1] += rhs[i]*factor
    rhs[-1] /= diagonal[-1]
    for i in reversed(range(len(edge))):
        rhs[i] = (rhs[i]+edge[i]*rhs[i+1])/diagonal[i]
    # Keep travelling steps recognisable even when both shoes are close
    # to the ground. Limit horizontal corrections to a fraction of a shoe.
    radius = .2*np.ptp(sole[:,2])
    rhs *= (1.+(distance(rhs)/max(radius,1.e-6))**4)[:,None]**(-.25)
    return np.column_stack((rhs[:,0], np.zeros(len(ankle)), rhs[:,1]))


def solve(legs, clearance, slides):
    drop, dy = support_targets(clearance)
    # Only smooth the correction. Preserve the timing of the original
    # pelvis keys. Spread reach constraints a few samples before touchdown.
    lower = np.full(len(clearance), -np.inf)
    for i, (hip, knee, ankle) in enumerate(legs):
        leg = distance(hip-knee)+distance(knee-ankle)
        horizontal = np.sum((hip-ankle-slides[i])[:, [0, 2]]**2, axis=1)
        reach = np.sqrt(np.maximum(0., (leg-.0005)**2-horizontal))
        lower = np.maximum(lower, hip[:, 1]-ankle[:, 1]-dy[:, i]-reach)
    shift = ease_samples(drop[:, None], 6)[:, 0]
    for _ in range(6):
        shift = ease_samples(np.maximum(shift, lower)[:, None], 1)[:, 0]
    shift = np.maximum(shift, lower)
    direction = np.array([0., 1., 0.])
    offset = -shift[:, None]*direction
    turns = []
    for i, (hip, knee, ankle) in enumerate(legs):
        target = ankle + slides[i] + dy[:, i:i+1]*direction
        h = hip + offset
        a, b = distance(knee-hip), distance(ankle-knee)
        ray, length = unit(target-h), distance(target-h)
        if np.any(length <= abs(a-b)) or np.any(length >= a+b):
            raise ValueError('Ground contact is outside leg reach')
        # Transport the source bend plane instead of aiming at a fixed pole.
        upper = apply(swing(ankle-hip, target-h), knee-hip)
        pole = unit(upper - ray*np.sum(upper*ray, axis=1, keepdims=True))
        if np.any(distance(pole)<.999):
            raise ValueError('Missing bend plane at a completely straight knee')
        along = (a*a-b*b+length*length)/(2*length)
        bend = np.sqrt(np.maximum(0., a*a-along*along))
        k = h + ray*along[:, None] + pole*bend[:, None]
        turns.append((swing(knee-hip, k-h), swing(ankle-knee, target-k)))
    return offset, turns


def fit(content, scene, source, output, actor_name='Body', floor_slot='StageFloor'):
    model, transform, floor = stage(content, scene, actor_name, floor_slot)
    clip = json.loads(source.read_bytes())
    if clip['sampleRate'] != 60 or not clip['constraintsBaked']:
        raise ValueError('Expected a baked, dense 60 Hz clip')
    keys = {t['bone']:t['keys'] for t in clip['tracks']}
    count = len(keys['pelvis'])
    rest = {'':np.eye(4)}
    parent, local = {}, {}
    for bone in json.loads((content/clip['skeleton']).read_bytes())['bones']:
        n = bone['name']
        parent[n] = bone['parent']
        local[n] = np.reshape(bone['localBind'], (4, 4)).T
        rest[n] = rest[parent[n]] @ local[n]
    pose = {'':np.broadcast_to(np.eye(4), (count,4,4))}
    def forward(n):
        if n not in pose:
            p = forward(parent[n]) @ local[n]
            if n in keys:
                if len(keys[n]) != count:
                    raise ValueError('Sparse track for '+n)
                p[:, :3, 3] += apply(p[:, :3, :3], [k['translation'] for k in keys[n]])
                p[:, :3, :3] = p[:, :3, :3] @ matrix(np.array([k['rotation'] for k in keys[n]]))
            pose[n] = p
        return pose[n]
    soles = shoe_support(model, {n:v[:3,3] for n,v in rest.items()})
    sides = ('_l', '_r')
    legs, heights = [], []
    for side in sides:
        foot = 'foot'+side
        leg = [forward(j+side)[:, :3, 3] for j in ('thigh','calf','foot')]
        legs.append(leg)
        rot = pose[foot][:,:3,:3] @ rest[foot][:3,:3].T
        heights.append(support_point(leg[-1], rot, soles[side], transform, floor))
    clearance = np.stack(heights, 1)
    before = clearance.min(1)
    _, dy = support_targets(clearance)
    slides = []
    for i, side in enumerate(sides):
        ankle = legs[i][-1]
        foot = 'foot'+side
        rot = pose[foot][:,:3,:3] @ rest[foot][:3,:3].T
        shift = plant(ankle, rot, soles[side], clearance[:,i]+dy[:,i])
        slides.append(shift)
        clearance[:,i] = support_point(ankle+shift, rot, soles[side], transform, floor)
    offset, turns = solve(legs, clearance, slides)
    basis = pose[parent['pelvis']][:,:3,:3] @ local['pelvis'][:3,:3]
    change = apply(np.linalg.inv(basis), offset)
    for k, delta in zip(keys['pelvis'], change):
        k['translation'] = np.round(k['translation']+delta, 7).tolist()
    def write(n, q):
        for k, value in zip(keys[n], q.round(7).tolist()):
            k['rotation'] = value
    for side, (hip, shin) in zip(sides, turns):
        edits = {}
        for name, turn in (('thigh',hip),('calf',shin),('foot',np.eye(3))):
            n = name+side
            base = edits.get(parent[n], pose[parent[n]][:,:3,:3]) @ local[n][:3,:3]
            edits[n] = turn @ pose[n][:,:3,:3]
            q = quat(tr(base) @ edits[n])
            previous = matrix(np.array([k['rotation'] for k in keys[n]]))
            write(n, q)
            if name == 'calf' and 'calf_correctiveRoot'+side in keys:
                bend = np.arccos(np.clip(matrix(q)[:,0,0], -1., 1.))
                write('calf_correctiveRoot'+side, np.column_stack((bend*0, np.sin(bend*.25), bend*0, np.cos(bend*.25))))
            helper = {'calf':'thigh_twist_01','foot':'calf_twist_01'}.get(name)
            if helper and helper+side in keys:
                helper += side
                old = matrix(np.array([k['rotation'] for k in keys[helper]]))
                angle = np.unwrap(_roll(matrix(q))-_roll(previous))
                angle -= np.round(angle[0]/(2*np.pi))*2*np.pi
                write(helper, quat(old @ matrix(_x_quat(.5*angle))))
    pose.clear()
    pose[''] = np.broadcast_to(np.eye(4), (count,4,4))
    corrected = []
    for side in sides:
        foot = 'foot'+side
        f = forward(foot)
        rot = f[:,:3,:3] @ rest[foot][:3,:3].T
        corrected.append(support_point(f[:,:3,3], rot, soles[side], transform, floor))
    after = np.min(corrected, axis=0)
    print('Support gap mm, before/after', np.percentile(before*1000,[0,50,100]), np.percentile(after*1000,[0,50,100]))
    print('Peak pelvis adjustment mm', np.max(abs(offset))*1000, 'peak change mm/frame', np.max(abs(np.diff(offset,axis=0)), initial=0.)*1000)
    if after.min() < -.0005 or after.max() > .001:
        raise ValueError('Ground contact verification failed')
    output.write_text(json.dumps(clip,allow_nan=False,separators=(',',':')),encoding='utf8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('scene', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--content', type=Path, default=Path('Projects/HatsuneMiku/Content'))
    parser.add_argument('--actor', default='Body')
    parser.add_argument('--surface', default='StageFloor')
    args = parser.parse_args()
    fit(args.content,args.scene,args.source,args.out,args.actor,args.surface)
