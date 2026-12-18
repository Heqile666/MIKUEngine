"""Alf's head frame and face shadow samples from the showcase mesh and component settings."""

from array import array
import json
from pathlib import Path
import struct


SETTINGS = json.loads(Path(__file__).with_suffix(".json").read_bytes())
AXES = ("HeadUpLocal", "HeadForwardLocal", "HeadSideLocal")


def portrait_head(mesh_path):
    """Read the head bind frame without requiring NumPy in the scene builder."""
    mesh = json.loads(mesh_path.read_bytes())
    skin, = mesh["skins"]
    head, = [i for i, node in enumerate(skin["joints"]) if mesh["nodes"][node]["name"] == "head"]
    accessor = mesh["accessors"][skin["inverseBindMatrices"]]
    if accessor["type"] != "MAT4" or accessor["componentType"] != 5126 or head >= accessor["count"]:
        raise ValueError(f"Expected a float head inverse bind matrix in {mesh_path}")
    view = mesh["bufferViews"][accessor["bufferView"]]
    offset = view.get("byteOffset", 0) + accessor.get("byteOffset", 0) + head * view.get("byteStride", 64)
    with (mesh_path.parent / mesh["buffers"][view["buffer"]]["uri"]).open("rb") as stream:
        stream.seek(offset)
        matrix = struct.unpack("<16f", stream.read(64))
    if matrix[3::4] != (0, 0, 0, 1):
        raise ValueError(f"Expected an affine head transform in {mesh_path}")

    # glTF is column-major. Invert [A,t] as [A^-1,-A^-1 t], retaining the
    # original scale. Cross products of A's rows give the columns of adj(A).
    def cross(u, v):
        return (u[1]*v[2] - u[2]*v[1], u[2]*v[0] - u[0]*v[2], u[0]*v[1] - u[1]*v[0])

    a, b, c = (matrix[i:12:4] for i in range(3))
    columns = cross(b, c), cross(c, a), cross(a, b)
    determinant = sum(x * y for x, y in zip(a, columns[0]))
    axes = [[v / determinant for v in column] for column in columns]
    origin = [-sum(x * y for x, y in zip(row, matrix[12:15])) for row in zip(*axes)]
    center = SETTINGS["ImportedBounds"]["Origin"]
    return {"HeadOrigin": array("f", origin).tolist(),
            **{key: array("f", axes[i]).tolist() for key, i in zip(AXES, (0, 2, 1))},
            "ModelCenter": [center[k] * 0.01 for k in "XZY"]}


def shadow_anchors(mesh_path):
    """Encode the two face sample groups as a one-row DX10 RGBA32F texture."""
    import numpy as np

    head = portrait_head(mesh_path)
    settings = SETTINGS["ComponentPreSettings"]
    points = np.array([[point[k] for k in "XYZ"] for point in settings["CartoonFaceSamplePoint"]])
    offset = [settings["CartoonFaceCenterOffset"][k] for k in "XYZ"]
    upper = settings["CartoonFaceUpperSampleCount"]
    lower = len(points) - upper
    if upper <= 0 or lower <= 0:
        raise ValueError("Expected upper and lower face shadow samples")
    anchors = np.empty((len(points), 4), dtype="<f4")
    anchors[:, :3] = (points + offset) @ np.array([head[key] for key in AXES]) * 0.01 + head["HeadOrigin"]
    anchors[:upper, 3] = 12 / upper
    anchors[upper:, 3] = 12 / lower
    header = struct.pack("<4s7I44x2I4s20xI16x", b"DDS ", 124, 0x100f, 1, len(anchors), anchors.nbytes,
                         0, 1, 32, 4, b"DX10", 0x1000)
    return header + struct.pack("<5I", 2, 3, 0, 1, 0) + anchors.tobytes()
