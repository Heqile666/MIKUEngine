"""Run in Blender background mode to rebuild the standalone and hand-bound props from Microphone.blend."""
import json
import struct
from copy import deepcopy
from math import radians
from pathlib import Path
from tempfile import TemporaryDirectory

import bmesh
import bpy
import numpy as np
from mathutils import Euler, Matrix, Quaternion

SOURCE = Path(__file__).resolve().parent
DEST = SOURCE.parents[2] / 'Content/Characters/Cinderella/Microphone'

# Linear tint, reflected light strength, rim strength, emissive strength.
FINISHES = {
    "Sun Gold": ([1.0, 0.865, 0.675], 0.39, 0.17, 0),
    "Champagne": ([1.0, 0.90, 0.78], 0.42, 0.16, 0),
    "Burnished Bronze": ([0.86, 0.65, 0.56], 0.10, 0.06, 0),
    "Porcelain": ([1.0, 0.95, 0.98], 0.11, 0.12, 0),
    "Black Cherry": ([0.71, 0.59, 0.72], 0.095, 0.07, 0),
    "Woven Grille": ([0.84, 0.81, 0.89], 0.21, 0.09, 0),
    "Fire Opal": ([1.0, 0.64, 0.35], 0.34, 0.30, 1.25),
    "Pinstripe": ([0.91, 0.80, 0.84], 0.12, 0.07, 0),
}


def finish(name):
    tint, gloss, rim, ember = FINISHES[name]
    return {
        "version": 1,
        "shader": "Characters/Cinderella/Shaders/Gilding.hlsl",
        "parameters": {
            "BaseColorMap": "Characters/Cinderella/Microphone/BaseColor.dds",
            "SurfaceMasks": "Characters/Cinderella/Microphone/SurfaceMasks.png",
            "HighlightMatCap": "Characters/Cinderella/Textures/Surface_HighlightMatCap.dds",
            "NormalMap": "Characters/Cinderella/Microphone/Normal.png",
            "NormalStrength": 0.64 if name == "Woven Grille" else 0,
            "MetalTint": tint,
            "DiffuseMetal": 0.86,
            "SpecularStrength": gloss,
            "GlintPower": 84,
            "PolishedGlint": 0.42 if name in ("Sun Gold", "Champagne") else 0,
            "RimStrength": rim,
            "EmberStrength": ember,
            "AmbientStrength": 0.55,
            "DiffuseStrength": 0.37,
            "ContourInfluence": 0.66,
            "CastContact": 0.7,
        },
    }


def write_json(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2, allow_nan=False) + "\n",
                    encoding="utf-8", newline="\n")


