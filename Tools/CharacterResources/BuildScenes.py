"""Bind the animated skeletal meshes directly to their lit portrait stages."""
import argparse
import json
from pathlib import Path

from AlfLighting import apply_lighting


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def save(path, data):
    path.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")


def voice(content, name):
    library = f"Characters/{name}/Audio/{name}.voices"
    clips = read(content / library)["clips"]
    default = next((c for c in clips if c["locale"] == "Chinese" and c["name"] == "Greeting"), clips[0])
    return {"library": library, "clip": default["id"], "volume": 0.8, "loop": False, "autoplay": False}


def entity(name, position, **components):
    transform = {"position": position, "rotationDegrees": [0, 0, 0], "scale": [1, 1, 1]}
    return {"name": name, "visible": True, "components": {"transform": transform, **components}}


def alf_stage(content):
    """Reconstruct the attribute screen with the shared shore and painted panels."""

    def showcase(model, animation):
        mesh = f"Characters/Alf/{model}.gltf"
        clip = f"Characters/Alf/Animations/{animation}.anim"
        for path in (mesh, clip):
            if not (content / path).is_file():
                raise FileNotFoundError(path)
        # Keep the probe and the lighting response of this set out of the imported materials.
        overrides = {}
        for slot in read(content / mesh)["materials"]:
            material = read((content / mesh).parent / slot["extras"]["mikuMaterial"])
            shader = Path(material["shader"]).stem
            if shader == "Hair":
                overrides[slot["name"]] = {"shaderParameters": {
                    "AmbientStrength": 0.50, "DiffuseStrength": 0.22}}
                continue
            if shader not in ("Cloth", "Weapon"):
                continue
            params = {
                "ReflectionCube": "Environments/FeisiStage/Textures/FeisiProbe.dds",
                "EnvironmentBRDF": "Environments/FeisiStage/Textures/Water_EnvironmentBRDF.dds",
                "ReflectionCenter": [0, 0.8, 0], "ProbeStrength": 0.88, "RimStrength": 0.23, "DiffuseStrength": 0.34,
                "FogStrength": 1, "FogHeight": 0.00405123,
            }
            if shader == "Weapon":
                params.update(ProbeStrength=0.80, RimStrength=0.12, DiffuseStrength=0.23, MetalHighlight=0.29)
            elif "ShadeTint" not in material["parameters"]:
                params.update(ShadeTint=[0.69, 0.62, 0.74], AmbientStrength=0.62)
            overrides[slot["name"]] = {"shaderParameters": params}
        return {"asset": mesh, "slotOverrides": overrides,
                "animation": {"clip": clip, "autoPlay": True, "loop": True}}

    main = entity("阿芙", [0, 0, 0], skeletalMesh=showcase("AlfPortrait", "Showcase"),
                  audioSource=voice(content, "Alf"))
    main["components"]["skeletalMesh"]["boneRotationInputs"] = {"HeadRotation": "head"}
    main["components"]["skeletalMesh"]["bonePositionInputs"] = {"HeadPosition": "head"}
    rifle = entity("Rifle", [0, 0, 0], skeletalMesh=showcase("RiflePortrait", "ShowcaseRifle"))
    rifle["parent"] = 0

    def camera(label, x, y, z, fov):
        return entity(label, [x, y, z], camera={"nearClip": 0.02, "farClip": 180,
                      "verticalFovDegrees": fov, "infiniteFarPlane": True})

    def stage_mesh(label, asset):
        return entity(label, [0, 0, 0], staticMesh={"asset": f"Environments/FeisiStage/{asset}.gltf",
                      "includeInSceneBounds": False, "castsShadow": False})

    shore = stage_mesh("Shore and water", "FeisiStage")
    shore["components"]["staticMesh"]["slotOverrides"] = {
        "StageFloor": {"shaderParameters": {"KeyLightWeight": 1, "SkyIntensity": [2.15, 2.08, 2.10],
                                            "SandTint": [1.38, 1.38, 1.50], "NormalStrength": 3.6}}
    }
    sky = stage_mesh("Night sky", "FeisiSky")
    sky["parent"] = 4
    backdrop = stage_mesh("Backdrop panels", "FeisiBackdrop")
    backdrop["parent"] = 4
    backdrop["components"]["transform"]["position"] = [-0.093, -0.066, -0.048]
    backdrop["components"]["staticMesh"]["slotOverrides"] = {
        "PaintedPanel": {"shaderParameters": {"PanelTint": [0.55, 0.55, 0.55]}},
        "MoonColumn": {"shaderParameters": {"PanelTint": [0.39, 0.39, 0.39]}}}
    # Keep the particles in world space while the camera orbits the character.
    sky["components"]["staticMesh"]["slotOverrides"] = {
        slot: {"visible": False} for slot in ("SkyParticlesB", "SkyParticlesE", "SkyParticlesF")}
    particles = []
    stage = read(content / "Scenes/Feisi.map")["persistentLevel"]["entities"]
    for item in stage:
        if item["components"].get("staticMesh", {}).get("asset") in (
                "Effects/SkyFrame.gltf", "Effects/SkyDisc.gltf", "Effects/SkyFragment.gltf"):
            item["parent"] = 4
            particles.append(item)
    # Keep the shadow atlas and the two spot response models paired with the materials.
    lights = {e["name"]: e for e in stage if "directionalLight" in e["components"] or "spotLight" in e["components"]}
    lights["Character key"]["parent"] = 0
    side, = [e for e in read(content / "Scenes/Cinderella.map")["persistentLevel"]["entities"]
             if e["name"] == "Warm side spot"]
    environment, = [e["components"]["worldEnvironment"] for e in stage if "worldEnvironment" in e["components"]]
    post = {
        "enabled": True, "unbound": True, "priority": 0, "blendWeight": 1, "blendRadius": 0, "halfExtent": [5, 5, 5],
        "settings": {"toneMapping": True, "exposure": 1, "bloomIntensity": 0.128, "bloomThreshold": 0.54,
                     "bloomKnee": 0.5, "bloomScatter": 0.77, "bloomMipCount": 6, "outlineWidth": 0,
                     "antiAliasing": True, "temporalAA": {"historyWeight": 0.78, "varianceGamma": 0.8,
                                                         "depthThreshold": 0.01, "sampleCount": 8, "renderScale": 1},
                     "postProcessMaterials": [{"material": "Materials/PostProcess/AlfPortraitFilm.mat",
                                               "enabled": True, "blendWeight": 1.0}]},
    }
    view = camera("Showcase", -0.30339, 0.99687, 1.74706, 38.371124)
    view["components"]["transform"]["rotationDegrees"] = [2.739, 0, 0]
    entities = [main, view, camera("Full body", 0, 0.77, 4.15, 25),
                camera("Portrait", -0.025, 1.245, 1.24, 26), shore, sky,
                lights["Character key"], lights["Moonlight"], lights["Portrait spotlight"],
                entity("Night environment", [0, 0, 0], worldEnvironment=environment),
                entity("Post Process Volume", [0, 0, 0], postProcessVolume=post),
                side, rifle, backdrop, *particles]
    apply_lighting(entities)
    return {"version": 6, "persistentLevel": {"worldSettings": {"activeCamera": 1}, "entities": entities}}


