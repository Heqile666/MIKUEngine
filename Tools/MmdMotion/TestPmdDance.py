"""Check a baked Cinderella PMD dance. Run from the repository root."""
import argparse
import json
from pathlib import Path

import numpy as np

import RetargetPmdDance as dance
from GroundDance import surface_heights
from RetargetCamera import actor_transform, world_transform


def check_hinge():
    # Sweep through a horizontal forward kick, where a projected forward
    # vector loses its direction. The knee must keep bending on the same side.
    angles = np.deg2rad(np.linspace(60, 120, 241))
    axis = np.column_stack((np.zeros_like(angles), -np.cos(angles), np.sin(angles)))
    frame = np.broadcast_to(np.eye(3), (len(axis), 3, 3))
    side = dance.leg_side(frame, axis)
    np.testing.assert_allclose(side, frame[:, :, 0], atol=1e-6)
    np.testing.assert_allclose((axis * side).sum(1), 0., atol=1e-6)


def check_neck():
    # An authored skull-only tilt must move both pivots. Turning the
    # entire performer should leave both local movements unchanged.
    angles = np.deg2rad(np.linspace(-55.,55.,221))
    def roll(angle):
        q = np.zeros((len(angles),4))
        q[:,2],q[:,3] = np.sin(.5*angle),np.cos(.5*angle)
        return dance.matrix(q)
    for base in (0.,.74):
        chest = roll(base)
        pose = {'spine_03':chest,'neck_01':chest.copy(),'head':chest@roll(angles)}
        dance.distribute_head(pose,0)
        values = []
        for joint in ('neck_01','head'):
            r = dance.tr(chest)@pose[joint]
            values.append(np.arctan2(r[:,1,0],r[:,1,1]))
            np.testing.assert_allclose(r@dance.tr(r),np.broadcast_to(np.eye(3),r.shape),atol=1.e-8)
        neck, head = values
        assert np.max(abs(head)) <= np.deg2rad(17.)
        assert np.all(np.diff(head) >= -1.e-9)
        assert np.max(abs(neck)) < np.deg2rad(11.)
        assert np.max(abs(head-neck)) < np.deg2rad(11.)
        small = abs(angles) < np.deg2rad(4.)
        np.testing.assert_allclose(head[small],angles[small],atol=1.e-8)


def check_beach(content, scene, contacts, grounded_frames=0):
    """Compare planted shoe points to both surfaces of CinderellaStage."""
    entities = json.loads(scene.read_bytes())['persistentLevel']['entities']
    asset = 'Environments/CinderellaStage/CinderellaStage.gltf'
    index, = (i for i, e in enumerate(entities)
              if e['components'].get('staticMesh', {}).get('asset') == asset)
    stage = world_transform(entities, index)
    model, read = dance.mesh_reader(content / asset)
    frames, samples = zip(*contacts)
    ids = np.concatenate(frames)
    if grounded_frames:
        assert len(np.unique(ids)) == grounded_frames, 'Both feet left the stage'
    if not len(ids):
        print('No near-ground shoe points to check')
        return
    actor = actor_transform(scene)
    xyz = np.concatenate(samples) @ actor[:3, :3].T + actor[:3, 3]
    levels = {}
    for part in model['meshes'][0]['primitives']:
        material = model['materials'][part['material']]['name']
        if material not in ('StageFloor', 'Water'):
            continue
        vertices = read(part['attributes']['POSITION']) @ stage[:3, :3].T + stage[:3, 3]
        faces = read(part['indices']).reshape(-1, 3)
        levels[material] = surface_heights(vertices[faces], xyz[:, [0, 2]])
    sand, water = levels['StageFloor'], levels['Water']
    wet = np.unique(ids[~np.isfinite(sand) | (sand <= water)])
    print(len(ids), 'planted shoe samples,', len(wet), 'frames over water or outside the stage')
    assert not len(wet), wet[:10]
    delta = xyz[:, 1] - sand
    print('Shoe above sand %.3f to %.3f mm' % (delta.min()*1000, delta.max()*1000))
    assert delta.min() >= -.001 and delta.max() < .012
    if grounded_frames:
        lowest = np.full(grounded_frames, np.inf)
        np.minimum.at(lowest, ids, delta)
        assert lowest.max() <= .001, (int(lowest.argmax()), float(lowest.max()))


