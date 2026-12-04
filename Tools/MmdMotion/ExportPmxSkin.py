"""Restore neutral geometry and SDEF pivots to a same-topology PMX-to-glTF export."""
import argparse
import json
from pathlib import Path

import numpy as np
from pymeshio.pmx import reader


def xyz(vector):
    return (vector.x, vector.y, vector.z)


def dense_attribute(document, directory, index, components):
    accessor = document["accessors"][index]
    view = document["bufferViews"][accessor["bufferView"]]
    data = (directory / document["buffers"][view["buffer"]]["uri"]).read_bytes()
    dtype = np.dtype({5121: "u1", 5123: "<u2", 5126: "<f4"}[accessor["componentType"]])
    offset = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
    return np.ndarray((accessor["count"], components), dtype, data, offset,
                      (view.get("byteStride", components * dtype.itemsize), dtype.itemsize))


def export(model, target, scale):
    if not np.isfinite(scale) or scale <= 0:
        raise ValueError("Scale must be a positive PMX-to-glTF unit conversion")
    document = json.loads(target.read_text("utf8"))
    if len(document["skins"]) != 1:
        raise ValueError("Expected one skin exported from this PMX")
    skin = document["skins"][0]
    pmx_by_name = {bone.name: i for i, bone in enumerate(model.bones)}
    joint_ids = [pmx_by_name[document["nodes"][i]["name"]] for i in skin["joints"]]
    if len(set(joint_ids)) != len(joint_ids):
        raise ValueError("Ambiguous target joint names")
    primitives = [primitive for mesh in document["meshes"] for primitive in mesh["primitives"]]
    shared = primitives[0]["attributes"]
    for primitive in primitives:
        if any(primitive["attributes"][key] != shared[key] for key in ("POSITION", "NORMAL", "JOINTS_0", "WEIGHTS_0")):
            raise ValueError("This conversion requires a common vertex pool in original PMX order")
    joints = dense_attribute(document, target.parent, shared["JOINTS_0"], 4)
    weights = dense_attribute(document, target.parent, shared["WEIGHTS_0"], 4)
    count = len(model.vertices)
    if len(joints) != count or len(weights) != count:
        raise ValueError("PMX and target vertex counts differ")
    unit_axes = np.array([1., 1., -1.])
    positions = (np.array([xyz(v.position) for v in model.vertices]) * (scale * unit_axes)).astype("<f4")
    normals = (np.array([xyz(v.normal) for v in model.vertices]) * unit_axes).astype("<f4")
    radii0, radii1, centers, source_indices = [], [], [], []
    mapped = np.array(joint_ids)[joints]
    for i, vertex in enumerate(model.vertices):
        deform = vertex.deform
        if hasattr(deform, "weight3"):
            group = [(getattr(deform, f"index{j}"), getattr(deform, f"weight{j}")) for j in range(4)]
        elif hasattr(deform, "weight0"):
            group = [(deform.index0, deform.weight0), (deform.index1, 1. - deform.weight0)]
        else:
            group = [(deform.index0, 1.)]
        for slot in range(4):
            joint, weight = group[slot] if slot < len(group) else (0, 0.)
            if abs(float(weights[i, slot]) - weight) > 1e-5 or (weight > 0 and mapped[i, slot] != joint):
                raise ValueError(f"Vertex {i} has different PMX influences or ordering")
        if hasattr(deform, "sdef_c"):
            source_indices.append(i)
            centers.append([*(xyz(deform.sdef_c) * (scale * unit_axes)), 1.])
            radii0.append(xyz(deform.sdef_r0) * (scale * unit_axes))
            radii1.append(xyz(deform.sdef_r1) * (scale * unit_axes))
    # GLTF matrix accessors store column-major data. The neutral PMX bone axes are identity.
    inverses = np.tile(np.eye(4, dtype="<f4"), (len(joint_ids), 1, 1))
    inverses[:, 3, :3] = -np.array([xyz(model.bones[j].position) for j in joint_ids]) * (scale * unit_axes)

    uri = target.stem + "-Geometry.bin"
    buffers, views, accessors = document["buffers"], document["bufferViews"], document["accessors"]
    buffer_index = next((i for i, entry in enumerate(buffers) if entry.get("uri") == uri), len(buffers))
    if buffer_index == len(buffers):
        buffers.append({"uri": uri})
    payload = bytearray()

    def write_view(values, index=None):
        if index is None:
            index = len(views)
            views.append({})
        payload.extend(bytes(-len(payload) % 4))
        views[index] = {"buffer": buffer_index, "byteOffset": len(payload), "byteLength": values.nbytes}
        payload.extend(values.tobytes())
        return index

    for index, values in ((shared["POSITION"], positions), (shared["NORMAL"], normals), (skin["inverseBindMatrices"], inverses)):
        accessor = accessors[index]
        view = accessor["bufferView"]
        if sum(other.get("bufferView") == view for other in accessors) != 1:
            raise ValueError("Expected a dedicated buffer view for each neutral geometry attribute")
        write_view(values, view)
        accessor.pop("byteOffset", None)
        if index == shared["POSITION"]:
            accessor.update(min=positions.min(axis=0).tolist(), max=positions.max(axis=0).tolist())
    if source_indices:
        index_view = None
        for name, values, kind in (("_MIKU_SDEF_C", centers, "VEC4"), ("_MIKU_SDEF_R0", radii0, "VEC3"),
                                   ("_MIKU_SDEF_R1", radii1, "VEC3")):
            attribute = shared.get(name, len(accessors))
            if attribute == len(accessors):
                accessors.append({})
            old = accessors[attribute].get("sparse", {})
            if index_view is None:
                index_view = write_view(np.asarray(source_indices, dtype="<u4"), old.get("indices", {}).get("bufferView"))
            values_view = write_view(np.asarray(values, dtype="<f4"), old.get("values", {}).get("bufferView"))
            accessors[attribute] = {"componentType": 5126, "type": kind, "count": count,
                                    "sparse": {"count": len(source_indices), "indices": {"bufferView": index_view, "componentType": 5125},
                                               "values": {"bufferView": values_view}}}
            for primitive in primitives:
                primitive["attributes"][name] = attribute
    buffers[buffer_index]["byteLength"] = len(payload)
    target.with_name(uri).write_bytes(payload)
    target.write_text(json.dumps(document, ensure_ascii=False, indent=2) + "\n", "utf8")
    print(f"Exported {count} neutral vertices, {len(source_indices)} SDEF vertices and {len(joint_ids)} inverse binds")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--model", required=True, type=Path)
    parser.add_argument("--target", required=True, type=Path)
    parser.add_argument("--scale", required=True, type=float)
    args = parser.parse_args()
    with args.model.open("rb") as stream:
        export(reader.read(stream), args.target, args.scale)
