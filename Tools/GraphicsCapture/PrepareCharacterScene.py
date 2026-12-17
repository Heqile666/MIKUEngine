"""Install an exported character into an existing Miku project using normal mesh/shader assets."""
import argparse
import json
from pathlib import Path
import shutil

import numpy as np
from MeshVaryings import append_custom_attributes
from SurfaceStates import captured_surface_state


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2), encoding="utf-8")


def transform(position=(0, 0, 0), rotation=(0, 0, 0), scale=(1, 1, 1)):
    return {"position": list(position), "rotationDegrees": list(rotation), "scale": list(scale)}


def actor(name, **components):
    return {"name": name, "visible": True, "components": {"transform": transform(), **components}}


def build_map(base_actors, recipe, project_root, capture_hash):
    actors = list(base_actors)
    actors.extend(recipe.get("additionalActors", []))
    if recipe.get('lightingRig'):
        rig_file = (project_root / recipe['lightingRig']).resolve()
        if not rig_file.is_relative_to(project_root.resolve()):
            raise ValueError('Lighting rig must stay inside the project')
        rig = read_json(rig_file)
        if rig['sourceCaptureSha256'] != capture_hash or not rig['localLights']:
            raise ValueError('Expected the local lights from this capture')
        # Keep camera and parent indices stable when replacing the illustrative fill.
        actors[2] = rig['localLights'][0]
        actors.extend(rig['localLights'][1:])
        if rig.get('physicalLight'):
            actors.append(rig['physicalLight'])
    settings = recipe.get("postProcessSettings")
    if settings:
        actors.append(actor("Post Process Volume", postProcessVolume={
            "enabled": True, "unbound": True, "settings": settings}))
    if recipe.get("worldEnvironment"):
        actors.append(actor("Studio environment", worldEnvironment=recipe["worldEnvironment"]))
    return {"version": 4, "persistentLevel": {"worldSettings": {"activeCamera": 3}, "actors": actors}}


