"""Check source selection and VMD name matching without exporting animation.

Run with Python 3 and NumPy. The synthetic tests do not require local assets.
Use --local DIR --motion PATH --camera PATH --end N for an additional read-only
check against the PMD skeleton in DIR and a pair of local VMD files.
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import unittest
from unittest.mock import patch

import numpy as np

import RetargetCamera as camera
import RetargetPmdDance as dance
from CheckVmdModel import motion_tracks


def raw(name):
    return name.encode('cp932')[:15]


def bone(name):
    return dict(name=name, pos=[0, 0, 0], parent_index=-1)


def synthetic(name, x, weight):
    header = b'Vocaloid Motion Data 0002'.ljust(50, b'\0')
    key = struct.pack('<15sI7f64s', raw(name), 0, x, 0, 0, 0, 0, 0, 1, bytes(64))
    face = struct.pack('<15sIf', raw('あ'), 0, weight)
    return header + struct.pack('<I', 1) + key + struct.pack('<I', 1) + face


class MotionSourceTests(unittest.TestCase):
    def test_digit_aliases_require_one_to_one(self):
        plain, wide = raw('上半身2'), raw('上半身２')
        self.assertEqual(dance.bone_aliases([bone('上半身２')], [plain]), {wide: plain})
        self.assertEqual(dance.bone_aliases([bone('上半身2')], [wide]), {plain: wide})
        self.assertEqual(dance.bone_aliases([bone('上半身２')], [plain, wide]), {})
        self.assertEqual(dance.bone_aliases([bone('上半身２'), bone('上半身2')], [wide]), {})
        self.assertEqual(dance.bone_aliases([bone('左足ＩＫ')], [raw('左足IK')]), {})
        self.assertEqual(dance.bone_aliases([bone('右足１')], [raw('右足1') + b'\x82']), {})

    def test_pose_and_face_select_the_same_file(self):
        directory = Path('Example')
        alternate = Path('Another')/'Performance.vmd'
        files = {directory/'Motion.vmd': synthetic('上半身２', 2, .25),
                 alternate: synthetic('上半身2', 5, .75)}
        skeleton = json.dumps(dict(bones=[bone('上半身２')]))
        frames = np.array([0., .5])
        with patch.object(Path, 'read_text', return_value=skeleton), \
             patch.object(Path, 'read_bytes', autospec=True, side_effect=files.__getitem__):
            for path, x, w in [(None, 2, .25), (alternate, 5, .75)]:
                _, pos, _ = dance.source(directory, frames, path)
                np.testing.assert_array_equal(pos['上半身２'][:, 0], [x, x])
                m = dance.morph_curves(dance.motion_file(directory, path), frames)
                np.testing.assert_array_equal(m['あ'], [w, w])
                # Stop at the library lookup, after reading the selected morph file.
                with patch.object(dance, 'facial_poses', side_effect=FileNotFoundError), \
                     patch.object(dance, 'morph_curves', wraps=dance.morph_curves) as read:
                    with self.assertRaises(FileNotFoundError):
                        dance.face_tracks(directory, directory, frames, {}, {}, path)
                    self.assertEqual(read.call_args.args[0], path or directory/'Motion.vmd')

    def test_camera_uses_the_selected_motion_for_eye_alignment(self):
        path = Path('Another')/'Performance.vmd'
        clip = b'{"version":2,"sampleRate":60}'
        keys = [(f, 10., 0., 0., 0., 0., 0., 0., bytes(24), 30, 0) for f in (0, 1)]
        with patch.object(camera, 'read_camera', return_value=keys) as read, \
             patch.object(Path, 'read_bytes', return_value=clip), \
             patch.object(camera, 'baked_pose', return_value=({}, np.zeros((3, 3)))), \
             patch.object(camera, 'source', side_effect=FileNotFoundError) as sample:
            with self.assertRaises(FileNotFoundError):
                camera.bake(Path(), Path('Dir'), Path('clip'), None, 0, 0, 1, 60,
                            camera_path=Path('Another.vmd'), motion_path=path)
            read.assert_called_once_with(Path('Another.vmd'))
            self.assertEqual(sample.call_args.args[2], path)
            np.testing.assert_array_equal(sample.call_args.args[1], [0., .5, 1.])

    def test_camera_only_input_rejected_as_motion(self):
        header = b'Vocaloid Motion Data 0002'.ljust(54, b'\0')
        with patch.object(Path, 'read_text', return_value='{"bones":[]}'), \
             patch.object(Path, 'read_bytes', return_value=header):
            with self.assertRaisesRegex(ValueError, 'bone tracks'):
                dance.source(Path(), np.array([0.]), Path('Camera.vmd'))


def check_local(directory, motion, camera_path, end):
    bones = json.loads((directory/'Character/Skeleton/Bones.json').read_text('utf8'))['bones']
    _, active = motion_tracks(motion)
    names = Counter(raw(b['name']) for b in bones)
    aliases = dance.bone_aliases(bones, active['bone'])
    matched = {aliases.get(k, k) for k, count in names.items() if count == 1}
    missing = active['bone'] - matched
    if missing:
        raise ValueError('Unmatched or ambiguous active bones: ' +
                         ', '.join(k.decode('cp932', errors='replace') for k in sorted(missing)))
    times = np.arange(end * 2 + 1) / 2.
    _, pos, rotations = dance.source(directory, times, motion)
    morphs = dance.morph_curves(motion, times)
    for track in [*pos.values(), *rotations.values(), *morphs.values()]:
        if len(track) != len(times) or not np.isfinite(track).all():
            raise ValueError('Invalid source track')
    keys = camera.read_camera(camera_path)
    values, _, cuts = camera.camera_samples(keys, times)
    if values.shape != (len(times), 8) or not np.isfinite(values).all():
        raise ValueError('Invalid camera samples')
    tail = values[times >= keys[-1][0]]
    if len(tail):
        np.testing.assert_allclose(tail, np.broadcast_to(tail[0], tail.shape), atol=1e-7)
    print(len(active['bone']), 'active bones matched,', len(aliases), 'numeric aliases,',
          len(active['morph']), 'active morphs read,', len(times), 'samples at 60 Hz')
    print(len(keys), 'camera keys through', keys[-1][0], 'at 30 Hz,', len(cuts), 'cuts')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--local', type=Path)
    parser.add_argument('--motion', type=Path)
    parser.add_argument('--camera', type=Path)
    parser.add_argument('--end', type=int)
    args = parser.parse_args()
    if any(value is not None for value in vars(args).values()):
        if not all(value is not None for value in vars(args).values()) or args.end < 0:
            parser.error('Provide --local, --motion, --camera and a non-negative --end together')
        check_local(args.local, args.motion, args.camera, args.end)
    else:
        unittest.main(argv=['TestMotionSource.py'])
