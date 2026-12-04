"""Reproduce the original two-second foot-IK sample using Python's standard library."""
import math
from pathlib import Path
import struct
import sys


def fixed_name(name, width):
    data = name.encode("cp932")
    if len(data) > width:
        raise ValueError(f"{name} exceeds the VMD field width")
    return data.ljust(width, b"\0")


def rotation(axis, degrees):
    half = math.radians(degrees) / 2
    return tuple(value * math.sin(half) for value in axis) + (math.cos(half),)


def write_motion(path):
    still = (0, 0, 0)
    identity = (0, 0, 0, 1)
    # VMD has four independent incoming curves (X, Y, Z, rotation).
    ease = bytes([38] * 4 + [5] * 4 + [87] * 4 + [122] * 4)
    interpolation = b"".join(ease[offset:] + bytes(offset) for offset in range(4))
    keys = []

    def add(bone, frame, translation=still, quaternion=identity):
        keys.append(struct.pack("<15sI3f4f64s", fixed_name(bone, 15), frame,
                                *translation, *quaternion, interpolation))

    for frame, center, foot in [
        (0, still, still), (12, (-.32, -.24, 0), still),
        (27, (-.55, -.38, .10), (.22, .72, -.22)),
        (40, (-.43, -.30, .04), (.10, .30, -.10)),
        (48, (-.30, -.22, 0), still), (60, still, still),
    ]:
        # Start in a shallow plié, then shift onto the right leg before lifting the left foot.
        add("センター", frame, (center[0], center[1] - 1.2, center[2]))
        add("左足ＩＫ", frame, foot)
    add("右足ＩＫ", 0)
    for side, sign in [("左", -1), ("右", 1)]:
        for frame, angle in [(0, 25), (27, 18), (60, 25)]:
            add(side + "腕", frame, quaternion=rotation((0, 0, 1), angle * sign))
        add(side + "ひじ", 0, quaternion=rotation((1, 0, 0), 14 if sign < 0 else 18))

    header = b"Vocaloid Motion Data 0002".ljust(30, b"\0") + fixed_name("Weight shift", 20)
    switches = ["左足ＩＫ", "右足ＩＫ", "左つま先ＩＫ", "右つま先ＩＫ"]
    ik = struct.pack("<IIBI", 1, 0, 1, len(switches))
    ik += b"".join(fixed_name(name, 20) + b"\x01" for name in switches)
    path.write_bytes(header + struct.pack("<I", len(keys)) + b"".join(keys) + bytes(16) + ik)


if __name__ == "__main__":
    write_motion(Path(sys.argv[1]))
