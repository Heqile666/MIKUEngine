"""Retarget the captured portraits without discarding their material attributes or render sections."""
import argparse
import json
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree
from scipy.spatial.transform import Rotation


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def write(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2, allow_nan=False) + "\n",
                    encoding="utf-8", newline="\n")


class Mesh:
    def __init__(self, path):
        self.path = path
        self.data = read(path)
        self.buffers = [(path.parent / b["uri"]).read_bytes() for b in self.data["buffers"]]
        self.sections = [p for mesh in self.data["meshes"] for p in mesh["primitives"]]

    def array(self, index):
        a = self.data["accessors"][index]
        view = self.data["bufferViews"][a["bufferView"]]
        width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
        dtype = np.dtype({5126: "<f4", 5121: "u1", 5123: "<u2", 5125: "<u4"}[a["componentType"]])
        offset = view.get("byteOffset", 0) + a.get("byteOffset", 0)
        stride = view.get("byteStride", width * dtype.itemsize)
        values = np.ndarray((a["count"], width), dtype, self.buffers[view["buffer"]], offset, (stride, dtype.itemsize))
        return values.astype(float) / np.iinfo(dtype).max if a.get("normalized") else values

    def values(self, section, key):
        return self.array(section["attributes"][key])

    def indices(self, section):
        return self.array(section["indices"]).ravel()

    def name(self, section):
        return self.data["materials"][section["material"]]["name"]


def rigid(p, q, w, prior=None):
    """Weighted orthogonal fit. Regularize twist on tiny, nearly collinear bone segments."""
    w = w / np.sum(w)
    a, b = w @ p, w @ q
    covariance = ((q - b) * w[:, None]).T @ (p - a)
    if prior is not None:
        covariance += prior[:3, :3] * 1e-6
    u, _, v = np.linalg.svd(covariance)
    u[:, -1] *= np.linalg.det(u @ v)
    out = np.eye(4)
    out[:3, :3] = u @ v
    out[:3, 3] = b - out[:3, :3] @ a
    return out


def transform(matrix, points):
    return points @ matrix[:3, :3].T + matrix[:3, 3]


def correspond(model, captures, names):
    """Match split vertices by triangle corner. Use the head transform to disambiguate mirrored UVs."""
    by_size = {}
    for src in model.sections:
        count = len(model.indices(src))
        if count in by_size:
            raise ValueError("Expected unique index counts in the default costume")
        by_size[count] = src
    pairs = {}
    reordered = []
    for mesh in captures:
        seen = set()
        for dst in mesh.sections:
            position = dst["attributes"]["POSITION"]
            if position in seen:  # outlines and transmission reuse the same skin
                continue
            seen.add(position)
            key = mesh.name(dst)
            dst_idx = mesh.indices(dst)
            src = by_size.get(len(dst_idx))
            if src is None:
                continue
            src_idx = model.indices(src)
            u, v = model.values(src, "TEXCOORD_0"), mesh.values(dst, "TEXCOORD_0")
            if not np.allclose(u[src_idx], v[dst_idx], atol=1e-5):
                if key not in {"Face", "FaceDetails", "Iris", "EyeHighlights", "EyeShadow"}:
                    raise ValueError(f"Unexpected UV correspondence on {key}")
                reordered.append((mesh, dst, src))
                continue
            remap = np.full(len(v), -1, dtype=int)
            remap[dst_idx] = src_idx
            if (remap < 0).any():
                raise ValueError(f"Unreferenced portrait vertex on {key}")
            pairs[key] = samples(model, src, mesh, dst, remap)
    if reordered:
        p, q, joints, weights = (np.concatenate(x) for x in zip(*pairs.values()))
        w = (weights * (joints == names.index("head"))).sum(axis=1)
        head = rigid(p, q, w ** 2)
        for mesh, dst, src in reordered:
            p, q = transform(head, model.values(src, "POSITION")), mesh.values(dst, "POSITION")
            u, v = model.values(src, "TEXCOORD_0"), mesh.values(dst, "TEXCOORD_0")
            # First require the exact exported UV, then choose the nearest same-side vertex.
            candidates = cKDTree(u).query_ball_point(v, 1e-5)
            if any(not row for row in candidates):
                raise ValueError(f"Unmatched UV on {mesh.name(dst)}")
            remap = [min(row, key=lambda i: np.linalg.norm(p[i] - point)) for row, point in zip(candidates, q)]
            pairs[mesh.name(dst)] = samples(model, src, mesh, dst, remap)
    return pairs


