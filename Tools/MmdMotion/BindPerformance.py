"""Build an editable Blender action on Cinderella's game rig, with a rigid microphone.

Run Blender in background factory mode. --clip consumes the retargeted 60 Hz
pose deltas and saves Performance.blend in --output. Without a clip, extract
the grip and the two collision capsules. The supplied animation controls the
finger pose. Use a take with a closed hand for a hand-held performance.
"""
import argparse
import json
import sys
from pathlib import Path

import bpy
import numpy as np
from bpy_extras import anim_utils
from mathutils import Matrix, Quaternion


def read(path):
    return json.loads(path.read_bytes())


def import_skin(path):
    before = set(bpy.context.scene.objects)
    bpy.ops.import_scene.gltf(filepath=str(path.resolve()), bone_heuristic='FORTUNE', import_pack_images=False)
    new = set(bpy.context.scene.objects) - before
    rig, = [o for o in new if o.type == 'ARMATURE']
    mesh, = [o for o in new if o.type == 'MESH']
    return rig, mesh


def game_rest(character):
    rest = {'': Matrix.Identity(4)}
    for b in read(character/'Client/Default/Cinderella.skeleton')['bones']:
        rest[b['name']] = rest[b['parent']] @ Matrix(np.reshape(b['localBind'], (4, 4)).T)
    return rest


def bind_prop(character, rest, hand, skin='Cinderella-Skeletal.gltf'):
    rig, body = import_skin(character/skin)
    rig.name = 'CinderellaRig'
    body.name = 'CinderellaBody'
    file = 'Microphone-Left-Skeletal.gltf' if hand == 'hand_l' else 'Microphone-Skeletal.gltf'
    other, prop = import_skin(character/'Microphone'/file)
    prop.name = 'Solstice'
    # Importing the two glTF skins creates two instances of the same rig.
    # Preserve the bind transform and reassign the modifier to the live one.
    assert (other.matrix_world @ other.data.bones[hand].head_local -
            rig.matrix_world @ rig.data.bones[hand].head_local).length < 1e-5
    transform = prop.matrix_world.copy()
    prop.parent = rig
    prop.matrix_world = transform
    modifier, = [m for m in prop.modifiers if m.type == 'ARMATURE']
    modifier.object = rig
    prop.vertex_groups.clear()
    prop.vertex_groups.new(name=hand).add(range(len(prop.data.vertices)), 1., 'REPLACE')
    bpy.data.objects.remove(other, do_unlink=True)
    bpy.context.view_layer.update()
    return rig, body, prop


def export_grip(character, prop, rest, hand):
    # Capture is the authored closed hand. Never replace wrist or elbow keys.
    pose = {t['bone']: t['keys'][0] for t in read(character/'Animations/Capture.anim')['tracks']}
    names = [f'{digit}_0{i}{hand[-2:]}' for digit in ('thumb', 'index', 'middle', 'ring', 'pinky')
             for i in (1, 2, 3)]
    inverse = rest[hand].inverted() @ axes.to_4x4().inverted() @ prop.matrix_world
    p = np.array([inverse @ v.co for v in prop.data.vertices])
    axis = np.linalg.eigh(np.cov(p.T))[1][:, -1]
    origin = p.mean(0)
    y = (p-origin) @ axis
    # The broad end has the grille. Identify it from the cross sections.
    radius = np.linalg.norm(p-origin-y[:, None]*axis, axis=1)
    if y[np.argmax(radius)] < 0:
        axis, y = -axis, -y
    grille = radius > .75*radius.max()
    neck = y[grille].min()
    shaft = y < neck-.022
    def capsule(lo, hi, r):
        return dict(offsetA=(origin+axis*lo).round(7).tolist(),
                    offsetB=(origin+axis*hi).round(7).tolist(), radius=round(float(r), 6))
    tube = radius[shaft].max()+.001
    head = radius.max()+.001
    capsules = [capsule(y.min()+tube*.45, neck, tube), capsule(neck, y.max()-head, head)]
    # On this game skeleton the left and right local bases differ by
    # central inversion under X-reflection. Local rotations are identical.
    if hand == 'hand_l':
        reflection = Matrix.Diagonal((-1., 1., 1., 1.))
        for name in [hand, *names]:
            local = rest[name].inverted() @ reflection @ rest[name[:-1]+'r']
            if not np.allclose(np.array(local), np.diag([-1., -1., -1., 1.]), atol=1.e-4):
                raise ValueError('Expected mirrored bind axes for '+name)
    return dict(hand=hand, fingers={n:pose[n[:-1]+'r']['rotation'] for n in names},
                capsules=capsules, microphone=capsules[-1]['offsetB'])


def add_channels(bag, bone, channel, frames, values):
    """Write linear F-curves in bulk, keeping every moving sample editable."""
    path = bone.path_from_id(channel)
    linear = bpy.types.Keyframe.bl_rna.properties['interpolation'].enum_items['LINEAR'].value
    for index, component in enumerate(values.T):
        # A constant finger pose or corrective needs only two equal endpoints.
        keep = [0, -1] if len(frames) > 2 and np.ptp(component) == 0 else slice(None)
        coords = np.column_stack((frames[keep], component[keep])).astype(np.float32)
        curve = bag.fcurves.ensure(path, index=index, group_name=bone.name)
        points = curve.keyframe_points
        points.add(len(coords))
        points.foreach_set('co', coords.ravel())
        points.foreach_set('interpolation', np.full(len(coords), linear, dtype=np.int32))
        curve.update()


