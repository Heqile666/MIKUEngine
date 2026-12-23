"""Redistribute axial roll over the existing upper-arm and thigh helper bones."""

import numpy as np


def _roll(m):
    # Project a local rotation on X without choosing a quaternion sign.
    # These two terms are 4*q.x*q.w and 2*(q.w**2 - q.x**2).
    y = m[:, 2, 1] - m[:, 1, 2]
    x = m[:, 1, 1] + m[:, 2, 2]
    good = np.flatnonzero(x*x + y*y > 1.e-12)
    if not len(good):
        return np.zeros(len(m))
    # A 180-degree swing has no preferred twist. Interpolate across that
    # singularity on a continuous branch before taking half the rotation.
    angle = np.unwrap(np.arctan2(y[good], x[good]))
    return np.interp(np.arange(len(m)), good, angle)


def _x_rotation(angle):
    c, s = np.cos(angle), np.sin(angle)
    r = np.zeros((len(angle), 3, 3))
    r[:, 0, 0] = 1.
    r[:, 1, 1] = r[:, 2, 2] = c
    r[:, 2, 1], r[:, 1, 2] = s, -s
    return r


def _x_quat(angle):
    q = np.zeros((len(angle), 4))
    q[:, 0], q[:, 3] = np.sin(.5*angle), np.cos(.5*angle)
    return q


def split_limb_twist(world, rest):
    """Remove proximal roll in place and return local XYZW helper rotations.

    Call after solving limbs, before converting the world deltas to local
    rotations. Both sides of the rig use local +/-X along the bone. Removing
    only the axial factor keeps the elbow/knee position. The child retains
    its world orientation, so hands, props and foot plants stay in place.
    """
    helpers = {}
    for side in ('_l', '_r'):
        for anchor, parent, child in (('clavicle'+side, 'upperarm', 'lowerarm'),
                                      ('pelvis', 'thigh', 'calf')):
            p, c = parent+side, child+side
            bind = rest[p][:3, :3]
            local = bind.T @ world[anchor].swapaxes(1, 2) @ world[p] @ bind
            swing = world[p] @ bind @ _x_rotation(-_roll(local)) @ bind.T
            world[p] = swing

            distal = rest[c][:3, :3]
            twist = _roll(distal.T @ swing.swapaxes(1, 2) @ world[c] @ distal)
            helpers[parent+'_twist_01'+side] = _x_quat(.5*twist)
            if parent == 'upperarm':
                helpers['upperarm_ft_01'+side] = _x_quat(twist)
    return helpers
