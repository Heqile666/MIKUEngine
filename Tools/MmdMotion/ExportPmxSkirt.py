"""Extract a PMX skirt rig into an existing .secondarymotion asset. Requires pymeshio."""
import argparse
import json
import math
from pathlib import Path
import re

from pymeshio.pmx import reader


def require(condition, message):
    if not condition:
        raise ValueError(message)


def xyz(value):
    vector = (value.x, value.y, value.z)
    require(all(map(math.isfinite, vector)), "Non-finite PMX vector")
    return vector


def relative(position, bone, scale):
    # PMX uses a left-handed system. Match ExportPmxSkin's metres and Z reflection.
    return [round((a - b) * unit, 8) for a, b, unit in zip(position, xyz(bone.position), (scale, scale, -scale))]


def capsule(body, bone, scale):
    require(body.mode == 0 and body.shape_type == 2, "Expected a bone-bound capsule")
    x, y, z = xyz(body.shape_rotation)
    sx, sy, sz = map(math.sin, (x, y, z))
    cx, cy, cz = map(math.cos, (x, y, z))
    # The cylinder axis is local Y, rotated by PMX yaw/pitch/roll before reflection.
    axis = (-cy * sz + sy * sx * cz, cx * cz, sy * sz + cy * sx * cz)
    radius, length, _ = xyz(body.shape_size)
    require(radius > 0 and length > 0, "Invalid capsule dimensions")

    def end(distance):
        p = [v + distance * d for v, d in zip(xyz(body.shape_position), axis)]
        return relative(p, bone, scale)

    return {"a": bone.name, "b": bone.name, "offsetA": end(-length / 2), "offsetB": end(length / 2),
            "radius": round(radius * scale, 8), "mask": 4, "pmxSkirtBody": body.name}


def extract(model, skeleton, scale):
    require(math.isfinite(scale) and scale > 0, "Invalid PMX scale")
    target = {b["name"]: b for b in skeleton["bones"]}
    require(len(target) == len(skeleton["bones"]), "Ambiguous target bone names")
    names = {b.name: i for i, b in enumerate(model.bones)}
    require(len(names) == len(model.bones), "Ambiguous PMX bone names")

    def verify(index):
        require(0 <= index < len(model.bones), "Invalid PMX bone index")
        bone = model.bones[index]
        require(bone.name in target and 0 <= bone.parent_index < len(model.bones), f"Unbound bone {bone.name}")
        parent = model.bones[bone.parent_index]
        expected = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, *relative(xyz(bone.position), parent, scale), 1]
        exported = target[bone.name]
        require(exported["parent"] == parent.name and math.dist(exported["localBind"], expected) < .00001,
                f"Check hierarchy, PMX scale and handedness at {bone.name}")
        return bone

    grid = {}
    for index, bone in enumerate(model.bones):
        match = re.fullmatch(r"スカート_(\d+)_(\d+)", bone.name)
        if match:
            grid[tuple(map(int, match.groups()))] = verify(index)
    require(grid, "No スカート_row_column bones in this model")
    rows, columns = max(r for r, _ in grid) + 1, max(c for _, c in grid) + 1
    require(rows >= 3 and columns >= 3 and len(grid) == rows * columns, "Incomplete skirt grid")
    coords = {names[b.name]: key for key, b in grid.items()}
    for (r, c), bone in grid.items():
        if r:
            prev = grid[r - 1, c]
            require(bone.parent_index == names[prev.name] and prev.tail_index == names[bone.name],
                    f"Missing vertical segment at {bone.name}")

    bodies, masses, colliders = {}, {}, []
    collision_bones = {"下半身", "左足", "右足", "左ひざ", "右ひざ"}
    for index, body in enumerate(model.rigidbodies):
        require(-1 <= body.bone_index < len(model.bones), f"Invalid rigid body index at {body.name}")
        if body.bone_index in coords:
            key = coords[body.bone_index]
            require(key[0] < rows - 1 and key not in masses and body.mode != 0, f"Invalid skirt body {body.name}")
            require(math.isfinite(body.param.mass) and body.param.mass > 0, "Invalid skirt mass")
            bodies[index] = key
            masses[key] = body.param.mass
        elif body.bone_index >= 0 and model.bones[body.bone_index].name in collision_bones:
            colliders.append(capsule(body, verify(body.bone_index), scale))
    require(len(bodies) == (rows - 1) * columns, "Missing skirt rigid bodies")
    require({v["a"] for v in colliders} == collision_bones, "Missing hip or leg colliders")

    vertical, lateral = {}, [set() for _ in range(rows - 1)]
    for joint in model.joints:
        a, b = joint.rigidbody_index_a, joint.rigidbody_index_b
        if a not in bodies and b not in bodies:
            continue
        require(joint.joint_type == 0 and 0 <= a < len(model.rigidbodies) and
                0 <= b < len(model.rigidbodies) and a != b, f"Invalid PMX skirt joint {joint.name}")
        if a in bodies and (b not in bodies or bodies[a][0] > bodies[b][0]):
            a, b = b, a
        r, c = bodies[b]
        if a in bodies and bodies[a][0] == r:
            other = bodies[a][1]
            if (other + 1) % columns == c:
                c = other
            else:
                require((c + 1) % columns == other, f"Non-adjacent seam {joint.name}")
            require(c not in lateral[r], f"Repeated seam {joint.name}")
            lateral[r].add(c)
        else:
            require((r == 0 and model.rigidbodies[a].bone_index == grid[r, c].parent_index)
                    or (r > 0 and bodies.get(a) == (r - 1, c)), f"Disconnected joint {joint.name}")
            require((r, c) not in vertical, f"Repeated vertical joint {joint.name}")
            # Approximate the symmetric PMX X/Z limits by a swing cone. Preserve imported twist.
            lo, hi = xyz(joint.rotation_limit_min), xyz(joint.rotation_limit_max)
            vertical[r, c] = min(-lo[0], -lo[2], hi[0], hi[2])
            require(0 < vertical[r, c] <= math.pi / 2, "Invalid swing limit")
    require(len(vertical) == len(bodies), "Missing PMX vertical joints")

    def uniform(data):
        result = []
        for r in range(rows - 1):
            values = [data[r, c] for c in range(columns)]
            require(max(values) - min(values) < 1e-5, f"Non-uniform PMX parameters on row {r}")
            result.append(round(values[0], 8))
        return result

    net = {"mask": 4, "mass": uniform(masses), "swing": uniform(vertical),
           "rows": [[grid[r, c].name for c in range(columns)] for r in range(rows)],
           # Each column in links[r] connects its dynamic end to the next column, modulo width.
           # No automatic seam closure, so actual PMX slits stay open.
           "links": [sorted(links) for links in lateral]}
    return net, colliders


