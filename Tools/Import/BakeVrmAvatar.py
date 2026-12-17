"""Bake a binary VRM 0.x or 1.0 humanoid into a standalone static glTF 2.0 model.

Usage: python Tools/Import/BakeVrmAvatar.py source.vrm Character.glb
Requires NumPy. The output keeps the authored glTF materials and embedded textures.
"""

import argparse
import copy
import json
import struct
from pathlib import Path

import numpy as np


DTYPES = {5120: "i1", 5121: "u1", 5122: "<i2", 5123: "<u2", 5125: "<u4", 5126: "<f4"}
WIDTHS = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


class Source:
    def __init__(self, path):
        data = path.read_bytes()
        magic, version, length = struct.unpack_from("<4sII", data)
        if (magic, version, length) != (b"glTF", 2, len(data)):
            raise ValueError("Expected binary glTF 2.0")
        json_size, json_tag = struct.unpack_from("<I4s", data, 12)
        bin_size, bin_tag = struct.unpack_from("<I4s", data, 20 + json_size)
        if (json_tag, bin_tag) != (b"JSON", b"BIN\0"):
            raise ValueError("Expected JSON and embedded BIN chunks")
        self.doc = json.loads(data[20:20 + json_size])
        self.bin = memoryview(data)[28 + json_size:28 + json_size + bin_size]

    def view(self, index):
        view = self.doc["bufferViews"][index]
        if view["buffer"] != 0:
            raise ValueError("Expected embedded resources")
        start = view.get("byteOffset", 0)
        return self.bin[start:start + view["byteLength"]]

    def elements(self, field, count, dtype, width):
        index = field["bufferView"]
        stride = self.doc["bufferViews"][index].get("byteStride", width * dtype.itemsize)
        return np.ndarray((count, width), dtype, self.view(index), field.get("byteOffset", 0),
                          strides=(stride, dtype.itemsize))

    def accessor(self, index):
        a = self.doc["accessors"][index]
        dtype, width = np.dtype(DTYPES[a["componentType"]]), WIDTHS[a["type"]]
        data = (self.elements(a, a["count"], dtype, width) if "bufferView" in a
                else np.zeros((a["count"], width), dtype))
        if "sparse" in a:
            s = a["sparse"]
            indices = s["indices"]
            rows = self.elements(indices, s["count"], np.dtype(DTYPES[indices["componentType"]]), 1)
            data = data.copy()
            data[rows[:, 0]] = self.elements(s["values"], s["count"], dtype, width)
        if a.get("normalized"):
            return np.maximum(data.astype(float) / np.iinfo(dtype).max, -1)
        return data


def local_matrix(node):
    if "matrix" in node:
        return np.array(node["matrix"]).reshape(4, 4).T
    x, y, z, w = node.get("rotation", [0, 0, 0, 1])
    matrix = np.eye(4)
    matrix[:3, :3] = np.array([
        [1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)],
        [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)],
        [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)],
    ]) @ np.diag(node.get("scale", [1, 1, 1]))
    matrix[:3, 3] = node.get("translation", [0, 0, 0])
    return matrix


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)


def align_direction(start, end):
    a, b = unit(start), unit(end)
    axis, cosine = np.cross(a, b), np.clip(a @ b, -1, 1)
    if cosine < -0.999999:
        axis = unit(np.cross(a, np.eye(3)[np.argmin(abs(a))]))
        return 2 * np.outer(axis, axis) - np.eye(3)
    x, y, z = axis
    skew = np.array([[0, -z, y], [z, 0, -x], [-y, x, 0]])
    return np.eye(3) + skew + skew @ skew / (1 + cosine)


def pose_humanoid(doc):
    extension = doc["extensions"]
    if "VRMC_vrm" in extension:
        vrm = extension["VRMC_vrm"]
        bones = {name: entry["node"] for name, entry in vrm["humanoid"]["humanBones"].items()}
    else:
        vrm = extension["VRM"]
        bones = {entry["bone"]: entry["node"] for entry in vrm["humanoid"]["humanBones"]}

    nodes = doc["nodes"]
    roots = doc["scenes"][doc.get("scene", 0)]["nodes"]
    local = list(map(local_matrix, nodes))
    order = []

    def traverse(i, parent):
        order.append((i, parent))
        for child in nodes[i].get("children", []):
            traverse(child, i)

    for root in roots:
        traverse(root, None)
    rest = {}
    for i, parent in order:
        rest[i] = local[i] if parent is None else rest[parent] @ local[i]

    left = rest[bones["leftUpperArm"]][:3, 3] - rest[bones["rightUpperArm"]][:3, 3]
    left[1] = 0
    left = unit(left)
    up = np.array([0, 1, 0])
    basis = np.stack([left, up, np.cross(left, up)])
    targets = {}
    for side, sign in (("left", 1), ("right", -1)):
        upper, lower, hand = (bones[side + name] for name in ("UpperArm", "LowerArm", "Hand"))
        targets[upper] = (lower, [0.37*sign, -0.93, -0.05*sign])
        targets[lower] = (hand, [0.12*sign, -0.93, 0.27+0.07*sign])
    posed = {}
    for i, parent in order:
        world = local[i].copy() if parent is None else posed[parent] @ local[i]
        if i in targets:
            child, target = targets[i]
            offset = np.linalg.solve(rest[i], rest[child][:, 3])[:3]
            rotate = align_direction(world[:3, :3] @ offset, basis.T @ target)
            world[:3, :3] = rotate @ world[:3, :3]
        posed[i] = world
    return vrm["meta"], posed, basis


