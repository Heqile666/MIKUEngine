"""Synthetic stage and leg tests. Run with python -B Tools/MmdMotion/TestGroundDance.py."""
import unittest

import numpy as np

from GroundDance import plant, solve, support_point, support_targets, surface_heights


def ramp():
    # y = .2 + x/4 - z/8, with opposite windings across the diagonal.
    corners = np.array([[-1., .075, -1.], [1., .575, -1.],
                        [1., .325, 1.], [-1., -.175, 1.]])
    return corners[[[0, 1, 2], [0, 3, 2]]]


SOLE = np.array([[0., -.10, -.12], [0., -.08, .12]])


class GroundDanceTests(unittest.TestCase):
    def test_highest_surface_and_open_edges(self):
        wall = np.array([[[0., 1., 0.], [0., 2., 0.], [0., 2., 1.]]])
        floor = np.concatenate((ramp(), wall, ramp() - [0., .5, 0.]))
        points = np.array([[.6, -.4], [-.8, .4], [0., 0.], [1., 1.], [1.01, 0.]])
        heights = surface_heights(floor, points)
        np.testing.assert_allclose(heights[:4], [.4, -.05, .2, .325])
        self.assertTrue(np.isneginf(heights[-1]))

    def test_slope_can_put_the_higher_toe_closer_than_the_heel(self):
        frame = np.array([[0., 0., 1., -.15], [0., 1., 0., .13],
                          [-1., 0., 0., .22], [0., 0., 0., 1.]])
        ankle = np.array([[.05, .42, .10]])
        gap = support_point(ankle, np.eye(3)[None], SOLE, frame, ramp())
        # In world space the toe is at (.07, .47, .17).
        np.testing.assert_allclose(gap, [.47 - (.2 + .07/4 - .17/8)])

    def test_outside_stage_cannot_support_a_shoe(self):
        with self.assertRaisesRegex(ValueError, 'left the stage'):
            support_point(np.array([[2., .4, 0.]]), np.eye(3)[None], SOLE, np.eye(4), ramp())

    def test_support_with_missing_forward_tap_at_stage_edge(self):
        # The heel is 5 mm from the edge, the toe points down the slope
        # towards the centre. Both remain on the ramp.
        sole = np.array([[0., -.1, 0.], [-.15, -.12, 0.]])
        ankle = np.array([[.995, .6, 0.]])
        gap = support_point(ankle, np.eye(3)[None], sole, np.eye(4), ramp())
        np.testing.assert_allclose(gap, [.5 - (.2 + .995/4)])

    def test_airborne_transfer_and_penetration(self):
        gaps = np.array([[.12, .22], [.16, .17], [.20, .20], [.17, .16],
                         [.22, .12], [-.01, .09]])
        drop, dy = support_targets(gaps, tolerance=.001)
        settled = gaps + dy
        np.testing.assert_allclose(settled.min(1), .001)
        np.testing.assert_allclose(settled[:5], settled[4::-1, ::-1])
        np.testing.assert_allclose(settled[[0, 5]], [[.001, .101], [.001, .101]])
        self.assertTrue(.001 < settled[1, 1] < .011)
        np.testing.assert_allclose(drop[[2, 5]], [.199, -.011])

    def test_plant_reduces_translation_but_leaves_a_free_step_alone(self):
        def travel(points):
            return np.linalg.norm(np.diff(points, axis=0), axis=1).sum()

        t = np.linspace(-1., 1., 9)
        ankle = np.column_stack((.008*t, np.full_like(t, .10), -.006*t))
        rotation = np.broadcast_to(np.eye(3), (len(t), 3, 3))
        shift = plant(ankle, rotation, SOLE, np.zeros_like(t))
        np.testing.assert_allclose(shift[:, 1], 0.)
        self.assertLess(travel(ankle + shift), .3*travel(ankle))
        np.testing.assert_allclose(plant(ankle, rotation, SOLE, .1 + .04*t), 0.)

    def test_pivot_about_a_stationary_heel_needs_no_correction(self):
        angles = np.linspace(0., np.pi/2, 13)
        rotation = np.array([[[np.cos(a), 0., np.sin(a)], [0., 1., 0.],
                              [-np.sin(a), 0., np.cos(a)]] for a in angles])
        ankle = -(rotation @ SOLE[0])
        shift = plant(ankle, rotation, SOLE, np.zeros(len(angles)))
        np.testing.assert_allclose(shift, 0., atol=1e-12)

    def test_two_link_ik_reaches_both_contacts_without_stretch_or_knee_flip(self):
        lift = np.array([.02, .06, .15, .08, .02])
        legs, slides = [], []
        for sign in (-1., 1.):
            hip = np.column_stack((np.full_like(lift, sign*.1), .8 + lift, np.zeros_like(lift)))
            knee = hip + [0., -.4, .12]
            ankle = knee + [0., -.35, -.12]
            legs.append((hip, knee, ankle))
            slides.append(np.tile([sign*.008, 0., .004], (len(lift), 1)))
        offset, turns = solve(legs, np.column_stack((lift, lift)), slides)
        np.testing.assert_allclose(offset[:, [0, 2]], 0.)
        self.assertEqual(len(turns), 2)
        for (h, k, a), (upper, lower), slide in zip(legs, turns, slides):
            thigh = (upper @ (k-h)[..., None])[..., 0]
            shin = (lower @ (a-k)[..., None])[..., 0]
            np.testing.assert_allclose(np.linalg.norm(thigh, axis=1), np.hypot(.4, .12))
            np.testing.assert_allclose(np.linalg.norm(shin, axis=1), .37)
            self.assertTrue(np.all(thigh[:, 2] > 0.))
            target = a + slide
            target[:, 1] = .0503
            np.testing.assert_allclose(h + offset + thigh + shin, target, atol=1e-10)

    def test_rejects_unreachable_foot_or_undefined_bend_plane(self):
        leg = tuple(np.array([[0., y, 0.]]) for y in (.9, .5, .1))
        for x, reason in [(1., 'outside leg reach'), (0., 'bend plane')]:
            with self.subTest(x=x), self.assertRaisesRegex(ValueError, reason):
                solve([leg], np.array([[.05]]), [np.array([[x, 0., 0.]])])


if __name__ == '__main__':
    unittest.main()
