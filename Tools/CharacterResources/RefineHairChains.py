"""Extend weighted leaf joints into the hair geometry. Requires NumPy.

Writes an overlay for a character directory, leaving the source intact. Copy the
generated files together. Existing material, skeleton and static buffer URIs
continue to refer to the other files in the original character directory.
"""

import argparse
import hashlib
import json
import re
from pathlib import Path

import numpy as np


class Skin:
    def __init__(self, path):
        self.path = path
        self.data = json.loads(path.read_text(encoding="utf-8-sig"))
        self.skin, = self.data["skins"]
        self.nodes = self.data["nodes"]
        self.joints = self.skin["joints"]
        self.names = [self.nodes[n]["name"] for n in self.joints]
        self.ids = {s: i for i, s in enumerate(self.names)}
        if len(self.ids) != len(self.names):
            raise ValueError(f"Ambiguous joint names in {path}")
        self.children = {self.nodes[p]["name"]: [self.nodes[k].get("name") for k in self.nodes[p].get("children", [])]
                         for p in self.joints}
        self.buffer = next(i for i, b in enumerate(self.data["buffers"]) if b["uri"] == path.with_suffix(".bin").name)
        self.raw = bytearray(path.with_suffix(".bin").read_bytes())
        self.inverse = self.view(self.skin["inverseBindMatrices"], "MAT4").reshape(-1, 4, 4).transpose(0, 2, 1)
        self.bind = np.linalg.inv(self.inverse.astype(float))
        if len(self.bind) != len(self.names):
            raise ValueError("Expected one inverse bind matrix per joint")

    def view(self, index, kind):
        a = self.data["accessors"][index]
        v = self.data["bufferViews"][a["bufferView"]]
        if (a["type"] != kind or a.get("normalized") or "sparse" in a or v["buffer"] != self.buffer):
            raise ValueError(f"Expected uncompressed skin data in {self.path.stem}.bin")
        width = {"MAT4": 16, "VEC3": 3, "VEC4": 4}[kind]
        dtype = np.dtype({5123: "<u2", 5126: "<f4"}[a["componentType"]])
        offset = v.get("byteOffset", 0) + a.get("byteOffset", 0)
        stride = v.get("byteStride", width * dtype.itemsize)
        return np.ndarray((a["count"], width), dtype, self.raw, offset, (stride, dtype.itemsize))

    def streams(self, materials):
        # Reversed outlines and transmission often reuse the exact accessors.
        # Separate copies receive the same spatial transfer in bind space.
        seen = set()
        for mesh in self.data["meshes"]:
            for part in mesh["primitives"]:
                name = self.data["materials"][part["material"]]["name"]
                if materials and name not in materials:
                    continue
                a = part["attributes"]
                key = a["JOINTS_0"], a["WEIGHTS_0"]
                if key in seen:
                    continue
                seen.add(key)
                points = self.view(a["POSITION"], "VEC3")
                joints, weights = self.view(key[0], "VEC4"), self.view(key[1], "VEC4")
                if joints.dtype != np.uint16 or weights.dtype != np.float32:
                    raise ValueError("Expected ushort joints and float weights")
                yield name, points.astype(float), joints, weights

    def extend(self, additions):
        inverse = [m.astype(float) for m in self.inverse]
        for parent, name, translation in additions:
            if name in self.ids or len(self.joints) >= 65535:
                raise ValueError(f"Cannot add joint {name}")
            parent_id = self.ids[parent]
            self.ids[name] = len(self.joints)
            self.names.append(name)
            self.nodes[self.joints[parent_id]].setdefault("children", []).append(len(self.nodes))
            self.joints.append(len(self.nodes))
            self.nodes.append({"name": name, "translation": translation.tolist()})
            # childGlobal = parentGlobal * T. This construction preserves the
            # original skin matrix even for captured, non-identity bind poses.
            child = inverse[parent_id].copy()
            child[:3, 3] -= translation
            inverse.append(child)
        data = np.asarray(inverse, dtype="<f4").transpose(0, 2, 1).tobytes()
        a = self.data["accessors"][self.skin["inverseBindMatrices"]]
        v = self.data["bufferViews"][a["bufferView"]]
        offset = v.get("byteOffset", 0)
        if (a.get("byteOffset", 0) or "byteStride" in v or offset + v["byteLength"] != len(self.raw)
                or v["byteLength"] != self.inverse.nbytes):
            raise ValueError("Expected inverse binds at the end of the skin buffer")
        if data[:self.inverse.nbytes] != self.raw[offset:]:
            raise ValueError("Original inverse binds changed")
        self.binary = bytes(self.raw[:offset]) + data
        v["byteLength"] = len(data)
        a["count"] = len(inverse)
        self.data["buffers"][self.buffer]["byteLength"] = len(self.binary)

    def save(self, out):
        (out / self.path.name).write_text(json.dumps(self.data, ensure_ascii=False, allow_nan=False, indent=2) + "\n",
                                          encoding="utf-8", newline="\n")
        (out / self.path.with_suffix(".bin").name).write_bytes(self.binary)