def samples(model, src, mesh, dst, remap):
    weights = model.values(src, "WEIGHTS_0")[remap].astype(float)
    return (model.values(src, "POSITION")[remap].astype(float), mesh.values(dst, "POSITION").astype(float),
            model.values(src, "JOINTS_0")[remap], weights / weights.sum(axis=1, keepdims=True))


def fit_pose(pairs, parents):
    p, q, joints, weights = (np.concatenate(x) for x in zip(*pairs.values()))
    matrices = np.repeat(np.eye(4)[None], len(parents), axis=0)
    groups = []
    for j, parent in enumerate(parents):
        rows, col = np.nonzero((joints == j) & (weights > 0))
        w = weights[rows, col]
        if w.sum() < 1:
            matrices[j] = matrices[parent]
            continue
        matrices[j] = rigid(p[rows], q[rows], w ** 2, matrices[parent])
        groups.append((j, rows, w[:, None]))
    # Minimize the *blended* deformation error, not the distance to each bone separately.
    error = q.copy()
    for col in range(4):
        m = matrices[joints[:, col]]
        error -= weights[:, col:col+1] * (np.einsum("nij,nj->ni", m[:, :3, :3], p) + m[:, :3, 3])
    for _ in range(8):
        for j, rows, w in groups:
            old = transform(matrices[j], p[rows])
            matrices[j] = rigid(p[rows], old + error[rows] / w, w[:, 0] ** 2, matrices[j])
            error[rows] -= w * (transform(matrices[j], p[rows]) - old)
    active = {j for j, _, _ in groups}
    for j, parent in enumerate(parents):
        if j not in active and parent != -1:
            matrices[j] = matrices[parent]
    print(f"  {len(groups)} fitted joints, {len(p)} matched vertices, "
          f"median before residual correction {np.median(np.linalg.norm(error, axis=1))*1000:.3f} mm")
    return matrices


def capture_clip(skeleton, bones, parents, matrices):
    bind, posed = {}, {-1: np.eye(4)}
    bind[-1] = np.eye(4)
    tracks = []
    for j, bone in enumerate(bones):
        local = np.array(bone["localBind"]).reshape(4, 4).T
        bind[j] = bind[parents[j]] @ local
        posed[j] = matrices[j] @ bind[j]
        delta = np.linalg.solve(posed[parents[j]] @ local, posed[j])
        if np.allclose(delta, np.eye(4), atol=1e-7):
            continue
        rotation = Rotation.from_matrix(delta[:3, :3]).as_quat()
        key = {"time": 0, "rotation": rotation.tolist(), "translation": delta[:3, 3].tolist()}
        tracks.append({"bone": bone["name"], "keys": [key]})
    return {"version": 2, "duration": 1, "sampleRate": 30, "constraintsBaked": True,
            "skeleton": skeleton, "tracks": tracks}


def showcase_pose(clip, bones, parents, model, frame):
    """Sample a rigid showcase pose at the time matched to the captured triangles."""
    tracks = {t["bone"]: t["keys"] for t in clip["tracks"]}
    time = frame / clip["sampleRate"]
    world = {-1: np.eye(4)}
    inverse = model.array(model.data["skins"][0]["inverseBindMatrices"])
    matrices = []
    for i, bone in enumerate(bones):
        local = np.array(bone["localBind"]).reshape(4, 4).T
        pose = np.eye(4)
        keys = tracks.get(bone["name"])
        if keys:
            end = next((j for j, k in enumerate(keys) if k["time"] >= time), len(keys) - 1)
            a, b = keys[max(0, end - 1)], keys[end]
            t = 0 if a is b else min(1, (time - a["time"]) / (b["time"] - a["time"]))
            pose[:3, 3] = (1 - t) * np.array(a["translation"]) + t * np.array(b["translation"])
            q = (1 - t) * np.array(a["rotation"]) + t * np.array(b["rotation"])
            pose[:3, :3] = Rotation.from_quat(q).as_matrix()
        world[i] = world[parents[i]] @ local @ pose
        matrices.append(world[i] @ inverse[i].reshape(4, 4).T)
    return np.array(matrices)


