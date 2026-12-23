"""Map a PMD performance's Camera.vmd onto a baked Cinderella dance.

Run beside RetargetPmdDance.py with the same content and source directories.
--clip-start identifies the original VMD frame at t=0 in the .anim. --start
and --end select an inclusive range of absolute 30 Hz VMD frames. A partial
export uses the whole baked performance to recover the same movement origin.
Output frames are world-space engine transforms and vertical FOV in degrees.
Use --motion for the VMD used to bake the actor and --camera for the camera
VMD. --fit-performer protects 16:9 framing without changing lens or angles.
"""

import argparse
import json
import struct
from pathlib import Path

import numpy as np

from RetargetPmdDance import apply, curves, matrix, source, tr


def rotation(angles, order):
    """Compose rotations of column vectors, input xyz angles in radians."""
    result = np.eye(3)
    for axis in order:
        i = 'xyz'.index(axis)
        j, k = (i + 1) % 3, (i + 2) % 3
        s, c = np.sin(angles[:, i]), np.cos(angles[:, i])
        r = np.tile(np.eye(3), (len(angles), 1, 1))
        r[:, j, j] = r[:, k, k] = c
        r[:, j, k], r[:, k, j] = -s, s
        result = result @ r
    return result


def engine_angles(r):
    # Invert glm::quat(vec3), Rz(roll) Ry(yaw) Rx(pitch).
    cy = np.hypot(r[:, 0, 0], r[:, 1, 0])
    pitch = np.where(cy > 1e-8, np.arctan2(r[:, 2, 1], r[:, 2, 2]),
                     np.arctan2(-r[:, 1, 2], r[:, 1, 1]))
    yaw = np.arctan2(-r[:, 2, 0], cy)
    roll = np.where(cy > 1e-8, np.arctan2(r[:, 1, 0], r[:, 0, 0]), 0.)
    return np.degrees(np.column_stack((pitch, yaw, roll)))


def actor_transform(scene):
    if scene is None:
        return np.eye(4)
    entities = json.loads(scene.read_bytes())['persistentLevel']['entities']
    bodies = {'Characters/Cinderella/Cinderella-Skeletal.gltf',
              'Characters/Cinderella/Cinderella-Dance.gltf'}
    index, = (i for i, e in enumerate(entities)
              if e['components'].get('skeletalMesh', {}).get('asset') in bodies)
    return world_transform(entities, index)


def world_transform(entities, index):
    result = np.eye(4)
    while index >= 0:
        entity = entities[index]
        pose = entity['components'].get('transform', {})
        m = np.eye(4)
        m[:3, 3] = pose.get('position', [0, 0, 0])
        angles = np.radians([pose.get('rotationDegrees', [0, 0, 0])])
        scales = pose.get('scale', [1, 1, 1])
        if min(scales) <= 0 or not np.allclose(scales, scales[0]):
            raise ValueError('The entity and ancestors require positive uniform scale')
        m[:3, :3] = rotation(angles, 'zyx')[0] * scales
        result = m @ result
        index = entity.get('parent', -1)
    return result


def read_camera(path):
    data = path.read_bytes()
    offset = 50
    for size in (111, 23):  # Bone and morph sections
        count, = struct.unpack_from('<I', data, offset)
        offset += 4 + size * count
    count, = struct.unpack_from('<I', data, offset)
    offset += 4
    record = struct.Struct('<I7f24sIB')
    if not count or offset + count * record.size > len(data):
        raise ValueError('No complete camera track in ' + str(path))
    keys = {}
    for row in record.iter_unpack(data[offset:offset + count * record.size]):
        if row[-1]:
            raise ValueError('An orthographic camera cannot be exported to a perspective track')
        keys[row[0]] = row
    return [keys[i] for i in sorted(keys)]