def build(content):
    # Alf is regenerated from scratch. Retain any per-rig tuning saved in the editor,
    # as the in-place updates below already do for the other two characters.
    alf_path = content / "Scenes/Alf.map"
    alf = alf_stage(content)
    if alf_path.is_file():
        previous = {}
        for item in read(alf_path)["persistentLevel"]["entities"]:
            rig = item["components"].get("skeletalMesh", {})
            if "secondaryMotion" in rig:
                previous.setdefault(rig["asset"], rig["secondaryMotion"])
        for item in alf["persistentLevel"]["entities"]:
            rig = item["components"].get("skeletalMesh", {})
            if rig.get("asset") in previous:
                rig["secondaryMotion"] = previous[rig["asset"]]
    save(alf_path, alf)
    for name in ("Cinderella", "Feisi"):
        path = content / "Scenes" / (name + ".map")
        scene = read(path)
        entities = scene["persistentLevel"]["entities"]
        action = "Showcase" if name == "Cinderella" else "Idle"
        clip = f"Characters/{name}/Animations/{action}.anim"
        if not (content / clip).is_file():
            raise FileNotFoundError(clip)
        for suffix in ("", "Effects"):
            stem = f"Characters/{name}/{name}{suffix}"
            path_key = stem + "-Skeletal.gltf"
            if not (content / path_key).is_file():
                raise FileNotFoundError("Run SkinPortraits.py first")
            index, entity_data = next((i, e) for i, e in enumerate(entities)
                                      if any(e["components"].get(k, {}).get("asset") in (stem + ".gltf", path_key)
                                             for k in ("staticMesh", "skeletalMesh")))
            parts = entity_data["components"]
            if "staticMesh" in parts:
                parts["skeletalMesh"] = parts.pop("staticMesh")
            rig = parts["skeletalMesh"]
            rig["asset"] = path_key
            if not suffix:
                leader = index
                parts.setdefault("audioSource", voice(content, name))
                rig["animation"] = {"clip": clip, "autoPlay": True, "loop": True}
            else:
                entity_data["parent"] = leader
                rig.pop("animation", None)
                rig["followParentPose"] = True
        if name == "Cinderella":
            # Sword02 is keyed in the same sequence space, including wrist
            # movement. Sword01 uses the exact same pose as Body.
            motion = "Characters/Cinderella/Animations/ShowcaseSword.anim"
            if not (content / motion).is_file():
                raise FileNotFoundError(motion)
            for suffix, label in (("HandSword", "Hand sword"), ("Swords", "Floating swords and chains")):
                asset = f"Characters/Cinderella/Cinderella{suffix}-Skeletal.gltf"
                if not (content / asset).is_file():
                    raise FileNotFoundError(asset)
                weapon = next((e for e in entities if e["components"].get("skeletalMesh", {}).get("asset") == asset), None)
                if weapon is None:
                    weapon = entity(label, [0, 0, 0], skeletalMesh={"asset": asset})
                    entities.append(weapon)
                weapon["parent"] = leader
                rig = weapon["components"]["skeletalMesh"]
                if suffix == "HandSword":
                    rig["animation"] = {"clip": motion, "autoPlay": True, "loop": True}
                else:
                    rig["followParentPose"] = True
        save(path, scene)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--content", type=Path, default=Path("Projects/HatsuneMiku/Content"))
    build(parser.parse_args().content)