def geometry(src, prim, node, mesh, world, palette, basis):
    attrs = prim["attributes"]
    pos = src.accessor(attrs["POSITION"]).astype(float)
    normal = src.accessor(attrs["NORMAL"]).astype(float) if "NORMAL" in attrs else None
    for weight, target in zip(node.get("weights", mesh.get("weights", [])), prim.get("targets", [])):
        if weight:
            if "POSITION" in target:
                pos += weight * src.accessor(target["POSITION"])
            if normal is not None and "NORMAL" in target:
                normal += weight * src.accessor(target["NORMAL"])
    matrix = np.broadcast_to(world, (len(pos), 4, 4))
    if palette is not None and "JOINTS_0" in attrs:
        matrix = np.zeros_like(matrix)
        totals = np.zeros(len(pos))
        for semantic in sorted(name for name in attrs if name.startswith("JOINTS_")):
            joints = src.accessor(attrs[semantic])
            weights = src.accessor(attrs[semantic.replace("JOINTS", "WEIGHTS")])
            for column in range(weights.shape[1]):
                w = weights[:, column]
                matrix += palette[joints[:, column]] * w[:, None, None]
                totals += w
        matrix /= np.maximum(totals, 1e-12)[:, None, None]
        matrix[totals <= 1e-12] = world
    p = np.einsum("nij,nj->ni", matrix[:, :3, :3], pos) + matrix[:, :3, 3]
    out = {"POSITION": p @ basis.T}
    if normal is not None:
        inv = np.linalg.pinv(matrix[:, :3, :3])
        out["NORMAL"] = unit(np.einsum("nji,nj->ni", inv, normal) @ basis.T)
    if "TANGENT" in attrs:
        tangents = src.accessor(attrs["TANGENT"]).astype(float)
        tangents[:, :3] = unit(np.einsum("nij,nj->ni", matrix[:, :3, :3], tangents[:, :3]) @ basis.T)
        tangents[:, 3] *= np.sign(np.linalg.det(matrix[:, :3, :3]))
        out["TANGENT"] = tangents
    for name, index in attrs.items():
        if name.startswith(("TEXCOORD_", "COLOR_")):
            out[name] = src.accessor(index)
    return out


class Output:
    def __init__(self):
        self.bin = bytearray()
        self.doc = {"asset": {"version": "2.0", "generator": "MIKUEngine BakeVrmAvatar"},
                    "scene": 0, "scenes": [{"nodes": []}], "nodes": [], "meshes": [],
                    "accessors": [], "bufferViews": []}

    def view(self, data, target=None):
        self.bin.extend(b"\0" * (-len(self.bin) % 4))
        value = {"buffer": 0, "byteOffset": len(self.bin), "byteLength": len(data)}
        if target is not None:
            value["target"] = target
        self.bin.extend(data)
        self.doc["bufferViews"].append(value)
        return len(self.doc["bufferViews"]) - 1

    def attribute(self, values, index=False, position=False):
        component = (5123 if values.max() <= 65535 else 5125) if index else 5126
        values = np.ascontiguousarray(values, dtype=DTYPES[component])
        width = values.shape[1]
        value = {"bufferView": self.view(values.tobytes(), 34963 if index else 34962),
                 "componentType": component, "count": len(values),
                 "type": "SCALAR" if width == 1 else f"VEC{width}"}
        if position:
            value.update(min=values.min(axis=0).tolist(), max=values.max(axis=0).tolist())
        self.doc["accessors"].append(value)
        return len(self.doc["accessors"]) - 1

    def save(self, path):
        self.doc["buffers"] = [{"byteLength": len(self.bin)}]
        h = json.dumps(self.doc, ensure_ascii=False, separators=(",", ":")).encode()
        h += b" " * (-len(h) % 4)
        self.bin.extend(b"\0" * (-len(self.bin) % 4))
        path.parent.mkdir(parents=True, exist_ok=True)
        temp = path.with_suffix(".tmp")
        with temp.open("wb") as f:
            f.write(struct.pack("<4sIIII", b"glTF", 2, 28 + len(h) + len(self.bin), len(h), 0x4e4f534a))
            f.write(h)
            f.write(struct.pack("<I4s", len(self.bin), b"BIN\0"))
            f.write(self.bin)
        temp.replace(path)