def camera_samples(keys, times):
    # A pair of adjacent 30 Hz keys defines a cut. Hold *all* parameters,
    # including the target-rig offsets, until the first sample of the new shot.
    frames = np.array([k[0] for k in keys])
    changes = frames[1:][np.diff(frames) == 1]
    cuts = np.unique(times.searchsorted(changes))
    cuts = cuts[(cuts > 0) & (cuts < len(times))]
    values = np.array([(*k[2:8], k[1], k[9]) for k in keys])
    if len(keys) == 1:
        return np.tile(values, (len(times), 1)), times, cuts
    hi = np.clip(frames.searchsorted(times, side='right'), 1, len(keys) - 1)
    lo = hi - 1
    span = frames[hi] - frames[lo]
    sample_at = np.where((span == 1) & (times >= frames[lo]) & (times < frames[hi]),
                         frames[lo], times)
    t = np.clip((sample_at - frames[lo]) / span, 0., 1.)
    # Camera control points are packed x1 x2 y1 y2, six channels per key.
    ctrl = np.array([list(k[8]) for k in keys]).reshape(-1, 6, 4)
    weights = curves(t[:, None], ctrl[hi].transpose(0, 2, 1)[:, [0, 2, 1, 3]])
    # Keep authored turns greater than 360 degrees.
    samples = values[lo] + weights[:, [0, 1, 2, 3, 3, 3, 4, 5]] * (values[hi] - values[lo])
    return samples, sample_at, cuts


def baked_pose(content, clip, landmarks=None):
    """Evaluate localBind * animationDelta along the requested hierarchies."""
    bones = json.loads((content / clip['skeleton']).read_bytes())['bones']
    tracks = {track['bone']: track['keys'] for track in clip['tracks']}
    rest, posed = {'': np.eye(4)}, {'': np.eye(4)}
    needed = {'head', 'eyeBall_l', 'eyeBall_r'}
    if landmarks is not None:
        needed.update(('spine_03', 'pelvis', 'foot_l', 'foot_r', 'hand_l', 'hand_r'))
    for b in reversed(bones):
        if b['name'] in needed:
            needed.add(b['parent'])
    for b in bones:
        name, parent = b['name'], b['parent']
        bind = np.reshape(b['localBind'], (4, 4)).T
        rest[name] = rest[parent] @ bind
        if name in needed:
            posed[name] = posed[parent] @ bind
            if name in tracks:
                keys = tracks[name]
                delta = np.tile(np.eye(4), (len(keys), 1, 1))
                delta[:, :3, 3] = [key['translation'] for key in keys]
                delta[:, :3, :3] = matrix(np.array([key['rotation'] for key in keys]))
                posed[name] = posed[name] @ delta
    eyes = .5 * (posed['eyeBall_l'][:, :3, 3] + posed['eyeBall_r'][:, :3, 3])
    if landmarks is not None:
        landmarks.update({name: np.broadcast_to(posed[name][..., :3, 3], eyes.shape)
                          for name in needed if name})
    return {n: m[:3, 3] for n, m in rest.items()}, eyes


def resample(data, frames, times):
    return np.column_stack([np.interp(times, frames, channel) for channel in data.T])


def match_performance(content, directory, animation, clip_start, times, landmarks=None,
                      motion_path=None):
    clip = json.loads(animation.read_bytes())
    if clip['version'] != 2 or clip['sampleRate'] != 60:
        raise ValueError('Expected the dense 60 Hz output of RetargetPmdDance.py')
    xyz, eyes = baked_pose(content, clip, landmarks)
    del clip
    frames = clip_start + np.arange(len(eyes)) / 2.
    if times.min() < frames[0] or times.max() > frames[-1] + 1e-7:
        raise ValueError('Requested times are outside the baked dance')
    base, pos, _ = source(directory, frames, motion_path)
    # Match RetargetPmdDance.bake's leg scale and full-range hip centering.
    length = np.linalg.norm
    scale = ((length(xyz['calf_l'] - xyz['thigh_l']) + length(xyz['foot_l'] - xyz['calf_l'])) /
             (length(base['左足'] - base['左ひざ']) + length(base['左ひざ'] - base['左足首'])))
    hip = .5 * (pos['左足'] + pos['右足'])
    origin = .5 * (hip.min(0) + hip.max(0))
    origin[1] = .5 * (base['左足'][1] + base['右足'][1])
    shift = xyz['pelvis'] - scale * origin
    src_eyes = .5 * (pos['左目'] + pos['右目']) * scale + shift
    return scale, shift, frames, eyes, eyes - src_eyes


def smooth(values, sigma):
    radius = int(3 * sigma)
    kernel = np.exp(-.5 * (np.arange(-radius, radius + 1) / sigma) ** 2)
    kernel /= kernel.sum()
    return np.column_stack([np.convolve(np.pad(axis, radius, mode='edge'), kernel, mode='valid')
                            for axis in values.T])


def camera_pose(samples, scale, shift):
    # The PMD conversion reflects Z. MMD orbits Y then X, with roll about
    # local Z. The engine camera looks along local -Z.
    r = rotation(samples[:, 3:6] * [1., 1., -1.], 'yxz')
    target = samples[:, :3] * [1., 1., -1.] * scale + shift
    return target - scale * samples[:, 6:7] * r[:, :, 2], r