def export_albedo():
    # Gilding samples the texture's native format. Use an sRGB DX10 DDS with
    # linear-light mipmaps so that the fine grille also reads at stage distance.
    image = bpy.data.images["BaseColor.png"]
    # Read the packed PNG bytes without relying on Blender display settings.
    image.colorspace_settings.name = "Non-Color"
    w, h = image.size
    pixels = np.empty(w * h * 4, dtype=np.float32)
    image.pixels.foreach_get(pixels)
    rgb = pixels.reshape(h, w, 4)[::-1, :, :3]
    rgb = np.where(rgb <= 0.04045, rgb / 12.92, ((rgb + 0.055) / 1.055) ** 2.4)
    levels = []
    while True:
        encoded = np.where(rgb <= 0.0031308, 12.92 * rgb, 1.055 * rgb ** (1 / 2.4) - 0.055)
        rgba = np.full((*rgb.shape[:2], 4), 255, np.uint8)
        rgba[:, :, :3] = np.rint(255 * encoded.clip(0, 1))
        levels.append(rgba.tobytes())
        # Stop before adjacent atlas swatches start bleeding together.
        rows, cols = rgb.shape[:2]
        if rows <= 128 or rows % 2 or cols % 2:
            break
        rgb = rgb.reshape(rows // 2, 2, cols // 2, 2, 3).mean(axis=(1, 3))
    header = struct.pack("<4s7I44x2I4s20xI16x", b"DDS ", 124, 0x2100f, h, w, 4 * w, 0,
                         len(levels), 32, 4, b"DX10", 0x401008)
    dx10 = struct.pack("<5I", 29, 3, 0, 1, 0)  # RGBA8_UNORM_SRGB, 2D
    (DEST / "BaseColor.dds").write_bytes(header + dx10 + b"".join(levels))


def export_handheld(model, mesh_bytes, *, left=False):
    """Bind a fresh copy of the exported mesh to one hand in the Body palette."""
    model = deepcopy(model)
    character = DEST.parent
    body = json.loads((character / "Cinderella-Skeletal.gltf").read_bytes())
    skin, = body["skins"]
    skeleton = skin["extras"]["mikuSkeleton"]
    # The shared skeleton defines the capture pose. The Body skin also carries
    # optional hair joints and determines the exact palette for pose followers.
    bones = {b["name"]: b for b in json.loads((character / skeleton).read_bytes())["bones"]}
    names = [body["nodes"][j]["name"] for j in skin["joints"]]
    if len(set(names)) != len(names) or not bones.keys() <= set(names):
        raise ValueError("Body skin must contain each shared skeleton bone exactly once")
    joint = names.index("hand_l" if left else "hand_r")
    bind = body["accessors"][skin["inverseBindMatrices"]]
    view = body["bufferViews"][bind["bufferView"]]
    if bind["type"] != "MAT4" or bind["componentType"] != 5126 or bind["count"] != len(names):
        raise ValueError("Expected one float inverse bind matrix per Body joint")
    with (character / body["buffers"][view["buffer"]]["uri"]).open("rb") as source:
        source.seek(view.get("byteOffset", 0))
        inverse = np.ndarray((len(names), 16), "<f4", source.read(view["byteLength"]),
                             bind.get("byteOffset", 0), (view.get("byteStride", 64), 4))

    # Grip fitted to the capture and Showcase hand clearance, in metres, Y up.
    grip = Matrix.LocRotScale((-0.34770959, 1.10638749, 0.18311586),
                              Euler(tuple(map(radians, (21.514286, -1.673452, 79.604433)))), None)
    capture = json.loads((character / "Animations/Capture.anim").read_bytes())
    keys = {t["bone"]: t["keys"][0] for t in capture["tracks"]}
    pose = Matrix.Identity(4)
    bone = bones["hand_r"]
    while True:
        local = Matrix(np.reshape(bone["localBind"], (4, 4)).T)
        if key := keys.get(bone["name"]):
            x, y, z, w = key["rotation"]
            local @= Matrix.LocRotScale(key["translation"], Quaternion((w, x, y, z)), None)
        pose = local @ pose
        if not bone["parent"]:
            break
        bone = bones[bone["parent"]]
    # The capture and grip are right-handed. Reflect the fitted prop in
    # model bind space, leaving the skeleton and the UV atlas untouched.
    right_bind = Matrix(inverse[names.index("hand_r")].reshape(4, 4).T)
    to_bind = np.array((pose @ right_bind).inverted() @ grip)
    if left:
        to_bind[0, :] *= -1

    data = bytearray(mesh_bytes)

    def append(array, kind, component=5126):
        accessor = {"bufferView": len(model["bufferViews"]), "type": kind,
                    "componentType": component, "count": len(array)}
        model["bufferViews"].append({"buffer": 0, "byteOffset": len(data), "byteLength": array.nbytes})
        data.extend(array.tobytes())
        model["accessors"].append(accessor)
        return len(model["accessors"]) - 1

    for part in model["meshes"][0]["primitives"]:
        if left:
            if part.get("mode", 4) != 4 or "indices" not in part:
                raise ValueError("Expected an indexed triangle mesh for the reflected microphone")
            index = model["accessors"][part["indices"]]
            view = model["bufferViews"][index["bufferView"]]
            offset = view.get("byteOffset", 0) + index.get("byteOffset", 0)
            dtype = {5121: "u1", 5123: "<u2", 5125: "<u4"}[index["componentType"]]
            triangles = np.frombuffer(data, dtype, index["count"], offset).reshape(-1, 3)
            triangles[:, [1, 2]] = triangles[:, [2, 1]]
            del triangles
        attrs = part["attributes"]
        count = model["accessors"][attrs["POSITION"]]["count"]
        for semantic, width in (("POSITION", 3), ("NORMAL", 3), ("TANGENT", 4)):
            acc = model["accessors"][attrs[semantic]]
            view = model["bufferViews"][acc["bufferView"]]
            offset = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
            values = np.ndarray((count, width), "<f4", data, offset, (view.get("byteStride", 4 * width), 4))
            values[:, :3] = values[:, :3] @ to_bind[:3, :3].T
            if semantic == "POSITION":
                values += to_bind[:3, 3]
                acc.update(min=values.min(axis=0).tolist(), max=values.max(axis=0).tolist())
            elif left and semantic == "TANGENT":
                values[:, 3] *= -1
            del values
        attrs["JOINTS_0"] = append(np.tile(np.array([joint, 0, 0, 0], "<u2"), (count, 1)), "VEC4", 5123)
        attrs["WEIGHTS_0"] = append(np.tile(np.array([1, 0, 0, 0], "<f4"), (count, 1)), "VEC4")

    skin["inverseBindMatrices"] = append(inverse, "MAT4")
    skin["extras"]["mikuSkeleton"] = "../" + skeleton
    model["skins"] = [skin]
    # Extra hair nodes can occur after the mesh. Replace the original mesh
    # in place to keep all joint indices, parent links and scene roots intact.
    model["nodes"] = body["nodes"]
    mesh_node, = (i for i, node in enumerate(model["nodes"]) if "mesh" in node)
    model["nodes"][mesh_node] = {"name": "Microphone", "mesh": 0, "skin": 0}
    model["scenes"] = body["scenes"]
    model["scene"] = body.get("scene", 0)
    binary = DEST / ("Microphone-Left-Skeletal.bin" if left else "Microphone-Skeletal.bin")
    model["buffers"] = [{"uri": binary.name, "byteLength": len(data)}]
    binary.write_bytes(data)
    write_json(binary.with_suffix(".gltf"), model)


def export():
    if not bpy.app.background:
        raise RuntimeError("Use blender -b --python export_microphone.py in a separate process")
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE / "Microphone.blend"))
    # Combine the editable parts into one mesh at the grip, with one primitive per finish.
    bpy.ops.object.select_all(action='DESELECT')
    root = bpy.data.objects["Solstice | Microphone"]
    for part in root.children_recursive:
        if part.type == 'MESH':
            part.select_set(True)
            bpy.context.view_layer.objects.active = part
    bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM')
    bpy.ops.object.join()
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    mic = bpy.context.active_object
    mic.name = mic.data.name = 'Microphone'
    # MikkTSpace requires triangles or quads, including the ends of the turned parts.
    bm = bmesh.new()
    bm.from_mesh(mic.data)
    # Keep the 76 mm grip and its finger contacts in the capture pose.
    # Shorten the exposed ends and reduce the grille to 80%, blending
    # through the collar without a step in the handle diameter.
    grip_half, transition, scale = .038, .025, .80
    for v in bm.verts:
        z = v.co.z
        length = abs(z) - grip_half
        if length <= 0:
            continue
        t = min(1., length / transition)
        radial = 1. - (1. - scale) * t*t*(3.-2.*t)
        v.co.x *= radial
        v.co.y *= radial
        v.co.z = (1 if z > 0 else -1) * (grip_half + scale * length)
    bmesh.ops.triangulate(bm, faces=list(bm.faces))
    bm.normal_update()
    bm.to_mesh(mic.data)
    bm.free()
    mic.data.update()
    (DEST / "Materials").mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory() as folder:
        out = Path(folder) / "Microphone.gltf"
        bpy.ops.export_scene.gltf(
            filepath=str(out), export_format='GLTF_SEPARATE', use_selection=True,
            export_animations=False, export_tangents=True, export_yup=True,
        )
        gltf = json.loads(out.read_text(encoding="utf-8"))
        assert len(gltf["meshes"]) == 1 and len(gltf["images"]) == 2
        assert len(gltf["meshes"][0]["primitives"]) == len(FINISHES)
        # Blender may repeat the same atlas binding once per material.
        textures = []
        for material in gltf["materials"]:
            color = material["pbrMetallicRoughness"]["baseColorTexture"]
            for binding in (color, material.get("normalTexture")):
                if binding is not None:
                    texture = gltf["textures"][binding["index"]]
                    if texture not in textures:
                        textures.append(texture)
                    binding["index"] = textures.index(texture)
            uri = "Materials/" + material["name"].replace(" ", "") + ".mat"
            write_json(DEST / uri, finish(material["name"]))
            material["extras"] = {"mikuMaterial": uri}
            material["doubleSided"] = False
        gltf["textures"] = textures
        assert {image["uri"] for image in gltf["images"]} == {"BaseColor.png", "Normal.png"}
        for name in ("BaseColor.png", "SurfaceMasks.png", "Normal.png"):
            (DEST / name).write_bytes(bpy.data.images[name].packed_file.data)
        export_albedo()
        mesh_bytes = out.with_suffix(".bin").read_bytes()
        (DEST / "Microphone.bin").write_bytes(mesh_bytes)
        write_json(DEST / out.name, gltf)
        export_handheld(gltf, mesh_bytes)
        export_handheld(gltf, mesh_bytes, left=True)


if __name__ == '__main__':
    export()
