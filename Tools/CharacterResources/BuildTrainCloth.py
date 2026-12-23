"""Bake a sparse panel grid for the captured Cinderella train. Requires Python 3.10+ only."""
import argparse
import itertools
import json
import math
from pathlib import Path
import struct


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def bake(path):
    model = read(path)
    buffers = [(path.parent / b["uri"]).read_bytes() for b in model["buffers"]]

    def array(index):
        a = model["accessors"][index]
        view = model["bufferViews"][a["bufferView"]]
        width = {"SCALAR": 1, "VEC3": 3, "VEC4": 4}[a["type"]]
        fmt = struct.Struct("<" + str(width) + {5121: "B", 5123: "H", 5125: "I", 5126: "f"}[a["componentType"]])
        start = view.get("byteOffset", 0) + a.get("byteOffset", 0)
        stride = view.get("byteStride", fmt.size)
        return [fmt.unpack_from(buffers[view["buffer"]], start + i * stride) for i in range(a["count"])]

    node, = [node for node in model["nodes"] if "mesh" in node and "skin" in node]
    mesh = model["meshes"][node["mesh"]]
    skin = model["skins"][node["skin"]]
    primitives = {model["materials"][p["material"]]["name"]: p for p in mesh["primitives"]}
    train, outline = (primitives[k] for k in ("DressTrain", "DressTrainOutline"))
    attrs = train["attributes"]
    if train["attributes"] != outline["attributes"] or not all(
            p.get("extras", {}).get("mikuSourceCorners") and p.get("mode", 4) == 4 for p in (train, outline)):
        raise ValueError("Expected indexed, matching surface and outline with mikuSourceCorners metadata")
    xyz = array(attrs["POSITION"])
    weights = array(attrs["WEIGHTS_0"])
    joints = array(attrs["JOINTS_0"])
    names = [model["nodes"][b]["name"] for b in skin["joints"]]

    def on_skirt(v):
        return any(w > 0 and names[b].startswith("dyn_skirt") for b, w in zip(joints[v], weights[v]))

    surface, lines = ([i for i, in array(p["indices"])] for p in (train, outline))
    if set(surface) != set(lines) or len(surface) % 3 or len(lines) % 3:
        raise ValueError("Outline source mismatch")
    # Hash both emitted corner orders and bind positions. A recapture must be rebaked.
    signature = 2166136261
    for indices in (surface, lines):
        for index in indices:
            for word in (index, *(int(k * 10000) for k in xyz[index])):
                signature = ((signature ^ (word & 0xffffffff)) * 16777619) & 0xffffffff

    # Weld UV seams inside each island but do not bridge overlapping fabric layers.
    parent = list(range(len(xyz)))

    def root(v):
        while v != parent[v]:
            parent[v] = parent[parent[v]]
            v = parent[v]
        return v

    welded = {}
    for v in sorted(set(surface)):
        parent[v] = welded.setdefault(xyz[v], v)
    for i in range(0, len(surface), 3):
        a, b, c = surface[i:i + 3]
        parent[root(a)] = parent[root(b)] = root(c)
    islands = {}
    for v in sorted(set(surface)):
        islands.setdefault(root(v), []).append(v)
    pin = 1.045
    panels = []
    for members in islands.values():
        # Hands, footwear and jewelry also use these slots. Require actual skirt weights.
        if not any(on_skirt(v) for v in members):
            continue
        height = pin - min(xyz[v][1] for v in members)
        if height < .15:
            continue
        strips = max(4, round(height / .095))
        step = height / strips
        previous = None
        rows = []
        midpoints = []
        for r in range(strips + 1):
            y = pin - step * r
            band = [v for v in members if abs(xyz[v][1] - y) < .499 * step]
            if len(band) < 3:
                raise ValueError(f"No control row near y={y}")
            # Track the major horizontal axis of the strip as it twists towards the hem.
            x, z = (sum(xyz[v][k] for v in band) / len(band) for k in (0, 2))
            xx = sum((xyz[v][0] - x)**2 for v in band)
            zz = sum((xyz[v][2] - z)**2 for v in band)
            xz = sum((xyz[v][0] - x) * (xyz[v][2] - z) for v in band)
            angle = .5 * math.atan2(2 * xz, xx - zz)
            u, w = math.cos(angle), math.sin(angle)
            if previous and previous[0] * u + previous[1] * w < 0:
                u, w = -u, -w
            previous = u, w
            side = {v: xyz[v][0] * u + xyz[v][2] * w for v in band}
            left, right = min(side.values()), max(side.values())
            row = [min(band, key=lambda v: abs(side[v] - s) + .2 * abs(xyz[v][1] - y))
                   for s in (left, (left + right) / 2, right)]
            if len(set(row)) != 3:
                raise ValueError("Degenerate proxy grid")
            rows.append(row)

            # Use two more samples across wide panels. Keep the old rails for
            # readers supporting only three columns and for narrow pointed hems
            # where extra columns would fold over or span a different layer.
            pair = []
            for a, b in zip(row, row[1:]):
                halfway = tuple((i + j) * .5 for i, j in zip(xyz[a], xyz[b]))
                choices = (v for v in members if abs(xyz[v][1] - y) < .72 * step
                           and side[a] < xyz[v][0] * u + xyz[v][2] * w < side[b]
                           and min(math.dist(xyz[v], xyz[a]), math.dist(xyz[v], xyz[b])) >= .009)
                v = min(choices, key=lambda v: math.dist(halfway, xyz[v]), default=None)
                if v is not None and math.dist(halfway, xyz[v]) < .040:
                    pair.append(v)
            midpoints.append(pair)
        runs = []
        for _, run in itertools.groupby(enumerate(members), key=lambda pair: pair[1] - pair[0]):
            ids = [v for _, v in run]
            runs.append([ids[0], ids[-1]])
        panel = dict(ranges=runs, rows=rows)
        points = [xyz[v] for row in rows + midpoints for v in row]
        if all(len(pair) == 2 for pair in midpoints) and len(set(points)) == 5 * len(rows):
            panel["midpoints"] = midpoints
        panels.append(panel)
    if len(panels) != 10:
        raise ValueError(f"Unexpected panel count {len(panels)}. Check topology and skin weights.")
    return dict(surface="DressTrain", outline="DressTrainOutline", signature=signature,
                pinHeight=pin, floorHeight=0.0, mask=2, panels=panels)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("gltf", nargs="?", type=Path, default=Path(__file__).resolve().parents[2] /
                        "Projects/HatsuneMiku/Content/Characters/Cinderella/Cinderella-Skeletal.gltf")
    parser.add_argument("--check", action="store_true", help="Verify the saved topology without modifying the preset")
    args = parser.parse_args()
    preset = args.gltf.with_suffix(".secondarymotion")
    train = bake(args.gltf)
    if args.check:
        if read(preset).get("train") != train:
            raise ValueError("Train proxy needs to be rebaked")
    else:
        text = preset.read_text(encoding="utf-8")
        # Preserve artist formatting in the shipped layout. An editor reformat or
        # reordered key must not produce a second top-level "train" property.
        original = read(preset)
        before, mark, _ = text.partition(',\n  "train": ')
        if "train" in original and (not mark or list(original)[-1] != "train"):
            before = json.dumps({k: v for k, v in original.items() if k != "train"}, ensure_ascii=False, indent=2)
            mark = ""
        if not mark:
            before = before.rstrip().removesuffix("}").rstrip()
        fields = ",\n".join('    "' + key + '": ' + json.dumps(val) for key, val in train.items() if key != "panels")
        panels = ",\n".join("      " + json.dumps(panel) for panel in train["panels"])
        result = before + ',\n  "train": {\n' + fields + ',\n    "panels": [\n' + panels + '\n    ]\n  }\n}\n'
        if json.loads(result) != dict(original, train=train):
            raise ValueError("Unexpected preset structure")
        preset.write_text(result, encoding="utf-8", newline="\n")
    grids = [(len(p["rows"]), 5 if "midpoints" in p else 3) for p in train["panels"]]
    nodes = sum(h * w for h, w in grids)
    triangles = sum((h - 1) * (w - 1) * 2 for h, w in grids)
    print(f"{len(grids)} panels, {nodes} nodes, {triangles} triangles")


if __name__ == "__main__":
    main()