def framing(keys, scale, shift, frames, eyes, offset):
    # Compute offsets once on the clip timeline so slices and different
    # output rates share the same framing. Never filter across a hard cut.
    samples, _, cuts = camera_samples(keys, frames)
    camera, r = camera_pose(samples, scale, shift)
    tangent = np.tan(np.radians(samples[:, 7]) / 2.)
    local = apply(tr(r), eyes - camera - offset)
    half_height = -local[:, 2] * tangent
    wide = .35 * np.median(offset, axis=0)
    weight = np.clip((1.4 - half_height) / 1.1, 0., 1.)
    weight *= np.clip((.75 - abs(local[:, 1])) / .35, 0., 1.)
    weight = weight * weight * (3 - 2 * weight)
    correction = wide + weight[:, None] * (offset - wide)
    for shot in np.split(np.arange(len(frames)), cuts):
        delta = smooth(correction[shot], 5.)
        # Distinguish portraits from intentional close shots of hands/feet.
        # Use a soft margin in view space only on close portraits. Keep the
        # original rotations, lens, and off-center motion within that margin.
        view = apply(tr(r[shot]), eyes[shot] - camera[shot] - delta)
        h = -view[:, 2] * tangent[shot]
        if np.median(h) < .5 and np.median(np.linalg.norm(view[:, :2], axis=1)) < .38:
            margin = np.maximum(.05, h[:, None]) * [1.15, .53]
            spill = view[:, :2] - np.clip(view[:, :2], -margin, margin)
            spill *= np.clip((.5 - h[:, None]) / .20, 0., 1.)
            # Leave at least 22 cm in frame for extreme face closeups.
            back = np.maximum(0., .11 - h) / tangent[shot]
            delta += apply(r[shot], smooth(np.column_stack((spill, back)), 3.))
        correction[shot] = delta
    return correction


def fit_framing(keys, scale, shift, frames, eyes, landmarks, offset=None):
    """Translate each shot to the dancer, preserving orbit, pan and dolly."""
    samples, _, cuts = camera_samples(keys, frames)
    camera, r = camera_pose(samples, scale, shift)
    target = samples[:, :3] * [1., 1., -1.] * scale + shift
    tangent = np.tan(np.radians(samples[:, 7:8]) / 2.)
    height = abs(samples[:, 6:7]) * scale * tangent

    def ramp(start, end):
        t = np.clip((height - start) / (end - start), 0., 1.)
        return t * t * (3 - 2 * t)

    # Some authors duplicate the same pose on consecutive frames. Keep the
    # hold in the exported camera but let the framing filter span the seam.
    cuts = cuts[np.max(abs(samples[cuts] - samples[cuts-1]), axis=1) > 1e-5]
    shots = np.split(np.arange(len(frames)), cuts)

    # The VMD look-at point is an orbit pivot, not necessarily the face.
    # If the source performance already fits the lens, keep its composition
    # and camera-to-face distance. Only account for changes of body shape.
    # Score the entire take so pans and short excursions do not switch modes.
    correction = None
    if offset is not None:
        reference = apply(tr(r), eyes - offset - camera)
        field = -reference[:, 2:] * tangent
        inside = np.all(abs(reference[:, :2]) < field * [.72 * 16 / 9, .82], axis=1)
        if np.mean(inside) >= .90:
            correction = framing(keys, scale, shift, frames, eyes, offset)
            height = np.maximum(field, 0.)
    if correction is None:
        # For a different choreography blend portrait, bust and full-length
        # anchors through zooms. Follow stage travel without chasing each nod.
        chest = landmarks['spine_03']
        hips = landmarks['pelvis']
        focus = eyes + (chest - eyes) * ramp(.14, .85)
        focus += (hips - chest) * ramp(.74, 1.45)
        residual = focus - target
        correction = np.empty_like(camera)
        follow = .92 - .68 * ramp(.45, 1.85)
        for shot in shots:
            drift = smooth(residual[shot], 16.)
            bias = np.median(residual[shot], axis=0)
            correction[shot] = bias + follow[shot] * (drift - bias)

    # In camera space each landmark gives an interval of allowed lateral
    # translations. Include successively more of the body as the shot opens.
    # The two axes share a single minimum pullback if the intervals conflict.
    # Radii in metres cover the head, chest and shoes beyond their joints.
    bounds = [(eyes, .135)]
    for name, start, end in [('spine_03', .24, .54), ('pelvis', .58, .94),
                             ('foot_l', 1.04, 1.38), ('foot_r', 1.04, 1.38)]:
        bounds.append((eyes + (landmarks[name] - eyes) * ramp(start, end), .14))
    slope = tangent * [.88 * 16 / 9, .88]
    lower = np.full_like(slope, -np.inf)
    upper = np.full_like(slope, np.inf)
    # A new stage position or a crouch must not take a low orbit through
    # the floor. Ease this limit in actor space before fitting the view.
    clearance = .30 - camera[:, 1] - correction[:, 1]
    correction[:, 1] += .075 * np.logaddexp(0., clearance / .075)
    origin = camera + correction
    for point, radius in bounds:
        view = apply(tr(r), point - origin)
        extent = -view[:, 2:] * slope - radius * np.hypot(1., slope)
        lower = np.maximum(lower, view[:, :2] - extent)
        upper = np.minimum(upper, view[:, :2] + extent)
    back = np.max((lower - upper) / (2 * slope), axis=1, keepdims=True)
    for name in ('hand_l', 'hand_r', 'head'):
        view = apply(tr(r), landmarks[name] - origin)
        back = np.maximum(back, view[:, 2:] + .16)
    # Gradually compress the dolly only as it approaches the face. A hard
    # stop here would cancel the end of a push and track each head tremor.
    back = .10 * np.logaddexp(0., back / .10)
    for shot in shots:
        pull = np.maximum(back[shot], smooth(back[shot], 5.))
        lo = lower[shot] - pull * slope[shot]
        hi = upper[shot] + pull * slope[shot]
        move = np.clip(smooth(np.clip(0., lo, hi), 5.), lo, hi)
        correction[shot] += apply(r[shot], np.column_stack((move, pull)))
    return correction