def sword_samples(model, src, mesh, key, names):
    dst, = [s for s in mesh.sections if mesh.name(s) == key]
    indices = model.indices(src)
    if key == "Chains":
        # The capture stores the stowed sword0 chain separately as ParkedChains.
        reserve = np.array([n.startswith("sword0_") for n in names])
        parked = np.all(reserve[model.values(src, "JOINTS_0")] | (model.values(src, "WEIGHTS_0") == 0), axis=1)
        triangles = indices.reshape(-1, 3)
        if np.any(parked[triangles].any(axis=1) != parked[triangles].all(axis=1)):
            raise ValueError("Mixed active and reserve chain triangle")
        indices = indices[~parked[indices]]
    corners = mesh.indices(dst)
    remap = np.full(len(mesh.values(dst, "POSITION")), -1, dtype=int)
    remap[corners] = indices
    if (remap < 0).any() or not np.array_equal(remap[corners], indices):
        raise ValueError(f"Invalid sword topology on {key}")
    for uv in ("TEXCOORD_0", "TEXCOORD_1", "TEXCOORD_2"):
        if not np.array_equal(model.values(src, uv)[remap], mesh.values(dst, uv)):
            raise ValueError(f"Sword UV mismatch on {key}: {uv}")
    return samples(model, src, mesh, dst, remap)


def select_sections(mesh, part):
    # Split the weapons with their outlines so either rig can be hidden when
    # previewing a clip that does not use the showcase weapons.
    parts = {"FloatingProps": "Swords", "Chains": "Swords", "HandProps": "HandSword"}
    sections = [s for s in mesh.sections if parts.get(mesh.name(s).removesuffix("Outline"), "") == part]
    target, = mesh.data["meshes"]
    target["primitives"] = mesh.sections = sections
    materials = mesh.data["materials"]
    mesh.data["materials"] = [materials[s["material"]] for s in sections]
    for i, section in enumerate(sections):
        section["material"] = i
    if part:
        mesh.path = mesh.path.with_name(f"Cinderella{part}.gltf")
        target["name"] = mesh.data["nodes"][0]["name"] = mesh.path.stem
        # Retain just the weapon texture references in the glTF preview.
        images, textures = mesh.data["images"], mesh.data["textures"]
        mesh.data["images"], mesh.data["textures"] = [], []
        remap = {}
        for mat in mesh.data["materials"]:
            base = mat["pbrMetallicRoughness"]["baseColorTexture"]
            index = base["index"]
            if index not in remap:
                remap[index] = len(remap)
                mesh.data["images"].append(images[textures[index]["source"]])
                mesh.data["textures"].append(dict(textures[index], source=remap[index]))
            base["index"] = remap[index]


def pack_weapon(mesh, stream):
    """Copy only referenced streams so each weapon can load without the full body buffer."""
    data = mesh.data
    buffers = [*mesh.buffers, stream]
    accessors, views = data["accessors"], data["bufferViews"]
    data["accessors"], data["bufferViews"], data["buffers"] = [], [], []
    result, remap = bytearray(), {}

    def copy(index):
        if index not in remap:
            a = accessors[index]
            view = views[a["bufferView"]]
            offset = view.get("byteOffset", 0)
            remap[index] = len(remap)
            data["accessors"].append(dict(a, bufferView=remap[index]))
            data["bufferViews"].append(dict(view, buffer=0, byteOffset=len(result)))
            result.extend(buffers[view["buffer"]][offset:offset + view["byteLength"]])
            result.extend(bytes(-len(result) % 4))
        return remap[index]

    for section in mesh.sections:
        section["indices"] = copy(section["indices"])
        section["attributes"] = {k: copy(i) for k, i in section["attributes"].items()}
    skin, = data["skins"]
    skin["inverseBindMatrices"] = copy(skin["inverseBindMatrices"])
    return result