def animate(rig, body, prop, rest, hand, args):
    clip = read(args.clip)
    if clip['version'] != 2 or clip['sampleRate'] != 60 or not clip['tracks']:
        raise ValueError('Expected a retargeted 60 Hz v2 clip')
    frames = np.arange(round(clip['duration'] * 60) + 1)
    names = [t['bone'] for t in clip['tracks']]
    missing = set(names) - (set(rest) & set(rig.pose.bones.keys()))
    if missing or len(names) != len(set(names)) or hand not in names:
        raise ValueError(f'Check duplicate tracks, {hand} and missing bones: {sorted(missing)}')
    if any(obj.find_armature() != rig for obj in (body, prop)):
        raise ValueError('The performer and prop must share one armature')
    scene = bpy.context.scene
    scene.render.fps, scene.render.fps_base = 60, 1.
    scene.frame_start, scene.frame_end = 0, len(frames) - 1
    scene.frame_set(0)
    ad = rig.animation_data_create()
    if ad.action or ad.nla_tracks:
        raise ValueError('Expected an unanimated game rig')
    action = bpy.data.actions.new(args.clip.stem)
    slot = action.slots.new(id_type='OBJECT', name=rig.name)
    ad.action = action
    ad.action_slot = slot
    bag = anim_utils.action_ensure_channelbag_for_slot(action, slot)
    for track in clip['tracks']:
        name = track['bone']
        keys = track['keys']
        if len(keys) != len(frames) or not np.allclose(
                [k['time'] for k in keys], frames / 60, rtol=0., atol=2e-5):
            raise ValueError(f'{name}: expected a dense take starting at time zero')
        bone = rig.pose.bones[name]
        bone.rotation_mode = 'QUATERNION'
        # glTF may reorient a bone's local axes. For localBind * delta,
        # change the basis of the delta only. Conjugating q by a rotation
        # rotates its xyz vector and leaves w unchanged.
        base = rig.matrix_world @ bone.bone.matrix_local
        change = base.to_3x3().normalized().transposed() @ axes @ rest[name].to_3x3().normalized()
        rot = np.asarray(change.to_quaternion().to_matrix())
        location = np.asarray([k['translation'] for k in keys]) @ np.asarray(change).T
        q = np.asarray([k['rotation'] for k in keys])
        length = np.linalg.norm(q, axis=1, keepdims=True)
        if not np.isfinite(location).all() or not np.isfinite(length).all() or length.min() < 1e-8:
            raise ValueError(f'{name}: invalid translation or rotation')
        q = np.column_stack((q[:, 3], q[:, :3] @ rot.T)) / length
        flip = np.sum(q[1:] * q[:-1], axis=1) < 0
        q[1:] *= np.cumprod(np.where(flip, -1, 1))[:, None]
        add_channels(bag, bone, 'rotation_quaternion', frames, q)
        add_channels(bag, bone, 'location', frames, location)
    del clip

    # Make the deform rig easy to select without drawing the face bones
    # over the skin. Keep the body and its rigid accessory visible together.
    rig.data.display_type = 'STICK'
    rig.show_in_front = False
    bpy.ops.object.select_all(action='DESELECT')
    rig.select_set(True)
    bpy.context.view_layer.objects.active = rig
    scene.frame_set(0)
    center = rig.matrix_world @ rig.pose.bones['pelvis'].head
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == 'VIEW_3D':
                space = area.spaces.active
                space.overlay.show_relationship_lines = False
                space.region_3d.view_location = center
                space.region_3d.view_distance = 3.5
                space.region_3d.view_rotation = Quaternion((1, 0, 0), np.pi / 2)
    out = args.output / 'Performance.blend'
    print('Action:', action.name, len(frames), 'frames,', len(bag.fcurves), 'curves', flush=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(out.resolve()), compress=True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--character', type=Path, default=Path('Projects/HatsuneMiku/Content/Characters/Cinderella'))
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--clip', type=Path)
    parser.add_argument('--skin', choices=('Cinderella-Skeletal.gltf','Cinderella-Dance.gltf'),
                        default='Cinderella-Skeletal.gltf')
    parser.add_argument('--finger-pose', type=Path,
                        help='Optional calibrated local XYZW deltas for the microphone handle')
    parser.add_argument('--hand', choices=('hand_l','hand_r'), default='hand_r')
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    if not bpy.app.background:
        raise RuntimeError('Requires a disposable background Blender process')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    args.output.mkdir(exist_ok=True, parents=True)
    rest = game_rest(args.character)
    rig, body, prop = bind_prop(args.character, rest, args.hand, args.skin)
    grip = export_grip(args.character, prop, rest, args.hand)
    if args.finger_pose:
        # The bind-axis reflection check in export_grip permits the same
        # local calibration on either side. Never copy a wrist transform.
        fingers = read(args.finger_pose)
        if {n[:-2] for n in grip['fingers']} != set(fingers):
            raise ValueError('Expected exactly the fifteen finger joints without side suffixes')
        for name in grip['fingers']:
            q = np.asarray(fingers[name[:-2]],dtype=float)
            if q.shape != (4,) or not np.isclose(np.linalg.norm(q),1.,atol=1.e-6):
                raise ValueError('Invalid local finger rotation: '+name)
            grip['fingers'][name] = q.tolist()
    (args.output/'Grip.json').write_text(json.dumps(grip, indent=2)+'\n', encoding='utf8')
    print('Grip:', len(prop.data.vertices), grip['capsules'], flush=True)
    if args.clip:
        animate(rig, body, prop, rest, grip['hand'], args)


axes = Matrix(((1,0,0), (0,0,-1), (0,1,0)))
if __name__ == '__main__':
    main()