def bake(content, directory, animation, scene, clip_start, start, end, fps,
         camera_path=None, fit_performer=False, motion_path=None):
    count = int(np.floor((end - start) * fps / 30. + 1e-7)) + 1
    times = start + np.arange(count) * 30. / fps
    keys = read_camera(camera_path if camera_path is not None else directory / 'Camera.vmd')
    samples, held, cuts = camera_samples(keys, times)
    landmarks = {} if fit_performer else None
    pose = match_performance(content, directory, animation, clip_start, times, landmarks, motion_path)
    scale, shift, frames, eyes, offset = pose
    camera, r = camera_pose(samples, scale, shift)
    correction = (fit_framing(keys, scale, shift, frames, eyes, landmarks, offset)
                  if fit_performer else framing(keys, *pose))
    camera += resample(correction, frames, held)
    fov = samples[:, 7]
    actor = actor_transform(scene)
    world = apply(actor[:3, :3], camera) + actor[:3, 3]
    angles = engine_angles(actor[:3, :3] @ r / np.linalg.norm(actor[:3, 0]))
    return {'version': 1, 'frames': np.column_stack((world, angles, fov)).round(7).tolist(),
            'cuts': cuts.tolist()}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('animation', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--content', type=Path, default=Path('Projects/HatsuneMiku/Content'))
    parser.add_argument('--map', type=Path, help='Scene containing the actor. Default is identity')
    parser.add_argument('--motion', type=Path, help='Body and face VMD path (default: SOURCE/Motion.vmd)')
    parser.add_argument('--camera', type=Path, help='Alternate camera VMD path (default: SOURCE/Camera.vmd)')
    parser.add_argument('--fit-performer', action='store_true',
                        help='Protect 16:9 framing and re-center mismatched choreography')
    parser.add_argument('--clip-start', type=float, default=0.)
    parser.add_argument('--start', type=float)
    parser.add_argument('--end', type=float, required=True)
    parser.add_argument('--fps', type=float, default=60.)
    args = parser.parse_args()
    if args.start is None:
        args.start = args.clip_start
    if not (0 <= args.clip_start <= args.start <= args.end and args.fps > 0):
        parser.error('Check the source frame interval and output rate')
    track = bake(args.content, args.source, args.animation, args.map, args.clip_start,
                 args.start, args.end, args.fps, args.camera, args.fit_performer, args.motion)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(track, allow_nan=False, separators=(',', ':')), encoding='utf8')
    print(args.out, len(track['frames']), 'samples,', len(track['cuts']), 'cuts')