def check_clip(content, path, scene, grounded=False):
    clip = json.loads(path.read_bytes())
    bones = json.loads((content / clip['skeleton']).read_bytes())['bones']
    tracks = {t['bone']: t['keys'] for t in clip['tracks']}
    assert len(tracks) == len(clip['tracks'])
    assert clip['sampleRate'] == 60 and clip['constraintsBaked']
    count = round(clip['duration'] * 60) + 1
    times = np.arange(count) / 60
    steps = {}
    rotations = {}
    for name, keys in tracks.items():
        np.testing.assert_allclose([k['time'] for k in keys], times, atol=1e-6)
        q = np.array([k['rotation'] for k in keys])
        np.testing.assert_allclose(np.linalg.norm(q, axis=1), 1., atol=1e-6)
        assert np.isfinite([k['translation'] for k in keys]).all(), name
        rotations[name] = dance.unit(q)
        dot = np.sum(rotations[name][1:] * rotations[name][:-1], axis=1)
        steps[name] = np.rad2deg(2 * np.arccos(np.clip(abs(dot), 0., 1.))).max()

    # Reconstruct both foot transforms from the playback data. Only a foot's
    # rigidly weighted surface is suitable for this floor measurement.
    rest = {'': np.eye(4)}
    pose = {'': np.eye(4)}
    for b in bones:
        name, parent = b['name'], b['parent']
        bind = np.reshape(b['localBind'], (4, 4)).T
        rest[name] = rest[parent] @ bind
        if name not in ('root', 'pelvis', 'thigh_l', 'calf_l', 'foot_l',
                        'thigh_r', 'calf_r', 'foot_r'):
            continue
        pose[name] = pose[parent] @ bind
        if name in tracks:
            delta = np.tile(np.eye(4), (count, 1, 1))
            delta[:, :3, 3] = [k['translation'] for k in tracks[name]]
            delta[:, :3, :3] = dance.matrix(rotations[name])
            pose[name] = pose[name] @ delta

    assert tracks.keys() <= rest.keys()
    xyz = {n: m[:3, 3] for n, m in rest.items()}
    sole = dance.shoe_support(content / 'Characters/Cinderella/Cinderella-Skeletal.gltf', xyz)
    print(path.name, len(tracks), 'tracks,', count, 'samples')
    helpers = ['lowerarm_twist_01', 'wrist_correctiveRoot', 'upperarm_ft_01',
               'upperarm_twist_01', 'lowerarm_correctiveRoot', 'calf_correctiveRoot', 'calf_twist_01']
    contacts = []
    for side in ('_l', '_r'):
        for bone in helpers + ['thigh', 'calf', 'foot', 'upperarm', 'lowerarm', 'hand']:
            # Catch inversions and half-turns, not natural fast steps.
            assert steps[bone + side] < 60., (bone, side, steps[bone + side])
        foot = 'foot' + side
        rotation = pose[foot][:, :3, :3] @ rest[foot][:3, :3].T
        indices = np.array([np.argmin(sole[side] @ y) for y in rotation[:, 1]])
        points = dance.apply(rotation, sole[side][indices]) + pose[foot][:, :3, 3]
        low = points[:, 1]
        contacts.append((np.flatnonzero(low < .01), points[low < .01]))
        print(side, 'max thigh step %.3f deg, min shoe %.4f mm' %
              (steps['thigh' + side], 1000 * low.min()))
        assert low.min() >= -.001, (side, low.argmin(), low.min())
    if scene:
        check_beach(content, scene, contacts, count if grounded else 0)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('clips', nargs='+', type=Path)
    parser.add_argument('--content', type=Path, default=Path('Projects/HatsuneMiku/Content'))
    parser.add_argument('--map', type=Path, help='Check foot placement on the Cinderella beach')
    parser.add_argument('--grounded', action='store_true', help='Require one supporting shoe on every frame')
    args = parser.parse_args()
    if args.grounded and not args.map:
        parser.error('--grounded requires --map')
    check_hinge()
    check_neck()
    for file in args.clips:
        check_clip(args.content, file, args.map, args.grounded)
