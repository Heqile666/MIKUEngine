"""Small glTF fixtures for offline arm contact checks. No project assets needed."""
import json
from pathlib import Path
import tempfile
import unittest

import numpy as np

from ArmContactMesh import ArmContactMesh


FLAT = np.array([[-1, -1, 0], [1, -1, 0], [0, 1, 0]], float)
UPRIGHT = np.array([[0, -.4, -.6], [0, .4, -.6], [0, 0, .6]])
HANDS = ('hand_l', 'hand_r')


def shifted(x):
    transform = np.eye(4)
    transform[0, 3] = x
    return transform


def skin(path, names, parts, children=None):
    """Each entry is one primitive sharing a material, with up to four joint weights."""
    data = bytearray()
    views, accessors, primitives = [], [], []

    def add(values, dtype, code, kind):
        values = np.asarray(values, dtype=dtype)
        views.append(dict(buffer=0, byteOffset=len(data), byteLength=values.nbytes))
        accessors.append(dict(bufferView=len(views)-1, componentType=code, count=len(values), type=kind))
        data.extend(values.tobytes())
        return len(accessors)-1

    for points, influences in parts:
        joints = np.zeros((len(points), 4), '<u2')
        weights = np.zeros_like(joints, dtype='<f4')
        for k, (name, weight) in enumerate(influences.items()):
            joints[:, k] = names.index(name)
            weights[:, k] = weight
        attrs = dict(POSITION=add(points, '<f4', 5126, 'VEC3'),
                     JOINTS_0=add(joints, '<u2', 5123, 'VEC4'),
                     WEIGHTS_0=add(weights, '<f4', 5126, 'VEC4'))
        primitives.append(dict(material=0, attributes=attrs,
                               indices=add(np.arange(len(points)), '<u4', 5125, 'SCALAR')))
    nodes = [dict(name=name) for name in names]
    for parent, child in children or []:
        nodes[names.index(parent)].setdefault('children', []).append(names.index(child))
    nodes.append(dict(mesh=0, skin=0))
    binary = path.with_suffix('.bin')
    binary.write_bytes(data)
    doc = dict(asset=dict(version='2.0'), nodes=nodes, skins=[dict(joints=list(range(len(names))))],
               meshes=[dict(primitives=primitives)], materials=[dict(name='fabric')],
               buffers=[dict(uri=binary.name, byteLength=len(data))], bufferViews=views, accessors=accessors)
    path.write_text(json.dumps(doc), encoding='utf8')
    return path


class ArmContactTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.body = Path(folder.name) / 'body.gltf'
        self.prop = Path(folder.name) / 'prop.gltf'
        self.rest = {n: np.eye(4) for n in HANDS}

    def test_crossing_only(self):
        for triangle, expected in [
                (UPRIGHT, True), (UPRIGHT[::-1], True),
                (UPRIGHT + [0, 0, .6], False),   # edge on the surface
                (UPRIGHT - [0, 0, .6], False),   # point on the surface
                (FLAT * .4, False), (UPRIGHT * 0, False),
                (UPRIGHT + [.9, .6, 0], False)]:  # intersecting boxes, separated faces
            with self.subTest(triangle=triangle):
                skin(self.body, HANDS, [(FLAT, {'hand_l': 1}), (triangle, {'hand_r': 1})])
                mesh = ArmContactMesh(self.body, self.rest)
                self.assertEqual(mesh.query(self.rest.get).tolist(), [expected])

    def test_batched_repeated_queries_and_fixed_snapshot(self):
        skin(self.body, HANDS, [(FLAT, {'hand_l': 1}), (FLAT + 8, {'hand_l': 1}),
                                (UPRIGHT, {'hand_r': 1})])
        mesh = ArmContactMesh(self.body, self.rest)
        count = 75
        pose = {'hand_l': np.eye(4), 'hand_r': np.tile(np.eye(4), (count, 1, 1))}
        hit = np.arange(count) % 3 != 0
        pose['hand_r'][~hit, 0, 3] = 4
        np.testing.assert_array_equal(mesh.query(pose.get), hit)
        fixed = mesh.fixed(pose.get, count)
        pose['hand_l'][0, 3] = -4
        self.assertFalse(mesh.query(pose.get).any())
        active = np.arange(count) % 2 == 1
        np.testing.assert_array_equal(mesh.query(pose.get, active=active, fixed=fixed), active & hit)
        pose['hand_r'][:, 0, 3] = 0
        self.assertTrue(mesh.query(pose.get, fixed=fixed).all())

    def test_prop_uses_own_joint_order_and_only_crosses_other_side(self):
        for held, free in (HANDS, HANDS[::-1]):
            skin(self.body, HANDS, [(UPRIGHT, {held: 1}), (UPRIGHT + [3, 0, 0], {free: 1})])
            skin(self.prop, HANDS[::-1], [(FLAT, {held: 1})])
            mesh = ArmContactMesh(self.body, self.rest, hand=held, prop=self.prop)
            self.assertFalse(mesh.query(self.rest.get).any())  # intended grip
            moved = {held: shifted(0), free: shifted(-3)}
            self.assertTrue(mesh.query(moved.get).all())
            self.assertFalse(ArmContactMesh(self.body, self.rest, hand=held).query(moved.get).any())
            with self.assertRaises(ValueError):
                ArmContactMesh(self.body, self.rest, hand=free, prop=self.prop)

    def test_four_weight_skin_in_bind_space(self):
        influences = {'cuff': .55, 'seam': .25, 'wrist': .15, 'tip': .05}
        names = HANDS + tuple(influences)
        skin(self.body, names, [(FLAT * [.08, 1, 1], {'hand_l': 1}),
                                (UPRIGHT - [2, 0, 0], influences)],
             children=[('hand_r', n) for n in influences])
        rest = {n: shifted(i) for i, n in enumerate(names)}
        mesh = ArmContactMesh(self.body, rest)
        self.assertFalse(mesh.query(rest.get).any())
        pose = rest.copy()
        for name, offset in zip(influences, (1.2, 3., 3., 2.8)):
            pose[name] = shifted(offset) @ rest[name]
        self.assertTrue(mesh.query(pose.get).all())

    def test_invalid_data_cannot_look_like_clearance(self):
        skin(self.body, HANDS, [(FLAT, {'hand_l': 1}), (UPRIGHT, {'hand_r': 1})])
        skin(self.prop, HANDS, [])
        with self.assertRaisesRegex(ValueError, 'skinned triangles'):
            ArmContactMesh(self.body, self.rest, prop=self.prop)
        mesh = ArmContactMesh(self.body, self.rest)
        with self.assertRaisesRegex(ValueError, 'hand_r'):
            mesh.query(dict(self.rest, hand_r=shifted(np.nan)).get)


if __name__ == '__main__':
    unittest.main()