def attachment(key, points, names, posed):
    """Only the accessories and screen effects missing from the default body use rigid joints."""
    choices = {"IrisOverlay": ["eyeBall_l", "eyeBall_r"],
               "EyeRim": ["eyeBall_l", "eyeBall_r"], "CrownAura": ["head"], "Pearls": ["neck_01"]}
    indices = [names.index(bone) for bone in choices.get(key, ["root"])]
    joints = np.zeros((len(points), 4), dtype="<u2")
    weights = np.zeros((len(points), 4))
    weights[:, 0] = 1
    centers = posed[indices, :3, 3]
    nearest = np.linalg.norm(points[:, None] - centers, axis=2).argmin(axis=1)
    joints[:, 0] = np.asarray(indices)[nearest]
    return joints, weights


def save_mesh(mesh, model, pairs, matrices, names, *, weapon=False):
    data = mesh.data
    src = model.data
    skin = src["skins"][0]
    inverse = model.array(skin["inverseBindMatrices"])
    posed = matrices @ np.linalg.inv(inverse.reshape(-1, 4, 4).transpose(0, 2, 1))
    stream = bytearray()
    path = mesh.path.with_name(mesh.path.stem + "-Skeletal.gltf")

    def append(values, *, bounds=False):
        integer = values.dtype.kind == "u"
        array = np.ascontiguousarray(values, dtype="<u2" if integer else "<f4")
        if not np.isfinite(array).all():
            raise ValueError(f"Invalid skin data on {mesh.path}")
        a = {"bufferView": len(data["bufferViews"]), "componentType": 5123 if integer else 5126,
             "type": {3: "VEC3", 4: "VEC4", 16: "MAT4"}[array.shape[1]], "count": len(array)}
        if bounds:
            a.update(min=array.min(axis=0).tolist(), max=array.max(axis=0).tolist())
        data["bufferViews"].append({"buffer": len(data["buffers"]), "byteOffset": len(stream), "byteLength": array.nbytes})
        stream.extend(array.tobytes())
        data["accessors"].append(a)
        return len(data["accessors"]) - 1

    # The original .bin still supplies every index, UV and custom shader attribute.
    streams = {}
    for section in mesh.sections:
        attributes = section["attributes"]
        pos = attributes["POSITION"]
        if pos not in streams:
            key = mesh.name(section)
            points = mesh.array(pos).astype(float)
            if key in pairs:
                joints, weights = pairs[key][2:]
            else:
                joints, weights = attachment(key, points, names, posed)
            blend = np.einsum("nk,nkij->nij", weights, matrices[joints])
            # Recover bind positions with the inverse blended skin transform. This also
            # preserves small capture-specific displacements such as cloth simulation.
            linear = np.linalg.inv(blend[:, :3, :3])
            bind = np.einsum("nij,nj->ni", linear, points - blend[:, :3, 3])
            if weapon:
                # All three sections have exact client bind vertices. Reject
                # misaligned poses rather than baking a distorted blade or link.
                original = pairs[key][0]
                projected = np.einsum("nij,nj->ni", blend[:, :3, :3], original) + blend[:, :3, 3]
                if np.max(np.linalg.norm(projected - points, axis=1)) > 0.001:
                    raise ValueError(f"Weapon reprojection exceeds 1 mm on {key}")
                bind = original
            if np.max(np.abs(bind)) > 100:
                raise ValueError(f"Unstable inverse skin for {key}")
            updated = {"POSITION": append(bind, bounds=True), "JOINTS_0": append(joints), "WEIGHTS_0": append(weights)}
            for key in ("NORMAL", "TANGENT"):
                if key not in attributes:
                    continue
                values = mesh.values(section, key).astype(float)
                axis = np.einsum("nij,nj->ni", linear, values[:, :3])
                values[:, :3] = axis / np.maximum(np.linalg.norm(axis, axis=1, keepdims=True), 1e-12)
                updated[key] = append(values)
            streams[pos] = updated
        attributes.update(streams[pos])
        if mesh.name(section) in ("DressTrain", "DressTrainOutline"):
            section.setdefault("extras", {})["mikuSourceCorners"] = True

    skeleton = model.path.with_suffix(".skeleton").relative_to(mesh.path.parent).as_posix()
    data["skins"] = [{"inverseBindMatrices": append(inverse), "joints": skin["joints"],
                      "extras": {"mikuSkeleton": skeleton}}]
    node_index = max(skin["joints"]) + 1
    data["nodes"] = src["nodes"][:node_index] + [dict(data["nodes"][0], skin=0)]
    data["scenes"] = [{"nodes": [0, node_index]}]
    binary = path.with_suffix(".bin")
    if weapon:
        stream = pack_weapon(mesh, stream)
    data["buffers"].append({"uri": binary.name, "byteLength": len(stream)})
    binary.write_bytes(stream)
    write(path, data)


