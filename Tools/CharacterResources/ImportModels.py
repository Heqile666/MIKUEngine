"""Build skinned Miku glTF models, .skeleton files and .mat assets from CharacterResources.

Usage: python Tools/CharacterResources/ImportModels.py PATH_TO_CHARACTER_RESOURCES
Use --verify to compare existing output without writing it.
Requires Python 3.10+ and numpy. The source tree is always read-only.
"""

import argparse
import json
import os
from pathlib import Path
import struct

import numpy as np

from AlfPortrait import portrait_head, shadow_anchors
from AlfMaterials import FACIAL, LAYERS, portrait_layer, portrait_skin
from AlfOutlines import outline_material
from PortAlfHair import FRONT, REAR
from PortAlfSurfaces import SILK_SLOT, SLOTS, MATERIALS, bind_surface
from PortAlfLens import LENS_SLOT, bind_lens
from PortAlfIris import CORNEA_SHADER, iris_material
from PortAlfEffects import SLOTS as EFFECT_SLOTS, bind_effect
from FaceMaterials import refine
from ShaderArchive import ShaderArchive, load_profiles


CONTENT = Path(__file__).resolve().parents[2] / "Projects/HatsuneMiku/Content"
SHADERS = "Shaders/Surfaces/Client/"
ALF_OUTFIT = {"MI_AlfDefault_C_Body01_A", "MI_AlfDefault_C_Body01_B01", "MI_AlfDefault_C_Body01_B02",
              "MI_AlfDefault_C_Body01_B03", "MI_AlfDefault_C_Hat01_A"}


def load(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def save(path, data, verify):
    if isinstance(data, dict):
        data = (json.dumps(data, ensure_ascii=False, allow_nan=False, indent=2) + "\n").encode()
    if path.is_file() and path.read_bytes() == data:
        return
    if verify:
        raise ValueError(f"Missing or different generated asset: {path}")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)


def check_manifest(client):
    manifest = load(client.parent / "manifest.json")
    if manifest["Role"] != client.parent.name:
        raise ValueError(f"Wrong role in {client.parent}/manifest.json")
    for category in ("Textures", "Materials", "Meshes", "Skeletons"):
        entries = [item for item in manifest["Files"] if item["Category"] == category]
        listed = {client.parent / item["File"]: item["Bytes"] for item in entries}
        if len(listed) != manifest["Counts"][category]:
            raise ValueError(f"Incomplete {category} manifest for {client}")
        for file, size in listed.items():
            if not file.is_file() or file.stat().st_size != size:
                raise ValueError(f"Missing or truncated resource: {file}")
            if category == "Skeletons":
                model = client / "Meshes" / file.relative_to(client / category)
                if not model.with_name(file.stem.removesuffix("_Skeleton") + ".glb").is_file():
                    raise ValueError(f"Reference rig has no corresponding skinned mesh: {file}")


def relative(file, folder):
    return Path(os.path.relpath(file, folder)).as_posix()


def read_glb(file):
    with file.open("rb") as stream:
        header = struct.unpack("<4sII", stream.read(12))
        if header != (b"glTF", 2, file.stat().st_size):
            raise ValueError(f"Invalid GLB header: {file}")
        size, kind = struct.unpack("<I4s", stream.read(8))
        if kind != b"JSON":
            raise ValueError(f"Missing glTF JSON: {file}")
        source = json.loads(stream.read(size))
        size, kind = struct.unpack("<I4s", stream.read(8))
        if kind != b"BIN\0" or len(source["buffers"]) != 1 or len(source["skins"]) != 1:
            raise ValueError(f"Expected one embedded buffer and one skin: {file}")
        data = bytearray(stream.read(size))
        if len(data) != size:
            raise ValueError(f"Truncated GLB: {file}")
    return source, data


def attribute(source, data, index):
    accessor = source["accessors"][index]
    view = source["bufferViews"][accessor["bufferView"]]
    offset = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
    width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[accessor["type"]]
    dtype = np.dtype({5121: "u1", 5123: "<u2", 5125: "<u4", 5126: "<f4"}[accessor["componentType"]])
    stride = view.get("byteStride", width * dtype.itemsize)
    return np.ndarray((accessor["count"], width), dtype, data, offset, (stride, dtype.itemsize))


def restore_tangent_signs(model, packed, primitive):
    attrs = primitive["attributes"]
    # The exporter wrote +1 on both sides of mirrored UV seams. Degenerate
    # triangles have no orientation and must not override a neighbour's sign.
    triangles = attribute(model, packed, primitive["indices"]).reshape(-1, 3)
    a, b, c = attribute(model, packed, attrs["TEXCOORD_0"])[triangles].transpose(1, 0, 2)
    du, dv = b - a, c - a
    signs = np.sign(du[:, 0] * dv[:, 1] - du[:, 1] * dv[:, 0])
    valid = signs != 0
    triangles, signs = triangles[valid], signs[valid, None]
    tangent = attribute(model, packed, attrs["TANGENT"])
    tangent[triangles, 3] = signs
    if not (tangent[triangles, 3] == signs).all():
        raise ValueError("Conflicting tangent signs on an unsplit mirrored UV seam")


def portrait_skin_data(model, packed, primitive):
    attrs = primitive["attributes"]
    attrs["_CAPTURE_COLOR"] = attrs.pop("_UE_COLOR_0")
    # The GLB exporter normalized each packed normal after decoding its bytes
    # around 127.5. Recover the original byte triplet from its direction,
    # trying lengths nearest unit first. The portrait VS reads signed bytes.
    normal = attribute(model, packed, attrs["NORMAL"]).astype(float)
    normal /= np.linalg.norm(normal, axis=1, keepdims=True)
    candidates = np.floor(normal[:, None, :] * np.array([127, 128, 126, 129, 125])[:, None]) + 0.5
    directions = candidates / np.linalg.norm(candidates, axis=2, keepdims=True)
    matches = np.linalg.norm(directions - normal[:, None, :], axis=2) < 1e-6
    if not matches.any(axis=1).all():
        raise ValueError("Cannot recover packed portrait skin normals")
    z = candidates[np.arange(len(normal)), matches.argmax(axis=1), 2] - 0.5
    # Bind position in reference centimetres and the forward normal component.
    values = np.empty((len(normal), 4), dtype="<f4")
    values[:, :3] = attribute(model, packed, attrs["POSITION"])[:, [0, 2, 1]] * 100
    values[:, 3] = np.clip(z / 127, -1, 1)
    return values