def fit_tip(points, weights, origin, previous, spacing, minimum):
    """Sample the cross-section centre along the continuation of a curved lock."""
    direction = origin - previous
    direction /= max(np.linalg.norm(direction), 1e-10)
    relative = points - origin
    keep = (weights >= .5) & (relative @ direction > 0)
    if np.count_nonzero(keep) < 5:
        return None
    p, ids = np.unique(relative[keep], axis=0, return_index=True)
    w = weights[keep][ids] ** 2
    radius = np.linalg.norm(p, axis=1)
    length = np.quantile(radius, .99)
    if length < minimum:
        return None
    # A radial coordinate retains bent tips which turn away from the last
    # joint's axis. Kernel averaging keeps width and UV seams out of the fit.
    distance = np.linspace(0, length, int(np.ceil(2 * length / spacing)) + 1)[1:]
    kernels = np.exp(-.5 * ((distance[:, None] - radius) / (.38 * spacing)) ** 2) * w
    centers = kernels @ p / np.maximum(kernels.sum(axis=1, keepdims=True), 1e-15)
    # Finish on the distal cross section, not at the kernel's inward-biased mean.
    centers[-1] = np.average(p[radius >= length * .92], axis=0, weights=w[radius >= length * .92])
    path = np.vstack((origin, centers + origin))
    arc = np.r_[0., np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))]
    if arc[-1] < minimum:
        return None
    n = max(2, round(arc[-1] / spacing))
    t = np.linspace(0, arc[-1], n + 1)
    path = np.stack([np.interp(t, arc, p) for p in path.T], axis=1)
    if np.min(np.linalg.norm(np.diff(path, axis=0), axis=1)) < .4 * spacing:
        raise ValueError("Ambiguous, folded hair tip. Check source weights.")
    return path


def longitudinal(points, path):
    """Nearest centreline point as a continuous, fractional joint index."""
    spans = np.diff(path, axis=0)
    d = points[:, None, :] - path[:-1]
    u = np.clip((d * spans).sum(axis=2) / (spans * spans).sum(axis=1), 0, 1)
    error = np.linalg.norm(d - u[:, :, None] * spans, axis=2)
    nearest = np.argmin(error, axis=1)
    return nearest + u[np.arange(len(points)), nearest]


def transfer(stream, tips, old_count, sources):
    name, points, joints, weights = stream
    old_j, old_w = joints.copy(), weights.copy()
    largest = np.argmax(old_w, axis=1)
    primary = old_j[np.arange(len(joints)), largest]
    changed = 0
    for joint, (path, slots) in tips.items():
        # Preserve unrelated influences. Keep full four-way transition vertices
        # intact rather than pruning a neighbour to make room for a new joint.
        rows = np.flatnonzero((primary == joint) & (old_w.min(axis=1) == 0))
        if not len(rows):
            continue
        # The last joint is a free tip and is never used for skinning. Start
        # blending half a link before each pivot so the rotating link has leverage.
        s = np.clip(longitudinal(points[rows], path) - .5, 0, len(slots) - 1)
        use = s > 0
        rows, s = rows[use], s[use]
        i = np.floor(s).astype(int)
        mix = (s - i).astype(np.float32)
        active = largest[rows]
        free = np.argmin(old_w[rows], axis=1)
        w = old_w[rows, active]
        joints[rows, active] = slots[i]
        weights[rows, active] = w * (1 - mix)
        joints[rows, free] = slots[np.minimum(i + 1, len(slots) - 1)]
        weights[rows, free] = w - weights[rows, active]
        changed += len(rows)
    # Collapsing each extension onto its source must reconstruct the original
    # palette for every corner. This also verifies the original animation pose.
    mapped = np.r_[np.arange(old_count), sources].astype(int)[joints]
    for k in range(4):
        old_mask = old_j == old_j[:, k, None]
        new_mask = mapped == old_j[:, k, None]
        if not np.allclose((old_w * old_mask).sum(axis=1), (weights * new_mask).sum(axis=1), atol=2e-7, rtol=0):
            raise ValueError(f"Weight conservation failed for {name}")
    if changed:
        print(f"{name}: {changed} reweighted vertex records")


