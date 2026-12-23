"""Verify a full 60 Hz --fit-performer export against the dance and camera VMD.

The test projects the baked head, eyes and body landmarks, not rendered pixels.
Run from the repository root with the same --map and --clip-start as the bake.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from RetargetCamera import (actor_transform, apply, baked_pose, camera_pose, camera_samples,
                            fit_framing, match_performance, read_camera, resample, rotation, tr)


def check(content, animation, camera, track, scene, start, motion=None, source=None):
    landmarks = {}
    if motion is None:
        _, eyes = baked_pose(content, json.loads(animation.read_bytes()), landmarks)
    else:
        scale, shift, frames, eyes, offset = match_performance(
            content, source or motion.parent, animation, start, np.array([start]), landmarks, motion)
    data = json.loads(track.read_bytes())
    values = np.asarray(data['frames'])
    assert values.shape == (len(eyes), 7) and np.isfinite(values).all()
    times = start + np.arange(len(eyes)) * .5
    keys = read_camera(camera)
    samples, held, cuts = camera_samples(keys, times)
    np.testing.assert_array_equal(data['cuts'], cuts)
    hold = np.flatnonzero(held < times)
    hold = hold[hold > 0]
    np.testing.assert_array_equal(values[hold], values[hold - 1])
    np.testing.assert_allclose(values[:, 6], samples[:, 7], atol=1e-6)

    actor = actor_transform(scene)
    camera_world = rotation(np.radians(values[:, 3:6]), 'zyx')
    actor_rotation = actor[:3, :3] / np.linalg.norm(actor[:3, 0])
    basis = actor_rotation.T @ camera_world
    expected = rotation(samples[:, 3:6] * [1., 1., -1.], 'yxz')
    np.testing.assert_allclose(basis, expected, atol=1e-7)
    origin = (values[:, :3] - actor[:3, 3]) @ np.linalg.inv(actor[:3, :3]).T
    assert origin[:, 1].min() > 0., 'Camera below the actor floor'

    # Check actual transforms from the JSON. A sphere of radius r fits in
    # each side plane when its center has at least r perpendicular clearance.
    slope = np.tan(np.radians(values[:, 6:7] / 2)) * [16 / 9, 1.]
    if motion is not None:
        raw, _ = camera_pose(samples, scale, shift)
        correction = fit_framing(keys, scale, shift, frames, eyes, landmarks, offset)
        np.testing.assert_allclose(origin, raw + resample(correction, frames, held), atol=1e-6)
        view = apply(tr(basis), eyes - raw)
        misses = (abs(view[:, :2]) > -view[:, 2:] * slope).any(axis=1)
        print('Unadjusted camera: %d eye centers outside the frame' % misses.sum())
        print('Camera shift in metres (median, p95, max)',
              np.percentile(np.linalg.norm(origin - raw, axis=1), [50, 95, 100]))
    face = apply(tr(basis), eyes - origin)
    depth = -face[:, 2:]
    margin = (depth * slope - abs(face[:, :2])) / np.hypot(1., slope)
    assert margin.min() >= .11, ('Face clipped at VMD frame', times[margin.min(1).argmin()])
    wide = depth[:, 0] * slope[:, 1] > 1.55
    for name in ('head', 'spine_03', 'pelvis', 'hand_l', 'hand_r', 'foot_l', 'foot_r'):
        local = apply(tr(basis), landmarks[name] - origin)
        check_frames = np.ones(len(times), bool) if name == 'head' else wide
        out = (abs(local[:, :2]) > -local[:, 2:] * slope).any(1) & check_frames
        assert not out.any(), (name, 'out of view at VMD frames', times[out][:8])
    print(len(times), 'frames,', len(cuts), 'cuts,', wide.sum(), 'wide samples')
    print('Minimum floor height %.3f m, eye depth %.3f m, face clearance %.3f m'
          % (origin[:, 1].min(), depth.min(), margin.min()))
    print('Peak absolute eye NDC', np.max(abs(face[:, :2] / (depth * slope)), axis=0))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('animation', type=Path)
    parser.add_argument('camera', type=Path)
    parser.add_argument('track', type=Path)
    parser.add_argument('--content', type=Path, default=Path('Projects/HatsuneMiku/Content'))
    parser.add_argument('--map', type=Path)
    parser.add_argument('--motion', type=Path, help='Compare with the original framing of this motion VMD')
    parser.add_argument('--source', type=Path, help='PMD source folder (default: motion directory)')
    parser.add_argument('--clip-start', type=float, default=0.)
    args = parser.parse_args()
    check(args.content, args.animation, args.camera, args.track, args.map, args.clip_start,
          args.motion, args.source)