def local_bind(node):
    if "matrix" in node:
        return node["matrix"]
    x, y, z, w = node.get("rotation", [0, 0, 0, 1])
    matrix = np.eye(4)
    matrix[:3, :3] = [
        [1 - 2*(y*y + z*z), 2*(x*y - z*w), 2*(x*z + y*w)],
        [2*(x*y + z*w), 1 - 2*(x*x + z*z), 2*(y*z - x*w)],
        [2*(x*z - y*w), 2*(y*z + x*w), 1 - 2*(x*x + y*y)]]
    matrix[:3, :3] *= node.get("scale", [1, 1, 1])
    matrix[:3, 3] = node.get("translation", [0, 0, 0])
    return matrix.flatten(order="F").tolist()


def skeleton(model):
    nodes = model["nodes"]
    joints = set(model["skins"][0]["joints"])
    parents = {child: i for i, n in enumerate(nodes) for child in n.get("children", [])}
    bones = []
    for i in model["skins"][0]["joints"]:
        parent = parents.get(i)
        if parent is not None and parent not in joints and local_bind(nodes[parent]) != local_bind({}):
            raise ValueError("Unexpected transform above the root bone")
        bones.append({"name": nodes[i]["name"], "parent": nodes[parent]["name"] if parent in joints else "",
                      "localBind": local_bind(nodes[i])})
    return {"version": 1, "bones": bones}


def joint_names(source):
    return [source["nodes"][i]["name"] for i in source["skins"][0]["joints"]]


def build_model(target, parts, materials, verify, shared_skeleton=None):
    """Retain original interleaved streams, sparse expression deltas, and bind matrices.

    Each part may have its own order and a reduced joint palette. One Miku mesh
    uses one skin. Remap the part's JOINTS_0 by bone name before combining it.
    Only weighted bones must agree. Unused joints on outfit parts may differ.
    """
    model = {"asset": {"version": "2.0", "generator": "MIKUEngine CharacterResources"},
             "scene": 0, "nodes": [], "scenes": [{"nodes": []}], "skins": [],
             "buffers": [], "bufferViews": [], "accessors": [], "materials": [], "meshes": []}
    content_folder = target.parent
    material_slots = {}
    signs = load(Path(__file__).with_name("AlfTangents.json")) if SILK_SLOT in materials else {}
    triangles = 0
    for part, (file, binary) in enumerate(parts.items()):
        source, data = read_glb(file)
        skin = source["skins"][0]
        names = joint_names(source)
        inverse = attribute(source, data, skin["inverseBindMatrices"])
        if part == 0:
            palette = {name: i for i, name in enumerate(names)}
            if len(names) != len(palette):
                raise ValueError(f"Duplicate bone name: {file}")
            bind = inverse.copy()
            model["nodes"] = source["nodes"]
            model["scenes"] = source["scenes"]
            model["skins"] = source["skins"]
            skeleton_file = shared_skeleton or target.with_suffix(".skeleton")
            skin["extras"] = {"mikuSkeleton": relative(skeleton_file, content_folder)}
        # A few exported skins use separate index spaces even with the same names.
        remap = np.array([palette.get(n, -1) for n in names])
        for mesh in source["meshes"]:
            for primitive in mesh["primitives"]:
                attributes = primitive["attributes"]
                if "JOINTS_1" in attributes:
                    raise ValueError(f"More than four weights per vertex: {file}")
                ids = attribute(source, data, attributes["JOINTS_0"])
                weights = attribute(source, data, attributes["WEIGHTS_0"])
                if not np.isfinite(weights).all() or weights.min() < 0 or (weights.sum(axis=1) <= 0).any():
                    raise ValueError(f"Invalid skin weights in {file}")
                active = np.unique(ids[weights > 0])
                if np.any(remap[active] < 0) or not np.allclose(inverse[active], bind[remap[active]], atol=1e-5):
                    raise ValueError(f"Incompatible weighted bones in {file}")
                mapped = remap[ids]
                if mapped.max() > np.iinfo(ids.dtype).max:
                    raise ValueError(f"Remapped palette no longer fits {ids.dtype} in {file}")
                ids[:] = np.maximum(mapped, 0)
                triangles += source["accessors"][primitive["indices"]]["count"] // 3

        # Embedded preview images are redundant with the exported PNG files.
        # Repack referenced views, including sparse glTF morph index/value arrays.
        view_map = {}
        packed = bytearray()

        def move_view(item):
            if "bufferView" not in item:
                return
            index = item["bufferView"]
            if index not in view_map:
                view = source["bufferViews"][index]
                offset = view.get("byteOffset", 0)
                packed.extend(bytes(-len(packed) % 4))
                view_map[index] = len(model["bufferViews"])
                model["bufferViews"].append(dict(view, buffer=part, byteOffset=len(packed)))
                packed.extend(data[offset:offset + view["byteLength"]])
            item["bufferView"] = view_map[index]

        def move_accessor(index):
            if index not in accessor_map:
                accessor = source["accessors"][index]
                move_view(accessor)
                if "sparse" in accessor:
                    move_view(accessor["sparse"]["indices"])
                    move_view(accessor["sparse"]["values"])
                accessor_map[index] = len(model["accessors"])
                model["accessors"].append(accessor)
            return accessor_map[index]

        accessor_map = {}
        if not part:
            skin["inverseBindMatrices"] = move_accessor(skin["inverseBindMatrices"])
        for node in source["nodes"]:
            if "mesh" not in node:
                continue
            if node["skin"] != 0 or local_bind(node) != local_bind({}):
                raise ValueError(f"Unexpected mesh-node transform: {file}")
            mesh = source["meshes"][node["mesh"]]
            for primitive in mesh["primitives"]:
                primitive["indices"] = move_accessor(primitive["indices"])
                for group in [primitive["attributes"], *primitive.get("targets", [])]:
                    for key, value in group.items():
                        group[key] = move_accessor(value)
                name = source["materials"][primitive["material"]]["name"]
                if name in signs:
                    sign_table = signs[name]
                    tangent = attribute(model, packed, primitive["attributes"]["TANGENT"])
                    if sign_table["vertices"] != len(tangent):
                        raise ValueError(f"LOD0 vertex order changed for {name}")
                    tangent[:, 3] = 1
                    for first, end in sign_table["negative"]:
                        tangent[first:end, 3] = -1
                    del tangent
                elif name in ("MI_AlfDefault_U_Pupil01_A", "MI_AlfDefault_C_Pupil01_A"):
                    restore_tangent_signs(model, packed, primitive)
                if name in ("MI_AlfDefault_C_Skin01_A", SILK_SLOT):
                    values = portrait_skin_data(model, packed, primitive)
                    packed.extend(bytes(-len(packed) % 4))
                    primitive["attributes"]["_MATERIAL_DATA"] = len(model["accessors"])
                    model["accessors"].append({"bufferView": len(model["bufferViews"]), "componentType": 5126,
                                               "type": "VEC4", "count": len(values)})
                    model["bufferViews"].append({"buffer": part, "byteOffset": len(packed), "byteLength": values.nbytes})
                    packed.extend(values.tobytes())
                if name in ("MI_AshleyDefault_C_Hair01_B", "MI_AshleyDefault_C_Hair01_BS"):
                    # The two matched glow passes expect the strand weights by semantic.
                    attrs = primitive["attributes"]
                    attrs["_CAPTURE_COLOR"] = attrs.pop("_UE_COLOR_0")
                # The two chain props use short slot names without material metadata.
                key = {"Sword01_A01": "MI_AshleyDefault_C_Sword01_A",
                       "SwordChain01_A01": "MI_AshleyDefault_C_SwordChain01_A"}.get(name, name)
                if name not in material_slots:
                    material_slots[name] = len(model["materials"])
                    model["materials"].append({"name": name, "extras": {
                        "mikuMaterial": relative(materials[key], content_folder)}})
                primitive["material"] = material_slots[name]
            node["mesh"] = len(model["meshes"])
            node["name"] = file.stem
            model["meshes"].append(mesh)
            if part:
                model["scenes"][0]["nodes"].append(len(model["nodes"]))
                model["nodes"].append(node)
        save(binary, packed, verify)
        model["buffers"].append({"byteLength": len(packed), "uri": relative(binary, content_folder)})

    if shared_skeleton:
        if skeleton(model) != load(shared_skeleton):
            raise ValueError(f"Cannot share a different rest pose: {target}")
    else:
        save(skeleton_file, skeleton(model), verify)
    save(target, model, verify)
    print(f"{target.stem}: {len(parts)} parts, {len(palette)} bones, "
          f"{len(material_slots)} materials, {triangles} triangles")