def format_preset(value, level=0):
    pad = "  " * level
    if isinstance(value, dict) and any(isinstance(v, dict) or
            (isinstance(v, list) and v and isinstance(v[0], (list, dict))) for v in value.values()):
        items = [json.dumps(k, ensure_ascii=False) + ": " + format_preset(v, level + 1) for k, v in value.items()]
        left, right = "{", "}"
    elif isinstance(value, list) and value and isinstance(value[0], (list, dict)):
        items = [format_preset(v, level + 1) for v in value]
        left, right = "[", "]"
    else:
        return json.dumps(value, ensure_ascii=False, allow_nan=False)
    return left + "\n" + ",\n".join(pad + "  " + item for item in items) + "\n" + pad + right


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--model", required=True, type=Path)
    parser.add_argument("--content", required=True, type=Path)
    parser.add_argument("--preset", required=True, type=Path, help="Path relative to Content")
    parser.add_argument("--scale", required=True, type=float)
    parser.add_argument("--check", action="store_true", help="Only verify that the existing preset matches")
    args = parser.parse_args()
    content = args.content.resolve()
    path = (content / args.preset).resolve()
    require(content in path.parents and path.suffix == ".secondarymotion", "Invalid preset key")
    preset = json.loads(path.read_text("utf8"))
    skeleton = (content / preset["skeleton"]).resolve()
    require(content in skeleton.parents and skeleton.suffix == ".skeleton" and preset["version"] == 1,
            "Invalid preset skeleton or version")
    with args.model.open("rb") as stream:
        net, colliders = extract(reader.read(stream), json.loads(skeleton.read_text("utf8")), args.scale)
    if "weight" in preset.get("skirt", {}):
        net["weight"] = preset["skirt"]["weight"]
    other = [c for c in preset.get("colliders", []) if "pmxSkirtBody" not in c]
    require(not any(c.get("mask", 1) & 4 for c in other) and
            not any(c.get("mask", 1) & 4 for c in preset.get("chains", [])), "Collision mask 4 already used")
    if args.check:
        require(net == preset.get("skirt") and other + colliders == preset["colliders"], "Stale skirt preset")
    else:
        preset.update(skirt=net, colliders=other + colliders)
        path.write_bytes((format_preset(preset) + "\n").encode("utf8"))
    columns = len(net["rows"][0])
    count = len(net["links"]) * columns
    lateral = sum(map(len, net["links"]))
    print(f"{columns} columns, {count} bodies, {count + lateral} joints "
          f"({count} vertical, {lateral} horizontal), {count - lateral} open seams, {len(colliders)} capsules")


if __name__ == "__main__":
    main()
