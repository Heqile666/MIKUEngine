"""Build an alternative skin buffer for Cinderella's existing elbow rig.

The optimization uses only bind geometry and synthetic joint rotations.
No dance or animation is an input. It never replaces the source buffer.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from RetargetPmdDance import matrix, mesh_reader


def _length(x):
    return np.linalg.norm(x, axis=-1)


def _unit(x):
    return x / np.maximum(1.e-10, _length(x))[..., None]


def _bend(degrees):
    # Both limbs hinge about local -Y. The right bone's long axis is -X.
    half = -.5 * np.deg2rad(degrees)
    return matrix(np.column_stack((0*half, np.sin(half), 0*half, np.cos(half))))


def _solve(points, normals, faces, proximal, distal, helpers, fraction, weld):
    """Transfer weight from upperarm_ft_01 to lowerarm, or vice versa.

    Synthetic poses span shallow to deep bends in three planes. The skin
    position is affine in each vertex's weight transfer. Cross products of
    deformed edges therefore give analytic derivatives of signed face area.
    """
    angles = np.tile([40., 70., 85., 95., 110., 125., 140.], 3)
    roll = .5 * np.deg2rad(np.repeat([-15., 0., 15.], 7))
    basis = matrix(np.column_stack((np.sin(roll), 0*roll, 0*roll, np.cos(roll))))
    forearm = basis @ _bend(angles) @ basis.swapaxes(1, 2)
    # The retargeter gives the corrective parent one eighth of the flexion.
    auxiliary = forearm @ _bend(-.125 * angles)
    direction = np.einsum("bij,nj->bni", forearm - np.eye(3), points)
    adjustment = np.einsum("bij,nj->bni", auxiliary - forearm, points)
    start = points[None] + fraction[None, :, None] * direction + helpers[None, :, None] * adjustment

    a, b, c = faces.T
    cross = np.cross(points[b] - points[a], points[c] - points[a])
    area = _length(cross)
    winding = np.sign(np.sum(cross * normals[faces].sum(1), axis=1))
    smooth = normals[None] + np.einsum("bij,nj->bni", forearm - np.eye(3), normals) * fraction[None, :, None]
    expected = _unit(smooth[:, faces].sum(2)) * winding[None, :, None]
    mass = np.clip(area / np.median(area), .25, 3.)

    # Keep existing influences, cap transfers at 4.5 points before blending,
    # and reduce the allowance for vertices with a long lever arm (metres).
    limit = np.minimum(.045, .001 / np.maximum(_length(points[:, [0, 2]]), 1.e-9))
    limit[(helpers <= 1.e-5) | (distal == 0) | (proximal == 0)] = 0
    lower = -np.minimum(.9 * distal, limit)
    upper = np.minimum(.9 * proximal, limit)
    _, groups = np.unique(np.round(weld, 6), axis=0, return_inverse=True)
    groups = groups.ravel()
    copies = np.bincount(groups)
    # Shared limits prevent one copy of a split UV vertex from separating.
    lo, hi = np.full(len(copies), -1.), np.full(len(copies), 1.)
    np.maximum.at(lo, groups, lower)
    np.minimum.at(hi, groups, upper)
    d = np.zeros(len(points))
    momentum, variance = d.copy(), d.copy()
    for iteration in range(35):
        posed = start + direction * d[None, :, None]
        x, y, z = posed[:, a], posed[:, b], posed[:, c]
        face = np.cross(y - x, z - x) / area[None, :, None]
        ratio = np.maximum(1.e-8, _length(face))
        normal = face / ratio[..., None]
        cosine = (normal * expected).sum(2)
        # Penalize area loss and stretch, with extra weight near collapse.
        # A smooth penalty near tangent faces discourages flipping without
        # applying unbounded normal forces to triangles already collapsed.
        grad = (ratio - 1 + 1.5 * np.minimum(ratio - .45, 0))[..., None] * normal
        pressure = -.70 * np.exp(-((cosine + .12) / .40)**2) / np.maximum(.25, ratio)
        grad += pressure[..., None] * (expected - cosine[..., None] * normal)
        derivative = (np.cross(z - y, direction[:, a]), np.cross(direction[:, b], z - x),
                      np.cross(y - x, direction[:, c]))
        # Regularize towards the authored weights. Pool gradients across seams.
        g = 100. * d
        for corner, jacobian in zip((a, b, c), derivative):
            term = mass * (grad * jacobian).sum(2).mean(0) / area
            g += np.bincount(corner, term, minlength=len(d))
        g = (np.bincount(groups, g) / copies)[groups]
        momentum = .9 * momentum + .1 * g
        variance = .995 * variance + .005 * g**2
        step = .006 * (1 - iteration / 38) * momentum / np.sqrt(variance + 1.e-10)
        d = np.clip(d - step, lo[groups], hi[groups])
    return .75 * d


def elbow_weights(vertices, normals, triangles, joints, weights, names, rest):
    """Return a new weight array and per-side diagnostics, leaving inputs intact."""
    result = weights.copy()
    report = {}
    vertices = np.asarray(vertices, dtype=float)
    a, b, c = triangles.T
    cross = np.cross(vertices[b] - vertices[a], vertices[c] - vertices[a])
    agreement = (_unit(cross) * _unit(normals[triangles].sum(1))).sum(1)
    valid = (_length(cross) > 2.e-7) & (np.abs(agreement) > .65)
    indices = {name: i for i, name in enumerate(names)}
    for side in ("_l", "_r"):
        def mask(*bones):
            return np.isin(joints, [indices[b + side] for b in bones])

        prox = mask("upperarm_ft_01")
        dist = mask("lowerarm")
        helper = mask("lowerarm_fwd", "lowerarm_bck")
        influence = (helper * weights).sum(1)
        active = valid & (influence[triangles] > 1.e-5).any(1)
        if not active.any():
            raise ValueError(f"Missing elbow weights on {side}")
        ids, remap = np.unique(triangles[active], return_inverse=True)
        bind = rest["lowerarm" + side]
        positions = (vertices[ids] - bind[:3, 3]) @ bind[:3, :3]
        fraction = ((dist | helper | mask("lowerarm_twist_01")) * weights).sum(1)
        change = _solve(positions, normals[ids] @ bind[:3, :3], remap.reshape(-1, 3),
                        (prox * weights).sum(1)[ids], (dist * weights).sum(1)[ids],
                        influence[ids], fraction[ids], vertices[ids])
        result[ids] += (dist[ids].astype(float) - prox[ids]) * change[:, None]
        report[side] = {"faces": int(active.sum()), "vertices": int(np.count_nonzero(change)),
                        "max_transfer": float(np.max(np.abs(change)))}
    if (not np.isfinite(result).all() or np.min(result) < 0 or np.max(result) > 1
            or np.max(np.abs(result.sum(1) - weights.sum(1))) > 1.e-6
            or np.any((result > 0) != (weights > 0))):
        raise ValueError("Invalid elbow weights")
    return result, report


def build_candidate(source, output):
    """Write a new binary with only the shared Skin and SkinOutline weights modified."""
    source, output = Path(source), Path(output)
    if output.suffix.lower() != ".bin" or output.exists():
        raise ValueError("Choose an unused .bin output path")
    model, read = mesh_reader(source)
    skin = model["skins"][0]
    names = [model["nodes"][i]["name"] for i in skin["joints"]]
    skeleton = json.loads((source.parent / skin["extras"]["mikuSkeleton"]).read_bytes())
    rest = {"": np.eye(4)}
    for bone in skeleton["bones"]:
        rest[bone["name"]] = rest[bone["parent"]] @ np.reshape(bone["localBind"], (4, 4)).T
    sections = {model["materials"][p["material"]]["name"]: p for p in model["meshes"][0]["primitives"]}
    section = sections["Skin"]
    attrs = section["attributes"]
    weight_id = attrs["WEIGHTS_0"]
    users = {name for name, p in sections.items() if p["attributes"].get("WEIGHTS_0") == weight_id}
    if users != {"Skin", "SkinOutline"}:
        raise ValueError(f"Unexpected weight sharing {users}")
    accessor = model["accessors"][weight_id]
    view = model["bufferViews"][accessor["bufferView"]]
    if accessor["componentType"] != 5126 or accessor["type"] != "VEC4" or view.get("byteStride", 16) != 16:
        raise ValueError("Expected a tightly packed float4 weight buffer")
    weights, report = elbow_weights(read(attrs["POSITION"]), read(attrs["NORMAL"]),
                                    read(section["indices"]).reshape(-1, 3), read(attrs["JOINTS_0"]),
                                    read(weight_id), names, rest)
    path = source.parent / model["buffers"][view["buffer"]]["uri"]
    buffer = bytearray(path.read_bytes())
    offset = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
    buffer[offset:offset + weights.nbytes] = weights.tobytes()
    with output.open("xb") as writer:
        writer.write(buffer)
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Cinderella-Skeletal.gltf")
    parser.add_argument("output", type=Path, help="New candidate .bin file")
    options = parser.parse_args()
    print(json.dumps(build_candidate(options.source, options.output), indent=2))