def copy_materials(src, out):
    materials = copy.deepcopy(src.doc.get("materials", []))
    if not materials:
        return
    texture_ids, image_ids, extensions = {}, {}, set()
    out.doc["materials"] = materials
    if "samplers" in src.doc:
        out.doc["samplers"] = src.doc["samplers"]

    def copy_texture(index):
        if index not in texture_ids:
            texture = src.doc["textures"][index].copy()
            image_index = texture["source"]
            if image_index not in image_ids:
                image = src.doc["images"][image_index].copy()
                image["bufferView"] = out.view(src.view(image["bufferView"]))
                images = out.doc.setdefault("images", [])
                image_ids[image_index] = len(images)
                images.append(image)
            texture["source"] = image_ids[image_index]
            textures = out.doc.setdefault("textures", [])
            texture_ids[index] = len(textures)
            textures.append(texture)
        return texture_ids[index]

    def rewrite(node):
        for key, value in node.items():
            if key == "extensions":
                extensions.update(value)
            if key.endswith("Texture") and isinstance(value, dict):
                value["index"] = copy_texture(value["index"])
            if isinstance(value, dict):
                rewrite(value)

    for material in materials:
        if "extensions" in material:
            material["extensions"] = {n: v for n, v in material["extensions"].items() if n == "KHR_materials_unlit"}
            if not material["extensions"]:
                del material["extensions"]
        rewrite(material)
    if extensions:
        out.doc["extensionsUsed"] = sorted(extensions)


def bake(source, destination):
    src, out = Source(source), Output()
    doc = src.doc
    meta, posed, basis = pose_humanoid(doc)
    credit = meta.get("copyrightInformation") or meta.get("author") or ", ".join(meta.get("authors", []))
    if credit:
        out.doc["asset"]["copyright"] = credit
    # Keep the author's terms attached to the static adaptation. Thumbnail indices
    # reference discarded VRM image entries and carry no permissions.
    out.doc["asset"]["extras"] = {
        "licenseSettings": {k: v for k, v in meta.items() if k not in ("thumbnailImage", "texture")},
        "modificationNotice": "Geometry baked in a relaxed pose; distributed under the source model terms.",
    }
    copy_materials(src, out)
    groups = []
    low, high = np.full(3, np.inf), np.full(3, -np.inf)
    for i, world in posed.items():
        node = doc["nodes"][i]
        if "mesh" not in node:
            continue
        mesh = doc["meshes"][node["mesh"]]
        palette = None
        if "skin" in node:
            skin = doc["skins"][node["skin"]]
            palette = np.stack([posed[j] for j in skin["joints"]])
            if "inverseBindMatrices" in skin:
                inverse = src.accessor(skin["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1)
                palette = palette @ inverse
        cache, primitives = {}, []
        for prim in mesh["primitives"]:
            key = (tuple(sorted(prim["attributes"].items())), json.dumps(prim.get("targets", []), sort_keys=True))
            if key not in cache:
                result = geometry(src, prim, node, mesh, world, palette, basis)
                cache[key] = result
                low = np.minimum(low, result["POSITION"].min(axis=0))
                high = np.maximum(high, result["POSITION"].max(axis=0))
            primitives.append((key, prim))
        groups.append((mesh.get("name", node.get("name", "Mesh")), cache, primitives))
    if not groups:
        raise ValueError("No mesh in the default VRM scene")
    origin = (low + high) / 2
    origin[1] = low[1]
    for name, cache, primitives in groups:
        for key, fields in cache.items():
            fields["POSITION"] -= origin
            cache[key] = {k: out.attribute(v, position=(k == "POSITION")) for k, v in fields.items()}
        baked = []
        for key, prim in primitives:
            new = {k: prim[k] for k in ("material", "mode") if k in prim}
            new["attributes"] = cache[key]
            if "indices" in prim:
                new["indices"] = out.attribute(src.accessor(prim["indices"]), index=True)
            baked.append(new)
        out.doc["scenes"][0]["nodes"].append(len(out.doc["nodes"]))
        out.doc["nodes"].append({"name": name, "mesh": len(out.doc["meshes"])})
        out.doc["meshes"].append({"name": name, "primitives": baked})
    out.save(destination)
    print(f"{destination}: {len(groups)} meshes, {len(out.doc.get('materials', []))} materials, "
          f"size X/Y/Z {np.round(high - low, 3).tolist()} m, {destination.stat().st_size:,} bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    bake(args.source, args.output)