def build_alf_portrait(path, output, enabled, archive, head, verify, originals, bindings):
    """Add inverted hulls to the showcase, sharing the source skin and all morph targets."""
    model = load(path)
    root = output.parent
    extra = bytearray()
    buffers = [(path.parent / b["uri"]).read_bytes() for b in model["buffers"]]

    def read_accessor(index):
        view = model["bufferViews"][model["accessors"][index]["bufferView"]]
        return attribute(model, buffers[view["buffer"]], index)

    def append(values, kind, component):
        extra.extend(bytes(-len(extra) % 4))
        view = len(model["bufferViews"])
        model["bufferViews"].append(dict(buffer=len(buffers), byteOffset=len(extra), byteLength=values.nbytes))
        extra.extend(values.tobytes())
        model["accessors"].append(dict(bufferView=view, componentType=component, type=kind, count=len(values)))
        return len(model["accessors"]) - 1

    def rebase(uri):
        return relative(path.parent / uri, root)

    for buffer in model["buffers"]:
        buffer["uri"] = rebase(buffer["uri"])
    extras = model["skins"][0]["extras"]
    extras["mikuSkeleton"] = rebase(extras["mikuSkeleton"])
    for slot in model["materials"]:
        slot["extras"]["mikuMaterial"] = rebase(slot["extras"]["mikuMaterial"])
    for mesh in model["meshes"]:
        for primitive in list(mesh["primitives"]):
            slot = model["materials"][primitive["material"]]
            name = slot["name"]
            key = name.removeprefix("MI_AlfDefault_")
            surface = load(root / slot["extras"]["mikuMaterial"])
            if key in FACIAL:
                surface = portrait_skin(CONTENT, FACIAL[key], originals[name]["parameters"], head, bindings[name])
            if key not in LAYERS:
                # The model asset must be self-contained even outside Alf.map.
                path_out = root / "Materials" / (FACIAL.get(key, key) + ".mat")
                save(path_out, surface, verify)
                slot["extras"]["mikuMaterial"] = relative(path_out, root)
            else:
                path_out = root / "Materials" / (key + ".mat")
                save(path_out, portrait_layer(CONTENT, LAYERS[key], surface, head), verify)
                slot["extras"]["mikuMaterial"] = relative(path_out, root)
                if LAYERS[key] == "Bangs":
                    # Same front-facing triangles, rendered once over the
                    # face stencil and once over its complement.
                    transmission = root / "Materials/BangsTransmission.mat"
                    save(transmission, portrait_layer(CONTENT, "BangsTransmission", surface, head), verify)
                    mesh["primitives"].append(dict(primitive, material=len(model["materials"])))
                    model["materials"].append(dict(name="BangsTransmission",
                                                   extras=dict(mikuMaterial=relative(transmission, root))))
            if name not in enabled:
                continue
            attrs = primitive["attributes"].copy()
            if "_UE_COLOR_0" in attrs:
                attrs["_CAPTURE_COLOR"] = attrs.pop("_UE_COLOR_0")
            tangent = read_accessor(attrs["TANGENT"])
            instance = outline_material(CONTENT, archive, name, originals.get(name, surface)["parameters"], head)
            shader = Path(instance["shader"])
            if "_MATERIAL_DATA" not in attrs and shader.stem not in ("FaceOutline", "LensOutline"):
                bind = np.empty((len(tangent), 4), dtype="<f4")
                bind[:, :3] = read_accessor(attrs["POSITION"])[:, [0, 2, 1]] * 100
                bind[:, 3] = read_accessor(attrs["NORMAL"])[:, 2]
                attrs["_MATERIAL_DATA"] = append(bind, "VEC4", 5126)
            material_path = root / "Materials" / (name.removeprefix("MI_AlfDefault_") + "_Outline.mat")
            save(material_path, instance, verify)
            original = primitive["indices"]
            flipped = read_accessor(original).reshape(-1, 3)[:, [0, 2, 1]].reshape(-1)
            index = append(flipped, "SCALAR", model["accessors"][original]["componentType"])
            mesh["primitives"].append(dict(primitive, attributes=attrs, indices=index, material=len(model["materials"])))
            model["materials"].append(dict(name=name + "_Outline", extras=dict(mikuMaterial=relative(material_path, root))))
    binary = output.with_suffix(".bin")
    model["buffers"].append(dict(byteLength=len(extra), uri=binary.name))
    save(binary, extra, verify)
    save(output, model, verify)