def rig(model):
    bones = read(model.path.with_suffix(".skeleton"))["bones"]
    names = [bone["name"] for bone in bones]
    if names != [model.data["nodes"][j]["name"] for j in model.data["skins"][0]["joints"]]:
        raise ValueError(f"Joint order mismatch for {model.path}")
    parents = [names.index(b["parent"]) if b["parent"] else -1 for b in bones]
    if any(p >= i for i, p in enumerate(parents)):
        raise ValueError("Expected parents before their children")
    return bones, names, parents


def build(content, name):
    directory = content / "Characters" / name
    model = Mesh(directory / "Client/Default" / (name + ".gltf"))
    bones, names, parents = rig(model)
    meshes = [Mesh(directory / (name + suffix + ".gltf")) for suffix in ("", "Effects")]
    print(name)
    pairs = correspond(model, meshes, names)
    if len(pairs) != len(model.sections) - 1:  # Cornea has a different topology in the portraits.
        raise ValueError(f"Unexpected correspondence for {name}: {list(pairs)}")
    if name == "Cinderella":
        weapons = model.path.parent / "Weapons"
        rear = Mesh(weapons / "SK_AshleyDefault_C_Sword01.gltf")
        rear_bones, rear_names, rear_parents = rig(rear)
        if rear_names != names or rear_parents != parents or not np.allclose(
                [b["localBind"] for b in rear_bones], [b["localBind"] for b in bones], rtol=0, atol=1e-7):
            raise ValueError("Sword01 and the character must share a skeleton")
        hand = Mesh(weapons / "SK_AshleyDefault_C_Sword02.gltf")
        hand_bones, hand_names, hand_parents = rig(hand)
        rear_mesh, hand_mesh = Mesh(meshes[0].path), Mesh(meshes[0].path)
        select_sections(rear_mesh, "Swords")
        select_sections(hand_mesh, "HandSword")
        select_sections(meshes[0], "")
        rear_pairs = {key: sword_samples(rear, src, rear_mesh, key, names)
                      for src, key in zip(rear.sections, ("FloatingProps", "Chains"), strict=True)}
        hand_pairs = {"HandProps": sword_samples(hand, hand.sections[0], hand_mesh, "HandProps", hand_names)}
        # Frame matches for recovering the bind-space attributes only. Both
        # runtime sequences start at time zero and play the complete loop.
        showcase = read(directory / "Animations/Showcase.anim")
        sword = read(directory / "Animations/ShowcaseSword.anim")
        matrices = showcase_pose(showcase, bones, parents, model, 9.641721)
        hand_pose = showcase_pose(sword, hand_bones, hand_parents, hand, 9.320899)
        save_mesh(rear_mesh, model, rear_pairs, matrices, names, weapon=True)
        save_mesh(hand_mesh, hand, hand_pairs, hand_pose, hand_names, weapon=True)
        write(directory / "Animations/CaptureSword.anim",
              capture_clip(sword["skeleton"], hand_bones, hand_parents, hand_pose))
    else:
        matrices = fit_pose(pairs, parents)
    clip = capture_clip(model.path.with_suffix(".skeleton").relative_to(content).as_posix(), bones, parents, matrices)
    for mesh in meshes:
        save_mesh(mesh, model, pairs, matrices, names)
    write(directory / "Animations/Capture.anim", clip)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--content", type=Path, default=Path("Projects/HatsuneMiku/Content"))
    args = parser.parse_args()
    for character in ("Cinderella", "Feisi"):
        build(args.content, character)