def prepare(export, project, recipe_path):
    manifest = read_json(export / "manifest.json")
    recipe = read_json(recipe_path)
    if recipe.get("captureSha256", manifest["captureSha256"]) != manifest["captureSha256"]:
        raise ValueError("Import recipe belongs to a different capture")
    asset_name = recipe["assetName"]
    display_name = recipe.get("displayName", asset_name)
    project_data = read_json(project)
    content = project.parent / project_data.get("contentDirectory", "Content")
    folder = (content / recipe["assetDirectory"]).resolve()
    if not folder.is_relative_to(content.resolve()):
        raise ValueError("Asset directory must stay inside project Content")
    folder.mkdir(parents=True, exist_ok=True)
    textures = {value["resource"]: value for value in manifest["textures"]}
    material_settings = {int(key): value for key, value in recipe["materials"].items()}
    imported_textures = {}

    def texture_uri(identity):
        key = str(identity) if str(identity).startswith("ResourceId::") else "ResourceId::" + str(identity)
        source = textures[key]
        filename = "texture_" + key.split("::")[-1] + ".png"
        target = folder / "Textures" / filename
        target.parent.mkdir(exist_ok=True)
        shutil.copy2(export / source["preview"], target)
        imported_textures[key] = {"resource": key, "path": target.relative_to(content).as_posix(),
                                  "format": source["format"], "source": source["preview"]}
        return "Textures/" + filename

    mesh = read_json(export / "Meshes" / "Character.gltf")
    binary = bytearray((export / "Meshes" / "Character.bin").read_bytes())
    mesh["buffers"][0]["uri"] = asset_name + ".bin"
    mesh["images"] = []
    mesh["textures"] = []
    receipts = []
    for index, choice in enumerate(manifest["selection"]["draws"]):
        event = choice["event"]
        profile = material_settings[event]
        if profile.get("customAttributes"):
            append_custom_attributes(export, event, profile["customAttributes"], mesh, binary, index)
        if "secondaryUV" in profile:
            mesh_folder = export / "Meshes" / ("EID_{}".format(event))
            bundle = read_json(mesh_folder / "bundle.json")["mesh"]
            attribute = next(value for value in bundle["postVSLayout"] if value["name"] == profile["secondaryUV"])
            if attribute["components"] != 2 or attribute["componentBytes"] != 4 or attribute["type"] != "VarType.Float":
                raise ValueError("Secondary UV must be a float2 post-VS varying")
            raw = (mesh_folder / "postvs_vertices.bin").read_bytes()
            stride = bundle["postVSStride"]
            uv = np.ndarray((len(raw) // stride, 2), dtype="<f4", buffer=raw,
                            offset=attribute["offset"], strides=(stride, 4))[bundle["sourceVertexIndices"]].copy()
            if not np.isfinite(uv).all():
                raise ValueError("Non-finite secondary UV data")
            binary.extend(b"\0" * (-len(binary) % 4))
            view = len(mesh["bufferViews"])
            mesh["bufferViews"].append({"buffer": 0, "byteOffset": len(binary), "byteLength": uv.nbytes, "target": 34962})
            accessor = len(mesh["accessors"])
            mesh["accessors"].append({"bufferView": view, "componentType": 5126, "count": len(uv), "type": "VEC2"})
            mesh["meshes"][0]["primitives"][index]["attributes"]["TEXCOORD_1"] = accessor
            binary.extend(uv.tobytes())
        albedo = texture_uri(choice["baseColorResource"])
        mesh["images"].append({"uri": albedo})
        mesh["textures"].append({"source": index, "sampler": 0})
        material = mesh["materials"][index]
        material["name"] = profile.get("displayName", "Surface_" + str(event))
        material["pbrMetallicRoughness"]["baseColorTexture"] = {"index": index}
        parameters = dict(profile.get("parameters", {}))
        shader = profile.get("shader", recipe.get("shader"))
        if not shader:
            raise ValueError("Missing an explicit shader for event " + str(event))
        material["extras"] = {"mikuShader": shader,
                              "mikuSurface": {"parameters": parameters}, "captureEvent": event}
        if profile.get("copyRenderState"):
            source_state = read_json(export / ("Bindings/EID_{}/bindings.json".format(event)))
            material["extras"]["mikuRenderState"] = captured_surface_state(source_state, profile.get("depthPrepass", True),
                profile.get("prepassStencilReference"), profile.get("translucencySortPriority", 0))
            if 'prepass' in profile:
                material['extras']['mikuRenderState']['prepass'] = profile['prepass']
        receipts.append({"event": event, "material": material["name"], "parameters": parameters})

    # Derive the captured camera basis instead of guessing character orientation.
    bindings = read_json(export / ("Bindings/EID_{}/bindings.json".format(recipe["cameraEvent"])))
    constants = next(value for value in bindings["constants"]["ShaderStage.Vertex"] if value["reflectionIndex"] == 0)
    camera_values = {value["name"]: value["value"] for value in read_json(export / constants["decodedPath"]) if "value" in value}
    projection = np.array(camera_values["_child2"]).reshape(4, 4)
    captured_fov = float(np.degrees(2.0 * np.arctan(1.0 / abs(projection[1, 1]))))
    view_projection = np.array(camera_values["_child8"]).reshape(4, 4)
    basis = np.array(camera_values["_child0"]).reshape(4, 4)[:3, :3].T
    frame_constants = next(value for value in bindings["constants"]["ShaderStage.Vertex"] if value["set"] == 0 and value["binding"] == 15)
    frame_values = {value["name"]: value.get("value") for value in read_json(export / frame_constants["decodedPath"])}
    projection_offset = (-2.0 * np.array(frame_values["_child9"])[2:4]).tolist()
    post_process = recipe.get("postProcessSettings", {})
    if post_process.get("antiAliasing") and post_process.get("temporalAA"):
        # Temporal sampling generates the camera jitter for each frame at runtime.
        projection_offset = [0.0, 0.0]
    near_clip = float(projection[3, 2] / (1.0 + projection[2, 2]))
    far_clip = float(projection[3, 2] / projection[2, 2])
    coordinates = []
    for choice in manifest["selection"]["draws"]:
        bundle = read_json(export / "Meshes" / ("EID_{}".format(choice["event"])) / "bundle.json")
        position = next(value for value in bundle["mesh"]["attributes"] if value["semantic"] == "POSITION")["canonical"]
        coordinates.append(np.fromfile(export / position["path"], dtype="<f4").reshape(-1, 3) @ basis.T)
    all_positions = np.concatenate(coordinates)
    minimum, maximum = all_positions.min(axis=0), all_positions.max(axis=0)
    offset = np.array([-(minimum[0] + maximum[0]) * 0.5, -minimum[1], -(minimum[2] + maximum[2]) * 0.5])
    matrix = np.eye(4)
    matrix[:3, :3] = basis
    matrix[:3, 3] = offset
    mesh["nodes"][0]["matrix"] = matrix.flatten(order="F").tolist()
    mesh["nodes"][0]["name"] = display_name
    mesh["extras"] = {"capture": {"sha256": manifest["captureSha256"], "frame": manifest["frame"],
        "pose": "static captured pose", "basisPolicy": "captured camera basis, feet on ground"}}
    mesh["buffers"][0]["byteLength"] = len(binary)
    (folder / (asset_name + ".bin")).write_bytes(binary)
    write_json(folder / (asset_name + ".gltf"), mesh)

    light = recipe["keyLight"]
    direction = basis @ np.array(light["direction"])
    height = float(maximum[1] - minimum[1])
    actors = [
        actor(display_name, staticMesh={"asset": (folder / (asset_name + ".gltf")).relative_to(content).as_posix()}),
        actor(recipe.get('keyLightName', 'Portrait key'), directionalLight={**light, "direction": direction.tolist()}),
        actor("Soft fill", directionalLight={"direction": [-0.65, 0.35, 0.75], "color": [0.68, 0.76, 1], "intensity": 0.12}),
        actor("Capture view", transform=transform(offset.tolist()), camera={"nearClip": near_clip, "farClip": far_clip,
            "verticalFovDegrees": captured_fov, "projectionOffset": projection_offset}),
        actor("Full body", transform=transform((0, height * 0.52, height * 2.8)), camera={"nearClip": 0.01, "farClip": 100, "verticalFovDegrees": 25}),
    ]
    map_path = (content / recipe["mapFile"]).resolve()
    if map_path.suffix.lower() != ".map" or not map_path.is_relative_to(content.resolve()):
        raise ValueError("Expected a .map file inside project Content")
    write_json(map_path, build_map(actors, recipe, project.parent, manifest["captureSha256"]))
    receipt = {"sourceCaptureSha256": manifest["captureSha256"], "frame": manifest["frame"], "materials": receipts,
        "textures": list(imported_textures.values()), "basis": matrix.tolist(),
        "sourceLighting": light,
        "limitations": ["The imported mesh is a static capture pose, without an original animation rig.",
                        "Transparent-layer coverage and secondary shadow groups are not fully matched.",
                        "Temporal history is generated by this renderer, not imported from the capture."]}
    write_json(recipe_path.parent / "ImportRecord.json", receipt)
    notice = (export / "SOURCE-NOTICE.md").read_text(encoding="utf-8").rsplit("\n\n", 1)[0]
    notice += "\n\n本目录为导入当前编辑器的本地研究副本，不属于引擎源码许可下的游戏资产包。导入配方与资源映射保存在项目的 `" + recipe_path.parent.relative_to(project.parent).as_posix() + "/`，完整原始导出仍保留在 `Build/Exports/`。\n"
    (folder / "MODEL-NOTICE.md").write_text(notice, encoding="utf-8")
    print(json.dumps({"map": str(map_path), "textures": len(imported_textures),
                      "materials": len(receipts), "height": height, "captureCamera": offset.tolist()}))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path)
    parser.add_argument("project", type=Path)
    parser.add_argument("--recipe", type=Path, required=True)
    arguments = parser.parse_args()
    prepare(arguments.export.resolve(), arguments.project.resolve(), arguments.recipe.resolve())