def material(file, source, textures, profile, owners):
    """Resolve the exported instance's parameter names, not the GLB preview channels."""
    overrides = source["Properties"].get("BasePropertyOverrides", {})
    scalars = source["Scalars"]
    params = {}
    result = {"version": 1, "shader": SHADERS + "Character.hlsl", "parameters": params}
    name = file.stem
    if profile in ("Weapon", "Crystal", "Iridescence", "Embers"):
        result["shader"] = SHADERS + profile + ".hlsl"

    def texture(param, *names):
        for key in names:
            ref = source["Textures"].get(key)
            if ref:
                texture_name = ref["ObjectPath"].split("/")[-1].split(".")[0]
                if texture_name not in textures:
                    raise ValueError(f"Missing {texture_name} for {file}")
                params[param] = textures[texture_name]
                return True
        return False

    def color(*names, default=(1, 1, 1), channels="RGB"):
        for key in names:
            value = source["Colors"].get(key)
            if value:
                return [value[channel] for channel in channels]
        return list(default)

    mode = source["BlendMode"]
    if (profile in ("HairGlow", "FlowEffect")) != source["IsNull"]:
        raise ValueError(f"Unexpected empty material status for {file}")
    if profile == "HairGlow":
        # Both captured meshes have matching UV sets and strand weights.
        captures = {"M_HairFire2_Large_Unlit_01": "HairGlowLong.mat",
                    "M_HairFire2_Small": "HairGlowShort.mat"}
        owner, = owners
        return load(CONTENT / "Characters/Cinderella/Materials" / captures[owner])
    if profile == "FlowEffect":
        # M_FX_SekletalMesh has no exported texture overrides. Use noise from
        # the same character pack for its three SM5 texture samples.
        if owners != {"M_FX_SekletalMesh"} or mode != 1:
            raise ValueError(f"Unexpected flow effect: {file}")
        result.update(shader=SHADERS + "FlowEffect.hlsl", alphaMode="MASK",
                      alphaCutoff=overrides["OpacityMaskClipValue"], doubleSided=overrides.get("TwoSided", False))
        params.update(FlowMap=textures["T_Lava_Noise"], DistortionMap=textures["T_Noise_22"],
                      OpacityMap=textures["T_FX_noise_A001"], EmissionTint=[2.5, 0.52, 0.085],
                      EdgeTint=[5, 1.8, 0.38])
        return result
    result["doubleSided"] = overrides.get("TwoSided", False)
    if profile == "Bangs" and mode == 1:
        # Diffuse alpha controls brow transmission, never strand coverage.
        if name.startswith("MI_AlfDefault_"):
            result.update(alphaMode="BLEND", renderState=dict(
                depthWrite=True, depthCompare="greaterOrEqual", depthPrepass=False,
                translucencySortPriority=1, castsDirectionalShadow=True, castsLocalShadow=True))
        else:
            result["alphaMode"] = "OPAQUE"
    elif mode == 1:
        result.update(alphaMode="MASK", alphaCutoff=overrides.get("OpacityMaskClipValue", 0.3333))
    elif mode in (2, 3, 4):
        state = {"depthWrite": False, "depthCompare": "greaterOrEqual"}
        result.update(alphaMode="BLEND", renderState=state)
        if mode in (3, 4):
            state["translucencySortPriority"] = -2 if mode == 3 else -1
            state["blend"] = {"enabled": True,
                              "color": {"source": "one" if mode == 3 else "dstColor",
                                        "destination": "one" if mode == 3 else "zero", "operation": "add"},
                              "alpha": {"source": "zero", "destination": "one", "operation": "add"}}
    elif mode != 0:
        raise ValueError(f"Unsupported blend mode {mode}: {file}")

    if name.startswith("MI_AlfDefault_") and profile in ("Face", "Pupil") and mode == 1:
        # Only the face and iris can receive the translucent fringe.
        result["renderState"] = {"customDepth": {
            "priority": 1, "depthWrite": True, "doubleSided": False, "depthCompare": "greaterOrEqual",
            "stencil": {"reference": 128, "writeMask": 128, "readMask": 0, "compare": "always", "pass": "replace"}}}
    if not texture("BaseColorMap", "BaseMap"):
        texture("BaseColorMap", "Noise Map", "Central Tex")
        result["baseColorFactor"] = color("BaseMap Color 01", "BaseMap Color", "Base Color",
                                          "Fresnel Color 1") + [1]
    texture("LightingMask", "Lighting Blend Mask")
    if profile in ("IrisRing", "LashShadow"):
        # Exact matches to the two captured eye overlay programs. Retain the
        # distinct additive and modulate blend equations set above.
        if profile == "IrisRing":
            result["shader"] = "Shaders/Surfaces/Portrait/EyeSparkle.hlsl"
            params["LayerBlend"] = [0, scalars.get("Opacity", 1), 0, 0]
            params["DitherNoise"] = "Textures/Lighting/Shared_DitherNoise.dds"
        else:
            result["shader"] = "Shaders/Surfaces/Portrait/EyeMultiply.hlsl"
        return result
    if profile == "Face":
        result["shader"] = SHADERS + "Face.hlsl"
        texture("FaceShadow", "SDF Shadow Map")
        texture("FaceSpecular", "SDF Specular Map")
        texture("FaceOcclusion", "DynamicallyAO")
        if texture("ExpressionMask", "ExpressionMask"):
            for i in range(1, 4):
                params[f"ExpressionTint{i}"] = color(f"ExpressionLayer{i} Color")
        params["ShadowSoftness"] = scalars.get("SDF Shadow Smooth Hard", 0.1)
        params["SpecularStrength"] = scalars.get("SDF Specular Light Strength", 0.4)
        params.update(ShadeTint=[0.91, 0.68, 0.72], AmbientStrength=0.67, DiffuseStrength=0.54,
                      RimStrength=0.65, ShadowInfluence=0.5, AmbientOcclusionByKey=0.14,
                      EdgeLight=0.12, CastContact=0.28, ContourInfluence=0.4)
        if "ExpressionMask" in params:
            # Neither captured portrait enables a static expression tint.
            params["ExpressionWeights"] = [0, 0, 0] if name.startswith("MI_AlfDefault_") else [0.42, 0.08, 0]
        params["TerminatorTint"] = color("SDF DividingLine Color")
        if name.startswith("MI_AlfDefault_"):
            params.update(ScatterTint=color("Substance Color"), ScatterStrength=scalars.get("Dynamiclly SSS Strength", 0),
                          ShadeTint=[0.84, 0.82, 0.79], AmbientStrength=0.59, DiffuseStrength=0.46)
        params["CenterFade"] = scalars.get("OffsetShadow CenterFade Intensity", 0)
        params["CenterRange"] = scalars.get("OffsetShadow CenterFade Range", 0.5)
        return result
    if profile in ("Pupil", "Cornea"):
        result["shader"] = SHADERS + "Iris.hlsl"
        texture("EyeHighlights", "EmissiveMap")
        texture("FaceShadow", "SDF Shadow Map")
        params["ShadowSoftness"] = scalars.get("SDF Shadow Smooth Hard", 0.1)
        if texture("CorneaMap", "MatcapMap"):
            params["ReflectionStrength"] = scalars.get("Matcap Intensity Light", 1)
            params["ReflectionTint"] = color("Matcap Color")
            params["Opacity"] = scalars.get("Opacity", 1)
        params["CausticTint"] = color("Caustic TInt", "Emissive Color")
        params["CausticStrength"] = scalars.get("Caustic Add Value", scalars.get("Emissive Add Value", 0))
        params["CausticLight"] = scalars.get("Caustic Light Strength", 1)
        params["CausticShade"] = scalars.get("Caustic Shade Strength", 0)
        params["ParallaxStrength"] = scalars.get("Parallax Strength", 0)
        params["LightRoughness"] = scalars.get("Light Roughness", 0.35)
        params["ShadeRoughness"] = scalars.get("Shade Roughness", 0.45)
        return result
    if texture("NormalMap", "NormalMap", "Normal"):
        params["NormalStrength"] = scalars.get("Normal Intensity", 1.0)
    texture("WetMask", "Wet Mask")
    if texture("HighlightMask", "SpecularMask", "Anisotropy Mask"):
        params["HighlightTint"] = color("Kajiya1_Inner Color", "AnisotropyHighLight01 Color",
                                        default=(0.8, 0.75, 0.7))
    if profile in ("Hair", "Bangs"):
        result["shader"] = SHADERS + "Hair.hlsl"
        texture("HairMask", "PromotionMask")
        texture("HairShadow", "OffsetShadowMask")
        texture("StrandLines", "Lines_Map")
        if name.startswith("MI_AlfDefault_"):
            # Both SM6 programs read T_Jitter_Combined_N, first BA then RG.
            # The Feisi capture contains the same BC7 blocks at every mip.
            params["StripeMasks"] = "Characters/Feisi/Textures/Hair_StripeMasks.dds"
            params["HairFront"] = int(profile == "Bangs")
            params["FacingRange"] = [scalars["FresnelWidth"], scalars.get("FresnelSmooth", 0.5)]
            params["EdgeSmooth"] = scalars["Edge_Brighten smooth"]
            params["StrandShade"] = scalars["Kajiya1 EdgeColor in Shade Brighten"]
            if profile == "Hair":
                params["ExtraSmooth"] = scalars["Extra SpN Smooth"]
            else:
                params["ScatterPosition"] = color("Scatter Position Offset")
                params["ScatterRadius"] = scalars["Scatter Radius"]
                params["ScatterMasks"] = [scalars[f"Scatter {axis} Mask"] for axis in ("Front", "Up", "Down")]
                params["ScatterFlatten"] = scalars["Scatter Flatten Shading"]
        else:
            texture("StrandNoise", "JitterMap")
            texture("StrandNoise2", "Jitter2Map")
        params["StrandTint"] = color("Kajiya2_Color")
        for i in (1, 2):
            params[f"StrandShift{i}"] = scalars.get(f"Kajiya{i}_Specular Shift", 0.0)
            params[f"StrandRoughness{i}"] = scalars.get(f"Kajiya{i} Roughness", 0.5)
        params["LineScale"] = color("Lines_Tilling&Offset", default=(30, 1), channels="RG")
        params.update(StrandStrength=scalars["Kajiya2 ON-OFF"] if "HairFront" in params else 1.03,
                      ShadeTint=[0.63, 0.37, 0.59], AmbientStrength=0.46,
                      DiffuseStrength=0.67, ShadowInfluence=0.82, EdgeLight=0.52,
                      CastContact=0.68, ContourInfluence=0.76)
        params["LineTint"] = color("Lines_Color")
        params["StrandEdge"] = color("Kajiya1_Edge Color")
        params["RimStrength"] = scalars.get("Edge_Brighten Strength", 0)
        params["RimWidth"] = scalars.get("Edge_Brighten width", 0.5)
        params["ScatterTint"] = color("Scatter Color")
        params["ScatterStrength"] = scalars.get("Scatter Strength", 0)
        return result
    if profile == "Colloid":
        result["shader"] = SHADERS + "Colloid.hlsl"
        texture("DetailNormal", "NormalMap2")
        params["NormalMotion"] = color("Normal Tilling&Speed", default=(1, 1, 0, 0), channels="RGBA")
        params["NoiseUV"] = color("Noise1 Tilling&Offset", default=(1, 1, 0, 0), channels="RGBA")
        params["NoiseSpeed"] = scalars.get("Noise Speed", 0)
        params["Roughness"] = scalars.get("Roughness", 0.4)
        params["ParallaxStrength"] = scalars.get("Parallax Strength", 0)
        params["EdgeTint"] = color("Fresnel Color 2")
        params["SpecularTint"] = color("Specular Color")
        params["FresnelRange"] = [scalars.get("Fresnel Offset", 0.5), scalars.get("Fresnel Smooth", 0.3)]
        params["RefractionDepth"] = [scalars.get("Refraction Thickness Min", 0.35),
                                     scalars.get("Refraction Thickness Max", 0.4)]
        params["DepthDesaturation"] = [scalars.get("Thickness Desaturation Min", 0),
                                       scalars.get("Thickness Desaturation Max", 0)]
        params["DetailsThickness"] = scalars.get("Details Thickness", 0.21)
        params["DetailsRange"] = scalars.get("Details Thickness Range", 0.3)
        params["DistortionUV"] = color("Distortion_TillingRG_SpeedBA", default=(1, 1, 0, 0), channels="RGBA")
        params["DistortionStrength"] = scalars.get("Distortion Tranform Strength", 0)
        params["GlitterTint"] = color("Glitter Color1")
        params["GlitterStrength"] = scalars.get("Glitter Strength", 0)
        params["FlareUV"] = color("Flare Tilling&Offset", default=(30, 38, 0, 0), channels="RGBA")
        params["FlareSpeed"] = scalars.get("Flare Speed", 0)
        params["FlareStrength"] = scalars.get("Flare Strength", 0)
        params["FlareSize"] = scalars.get("Flare Scale", 0.1)
        params["BloomScale"] = scalars.get("Bloom Scale", 1)
        return result
    if profile == "Glass":
        result["shader"] = SHADERS + "Glass.hlsl"
        texture("MaterialMap", "MRA & Thickness")
        texture("MatcapMap", "MatcapMap")
        texture("Drips", "Drips Tex")
        params["DripScale"] = color("Drips Tilling&Offset", default=(10, 10), channels="RG")
        params["TransmissionTint"] = color("BaseMap Color 02")
        params["SpecularTint"] = color("GlassSpec Color")
        params["ReflectionScale"] = scalars.get("Matcap_Matcap Scale", 1)
        params["ReflectionStrength"] = scalars.get("GlassRef_Intensity", 1)
        if name.startswith("MI_AlfDefault_"):
            params["RefractionLight"] = scalars.get("Refraction Light Affect", 0)
        params["FresnelPower"] = scalars.get("FakeEdgeFresnelCtrl", 2)
        params["ThicknessRange"] = [scalars.get("Tex Thickness Min", 0), scalars.get("Tex Thickness Max", 1)]
        params["EdgeOpacity"] = scalars.get("Edge Opacity Max", 1)
        params["Opacity"] = scalars.get("OpacityMax", 0.28) * scalars.get("Opacity Translucent Value", 1)
        return result
    if name in ALF_OUTFIT:
        params["UseMeshTangentSign"] = 1
    woven_silk = name == "MI_AlfDefault_C_Body01_B02"
    if woven_silk:
        # SM6 07D2327 uses MRA.g to steer both highlights, without an Anisotropy Mask.
        params["HighlightTint"] = color("AnisotropyHighLight01 Color")
    if "Anisotropy Mask" in source["Textures"] or woven_silk:
        params["HighlightTint2"] = color("AnisotropyHighLight02 Color", default=(0.8, 0.75, 0.7))
        params["AnisotropyDirection"] = [scalars.get("Aniso Dirction", 0.5), scalars.get("Aniso Dirction2", -0.5)]
        params["AnisotropyRoughness"] = [scalars.get("Aniso Roughness", 0.5), scalars.get("Aniso Roughness2", 0.65)]
        params["AnisotropyOffset"] = scalars.get("AnisotropyHighLight02 Offset", 0)
        params["AnisotropyIntensity"] = scalars.get("AnisotropyHighLight02 Intensity", 1)
        params["HighlightBaseBlend"] = scalars.get("Aniso BaseColor Blend", 0)
    if profile == "Skin":
        if name.startswith("MI_AlfDefault_"):
            params.update(ShadeTint=[0.89, 0.71, 0.72], AmbientStrength=0.69, ShadowInfluence=0.54)
        params["SkinEdgeLight"] = color("Fresnel In Light Color")
        params["SkinEdgeShade"] = color("Fresnel In Shade Color")
        params["SkinEdgeStrength"] = [scalars.get("Fresnel Light Strength", 0), scalars.get("Fresnel Shade Strength", 0)]
        params["SkinEdgeWidth"] = [scalars.get("Fresnel In Light Width", 0.5), scalars.get("Fresnel In Shade Width", 0.6)]
        params["SkinEdgeSmooth"] = [scalars.get("Fresnel In Light Smooth", 0.4), scalars.get("Fresnel In Shade Smooth", 0.3)]
        params["SkinTerminator"] = color("DividingLine Color")
        params["SkinTransition"] = [scalars.get("DividingLine Offset", 0.5), scalars.get("DividingLine Width Hard", 0.25)]
    if texture("MaterialMap", "MRA Map", "MRA & Thickness", "Skin Mask"):
        params["UseMaterialMap"] = 1
    if texture("BackColorMap", "BaseMap_Backface"):
        texture("BackNormalMap", "NormalMap2")
        texture("BackMaterialMap", "MRA Map_Backface")
        result["doubleSided"] = True
        params["UseBackMaterial"] = 1
    if texture("DetailNormal", "Detail NormalMap"):
        params["DetailScale"] = color("Detail Normal Tilling", default=(1, 1), channels="RG")
        if woven_silk:
            params["DetailStrength"] = scalars["Aniso Nomral Map Strength"]
        else:
            params["DetailStrength"] = scalars.get("Detail Normal Intensity", 0.3)
    if profile == "Silk":
        if name.startswith("MI_AlfDefault_"):
            params.update(ShadeTint=[0.84, 0.75, 0.83], AmbientStrength=0.72)
        params["SilkTint"] = color("Silk Color")
        params["SilkStrength"] = scalars.get("Silk Strength 1", 0.5)
        params["SilkWidth"] = scalars.get("Silk  Width 1", 1)
    if texture("Drips", "Drips Tex"):
        params["DripScale"] = color("Drips Tilling&Offset", default=(10, 10), channels="RG")
    if "Wet Roughness" in scalars:
        params["WetRoughness"] = scalars["Wet Roughness"]
    if texture("EmissiveMap", "EmissiveMap"):
        params["EmissionTint"] = color("Emissive Color")
        params["EmissionStrength"] = scalars.get("Emissive Add Value", 0.35)
    if texture("MatcapMap", "MatcapMap", "Matcap", "ClearCoat Reflection MatcapMap"):
        params["MatcapStrength"] = scalars.get("Matcap Intensity Light", scalars.get("ClearCoat Thickness", 0.35))
        texture("CoatMask", "ClearCoat Map")
    if profile == "Embers" and texture("FireMask", "Emissive Fire Mask"):
        texture("FireNoise", "Distortion Map")
        texture("EmissiveFlow", "EmissiveFlow Map")
        texture("Glitter", "Glitter Mask")
        params["FireStrength"] = scalars.get("Fire Strength in Light", 1)
        params["FireMotion"] = color("Fire_TillingRG_SpeedBA", default=(6, 4, 0.1, 0.1), channels="RGBA")
        for i in range(1, 4):
            params[f"FireColor{i}"] = color(f"Fire Color {i}")
    if profile == "Iridescence" and texture("IridescenceMask", "Iridescent Mask"):
        texture("IridescenceRamp", "Iridescent Ramp Map")
        texture("SpecularRamp", "Iridescent Specular Ramp Map")
        texture("SpecularMask", "Iridescent Specular Mask")
        texture("IridescenceNoise", "Iridescent Noise Map")
        params["RampRange"] = scalars.get("Specular Ramp Range", 1)
        params["RampOffset"] = scalars.get("Specular Ramp Offset", 0)
    if profile == "Crystal" and texture("CrystalMask", "Crystal Mask"):
        texture("CrystalNormal", "NormalMap2")
        texture("CrystalColor", "Crystal Base 1")
        texture("CrystalNoise", "Crystal Base 2")
        texture("CrystalDepth", "Parallax Texture")
        texture("FlashMap", "Flash Map")
        params["FlashScale"] = color("Flash Tilling&Offset", default=(20, 20), channels="RG")
        params["Glint"] = scalars.get("Glint Amount", 0.6)
    if profile == "Weapon" and "MaterialMap" in params and name.startswith("MI_AlfDefault_"):
        if "MIT_Weapon_Emissive" in owners and "Emissive Intensity Light" in scalars:
            params["PackedEmission"] = [scalars["Emissive Intensity Light"], scalars.get("Emissive Intensity Shade", 0)]
            params["EmissionSaturation"] = scalars.get("Emissive Saturation", 1)
        params["MetalHighlight"] = 0.62
    if profile == "Weapon" and texture("DissolveMask", "WeaponDissolveTex"):
        params["Visibility"] = scalars.get("WeaponDissolve", 1)
        # The exported sword emission texture has no explicit instance binding.
        # Attach it to the matching effects variant only, leaving the base sword alone.
        if name == "MI_AshleyDefault_C_Sword01_A_SFX":
            params["EmissiveMap"] = textures["T_AshleyDefault_Sword01_A_E"]
            params["EmissionStrength"] = 1
    if profile == "Weapon" and texture("FlowMap", "FlowMap"):
        texture("RefractionMap", "Refraction Map")
        params["FlowSpeed"] = scalars.get("Flow Speed", 0.4)
        params["FlowStrength"] = scalars.get("Flow Strength", 0.6)
        params["RefractionStrength"] = scalars.get("Refraction Strength", 1)
        params["CenterUV"] = color("Central Tex Tilling and Offset", default=(1, 1, 0, 0), channels="RGBA")
        params["RefractionUV"] = color("Refraction UV Tilling&Offset", default=(1, 1, 0, 0), channels="RGBA")
        params["PannerSpeed"] = color("Panner Speed", default=(0, 1), channels="RG")
        params["UsePanner"] = scalars.get("Choose Rotator or Panner", 1)
        params["RotatorSpeed"] = scalars.get("Rotator Speed", 1)
        params["ParallaxStrength"] = scalars.get("Parallax Strength", 0)
        params["CentralContrast"] = scalars.get("Central Texture Contrast", 0.8)
        params["CenterBrightening"] = scalars.get("Central Texture Center Brighten Strength", 0.3)
        params["CenterTint"] = color("Center Color Tint")
        params["EdgeTint"] = color("Edge Color Tint")
    if profile == "Embers" and texture("VerticalRamp", "Vertical Ramp Map"):
        params["RampStrength"] = 0.35
    if profile == "Skin" or "Skin Mask" in source["Textures"]:
        params["SoftLighting"] = 1
    if mode == 2:
        params["Opacity"] = scalars.get("Opacity", scalars.get("OpacityMax", 0.28) *
                                          scalars.get("Opacity Translucent Value", 1))
    for key, param in (("Roughness", "Roughness"), ("Specular", "Specular"),
                       ("Light Intensity", "LightIntensity"), ("Shadow Intensity", "ShadowStrength")):
        if key in scalars:
            params[param] = scalars[key]
    return result