def refine(args):
    path = args.mesh.resolve()
    preset = path.with_suffix(".secondarymotion")
    text = preset.read_text(encoding="utf-8-sig")
    settings = json.loads(text)
    model = Skin(path)
    models = [model, *(Skin(p.resolve()) for p in args.follower)]
    for m in models:
        if args.out.resolve() == m.path.parent:
            raise ValueError("Use a separate output directory")
        if m.names != model.names or m.children != model.children or not np.allclose(m.inverse, model.inverse):
            raise ValueError(f"Follower does not share the original skeleton: {m.path}")
    if not .01 <= args.spacing <= .5:
        raise ValueError("Spacing must be in metres, between 0.01 and 0.5")
    layers = settings.get("hairSurface", {}).get("layers", [])
    streams = list(model.streams({slot for group in layers for slot in group}))
    old_count = len(model.names)
    additions, tips, sources, replacements = [], {}, [], {}
    for entry in settings["chains"]:
        chain = entry["joints"]
        tip = chain[-1]
        if len(chain) < 3 or model.children[tip]:
            continue
        leaf = model.ids[tip]
        prev = model.ids[chain[-2]]
        origin = model.bind[leaf, :3, 3]
        samples = [(p, (w * (j == leaf)).sum(axis=1)) for _, p, j, w in streams]
        path = fit_tip(np.concatenate([p for p, _ in samples]), np.concatenate([w for _, w in samples]),
                       origin, model.bind[prev, :3, 3], args.spacing, args.min_extension)
        if path is None:
            continue
        append = []
        for k, step in enumerate(np.diff(path, axis=0), start=1):
            name = f"{tip}__strand{k:02d}"
            offset = (model.inverse[leaf, :3, :3] @ step).astype(np.float32)
            additions.append((append[-1] if append else tip, name, offset))
            append.append(name)
            sources.append(leaf)
        first = old_count + len(additions) - len(append)
        tips[leaf] = path, np.array([leaf, *range(first, first + len(append) - 1)])
        replacements[tip] = append
        print(f"{tip}: {len(append)} spans, {np.linalg.norm(np.diff(path, axis=0), axis=1).sum():.3f} m")
    if not tips:
        raise ValueError("No weighted leaf extends far enough to subdivide")
    for stream in streams:
        transfer(stream, tips, old_count, sources)
    for m in models:
        m.extend(additions)
    # Keep the preset's formatting and all unrelated parameters intact.
    def replace(match):
        names = json.loads(match[2])
        if not names or names[-1] not in replacements:
            return match[0]
        return match[1] + json.dumps(names + replacements[names[-1]], ensure_ascii=False)
    result = re.sub(r'("joints"\s*:\s*)(\[[^\]]*\])', replace, text)
    for chain in settings["chains"]:
        chain["joints"].extend(replacements.get(chain["joints"][-1], []))
    if json.loads(result) != settings:
        raise ValueError("Unexpected preset formatting")
    args.out.mkdir(parents=True, exist_ok=True)
    for m in models:
        m.save(args.out)
    (args.out / preset.name).write_text(result, encoding="utf-8", newline="\n")
    signature = hashlib.sha256("\n".join(model.names).encode()).hexdigest()
    print(f"{old_count} -> {len(model.names)} joints, {len(tips)} extensions, ordered names SHA256 {signature}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mesh", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--follower", type=Path, action="append", default=[])
    parser.add_argument("--spacing", type=float, default=.08, help="Target spacing in metres")
    parser.add_argument("--min-extension", type=float, default=.14, help="Minimum weighted overhang in metres")
    refine(parser.parse_args())