def import_character(client, output, verify):
    check_manifest(client)
    role = client.parent.name
    archive = ShaderArchive(client.parent)
    profiles = load_profiles()
    out = output / "Characters" / role / "Client"
    textures = {}
    for file in sorted((client / "Textures").rglob("*.png")):
        if file.stem in textures:
            raise ValueError(f"Ambiguous texture name: {file.stem}")
        target = out / "Textures" / file.name
        save(target, file.read_bytes(), verify)
        textures[file.stem] = target.relative_to(output).as_posix()
    materials = {}
    hair_instances = {}
    portrait_instances = {}
    bindings = load(MATERIALS) if role == "Alf" else {}
    outlines = set()
    bound_textures = set()
    for file in sorted((client / "Materials").rglob("*.json")):
        if file.stem in materials:
            raise ValueError(f"Ambiguous material name: {file.stem}")
        target = out / "Materials" / (file.stem + ".mat")
        # Match compiled PS permutations rather than guessing by name or by
        # the presence of optional texture overrides in a material instance.
        signature = archive.signature(file.stem, "PCD3D_SM6", "Pixel")
        if signature not in profiles:
            raise ValueError(f"Unmapped pixel program set for {file.stem}: {signature}")
        profile = profiles[signature]
        source = load(file)
        if source["Properties"].get("BasePropertyOverrides", {}).get("bCastOutline"):
            outlines.add(file.stem)
        owners = archive.owners(file.stem)
        instance = material(file, source, textures, profile, owners)
        refine(source, owners, instance)
        if role == "Alf":
            key = file.stem.removeprefix("MI_AlfDefault_")
            if file.stem in SLOTS or file.stem == SILK_SLOT:
                bind_surface(file.stem, instance, archive, bindings)
            elif file.stem == LENS_SLOT:
                bind_lens(instance)
            elif file.stem in EFFECT_SLOTS:
                bind_effect(file.stem, instance)
            elif key in FACIAL or "_Pupil01_" in key:
                portrait_instances[file.stem] = instance
            elif "_Cornea01_" in key:
                instance["shader"] = CORNEA_SHADER
        bound_textures.update(v for v in instance["parameters"].values() if isinstance(v, str))
        if instance["shader"] == "Characters/Alf/Shaders/Hair.hlsl":
            expected = FRONT if profile == "Bangs" else REAR
            if not any(p["ShaderHash"] == expected for p in archive.programs(file.stem, "PCD3D_SM6", "Pixel")):
                raise ValueError(f"Missing SM6 hair program {expected} for {file.stem}")
            hair_instances[file.stem] = instance
        elif file.stem not in portrait_instances:
            save(target, instance, verify)
        materials[file.stem] = target
    unused = set(textures.values()) - bound_textures
    if role == "Alf":
        # These legacy instance textures remain in the source export. The
        # shipped SM6 material uses a single packed StripeMasks binding.
        unused.difference_update(textures[name] for name in ("T_Jitter_03_N", "T_Jitter_04_N", "M_FlowingStar"))
    if unused:
        raise ValueError(f"Unmapped client textures: {sorted(unused)}")
    print(f"{role}: {len(materials)} materials, {len(textures)} textures")

    meshes = client / "Meshes"

    def role_parts(files):
        # PlotC and Show reuse the geometry of their unchanged World/Default parts.
        return {file: out / file.relative_to(meshes).parts[0] / "Geometry" / file.with_suffix(".bin").name
                for file in files}

    consumed = set()
    for variant in sorted(meshes.iterdir(), key=lambda path: (path.name != "Default", path.name)):
        if not variant.is_dir():
            continue
        folder = out / variant.name
        role_files = sorted((variant / "Role").rglob("*.glb"))
        if role_files:
            # PlotC supplies only a replacement body for the World outfit.
            if variant.name == "PlotC":
                role_files += [p for p in sorted((meshes / "World" / "Role").rglob("*.glb"))
                               if not p.stem.endswith("_Body01")]
            base = [p for p in role_files if p.parent.name != "Show"]
            if len(base) != 4 or "Body01" not in base[0].stem:
                raise ValueError(f"Unexpected outfit assembly in {variant}")
            model = role if variant.name == "Default" else role + variant.name
            build_model(folder / (model + ".gltf"), role_parts(base), materials, verify)
            consumed.update(base)
            for face in role_files:
                if face.parent.name == "Show" and face.stem.endswith("_Face01"):
                    show = [face if f.stem.endswith("_Face01") else f for f in base]
                    showcase = folder / (model + "Show.gltf")
                    build_model(showcase, role_parts(show), materials, verify, folder / (model + ".skeleton"))
                    if model == "Alf":
                        head = portrait_head(showcase)
                        gltf = load(showcase)
                        for slot, instance in hair_instances.items():
                            positions, = [gltf["accessors"][p["attributes"]["POSITION"]] for m in gltf["meshes"]
                                          for p in m["primitives"] if gltf["materials"][p["material"]]["name"] == slot]
                            bounds = [positions[key][1] - head["HeadOrigin"][1] for key in ("min", "max")]
                            instance["parameters"].update(HeadOrigin=head["HeadOrigin"], HeadUp=head["HeadUpLocal"],
                                                          HeadForward=head["HeadForwardLocal"], HairBounds=bounds)
                            save(materials[slot], instance, verify)
                        save(out.parent / "Textures/Face_ShadowAnchors.dds", shadow_anchors(showcase), verify)
                    consumed.add(face)
        for category in ("Weapon", "Prop"):
            for file in sorted((variant / category).rglob("*.glb")):
                target = folder / (category + "s") / file.with_suffix(".gltf").name
                part = {file: target.parent / "Geometry" / file.with_suffix(".bin").name}
                build_model(target, part, materials, verify)
                consumed.add(file)
    missing = set(meshes.rglob("*.glb")) - consumed
    if missing:
        raise ValueError(f"Unhandled meshes: {missing}")
    if role == "Alf":
        show = out / "Default/AlfShow.gltf"
        rifle = out / "Default/Weapons/SK_AlfDefault_C_Rifle01.gltf"
        head = portrait_head(show)
        for slot, surface in portrait_instances.items():
            key = slot.removeprefix("MI_AlfDefault_")
            if key in FACIAL:
                instance = portrait_skin(output, FACIAL[key], surface["parameters"], head, bindings[slot])
                # Only the portrait uses the isolated cartoon layer.
                instance["renderState"] = surface.get("renderState", {})
            else:
                instance = iris_material(output, surface, head, portrait=False)
            save(materials[slot], instance, verify)
        for src, target in ((show, "AlfPortrait.gltf"), (rifle, "RiflePortrait.gltf")):
            build_alf_portrait(src, out.parent / target, outlines, archive, head, verify, portrait_instances, bindings)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("resources", type=Path)
    parser.add_argument("--content", type=Path, default=CONTENT)
    parser.add_argument("--character", action="append", choices=("Alf", "Cinderella", "Feisi"))
    parser.add_argument("--verify", action="store_true", help="Compare generated assets without writing files")
    args = parser.parse_args()
    for role in args.character or ("Alf", "Cinderella", "Feisi"):
        import_character(args.resources / role / "Client", args.content, args.verify)


if __name__ == "__main__":
    main()
