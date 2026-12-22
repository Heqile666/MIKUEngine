"""Check character maps, replacement clips, and optionally every imported model and material."""
import argparse
import json
import math
import re
import struct
import subprocess
import tempfile
from pathlib import Path

from BuildScenes import entity


ROOT = Path(__file__).resolve().parents[2]
PROJECT = ROOT / "Projects/HatsuneMiku/HatsuneMiku.project"
CONTENT = PROJECT.parent / "Content"


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def check_alf_material(path):
    material = read(path)
    shader = material["shader"]
    assert shader.startswith(("Characters/Alf/Shaders/", "Shaders/Surfaces/Portrait/")), (path, shader)
    assert (CONTENT / shader).is_file(), (path, shader)
    if path.stem.endswith("C_Body01_B02"):
        assert shader == "Characters/Alf/Shaders/Generated/Stockings.hlsl"
        params = material["parameters"]
        assert params["SilkWidth"] == [1, 1.5]
        assert all(math.isclose(x, y, abs_tol=1e-6) for x, y in
                   zip(params["SilkTint"], [0.493806, 0.518408, 0.644346], strict=True))


def check_alf_outlines(path, model, expected):
    for slot in model["materials"]:
        ref = (path.parent / slot["extras"]["mikuMaterial"]).resolve(strict=True)
        assert ref.parent == (CONTENT / "Characters/Alf/Materials").resolve(), (path, ref)
        check_alf_material(ref)
    buffers = [(path.parent / b["uri"]).read_bytes() for b in model["buffers"]]

    def triangles(index):
        a = model["accessors"][index]
        view = model["bufferViews"][a["bufferView"]]
        assert a["type"] == "SCALAR" and a["count"] % 3 == 0
        start = view.get("byteOffset", 0) + a.get("byteOffset", 0)
        fmt = {5123: "<3H", 5125: "<3I"}[a["componentType"]]
        end = start + a["count"] // 3 * struct.calcsize(fmt)
        return struct.iter_unpack(fmt, memoryview(buffers[view["buffer"]])[start:end])

    count = 0
    for mesh in model["meshes"]:
        sections = {model["materials"][s["material"]]["name"]: s for s in mesh["primitives"]}
        for name, hull in sections.items():
            if not name.endswith("_Outline"):
                continue
            original = sections[name.removesuffix("_Outline")]
            assert original.get("targets") == hull.get("targets")
            for key in ("POSITION", "JOINTS_0", "WEIGHTS_0", "TEXCOORD_0"):
                assert original["attributes"][key] == hull["attributes"][key]
            attr = original["attributes"]
            assert hull["attributes"]["_CAPTURE_COLOR"] == attr.get("_CAPTURE_COLOR", attr.get("_UE_COLOR_0"))
            for (a, b, c), back in zip(triangles(original["indices"]), triangles(hull["indices"]), strict=True):
                assert back == (a, c, b)
            slot = model["materials"][hull["material"]]
            mat = read(path.parent / slot["extras"]["mikuMaterial"])
            assert "// @pass CartoonOutline" in (CONTENT / mat["shader"]).read_text(encoding="utf-8-sig")
            state = mat["renderState"]
            assert state["prepass"]["depthWrite"] and not state["depthWrite"] and state["depthCompare"] == "equal"
            assert not state["castsDirectionalShadow"] and not state["castsLocalShadow"]
            if name.endswith("Hair01_A02_Outline"):
                transmission = sections["BangsTransmission"]
                assert original["indices"] == transmission["indices"]
                assert original["attributes"] == transmission["attributes"]
                for draw, kind in ((original, "Bangs"), (transmission, "BangsTransmission"), (hull, "BangsOutline")):
                    uri = model["materials"][draw["material"]]["extras"]["mikuMaterial"]
                    actual = read(path.parent / uri)
                    reference = read(CONTENT / f"Characters/Feisi/Materials/{kind}.mat")
                    assert actual["renderState"] == reference["renderState"]
                    assert actual["shader"] == (reference["shader"] if draw is hull else "Characters/Alf/Shaders/Hair.hlsl")
            count += 1
    assert count == expected, (path, count)


def check_sword_skin(path, clip, sections):
    model = read(path)
    skin, = model["skins"]
    assert (path.parent / skin["extras"]["mikuSkeleton"]).resolve(strict=True) == (CONTENT / clip["skeleton"]).resolve(strict=True)
    names = [model["nodes"][j]["name"] for j in skin["joints"]]
    animated = {t["bone"] for t in clip["tracks"] if len(t["keys"]) > 1}
    slots = {model["materials"][s["material"]]["name"]: s["attributes"]
             for mesh in model["meshes"] for s in mesh["primitives"]}

    def stream(index, fmt):
        a = model["accessors"][index]
        v = model["bufferViews"][a["bufferView"]]
        assert a["type"] == "VEC4" and a["componentType"] == (5123 if fmt == "<4H" else 5126)
        with (path.parent / model["buffers"][v["buffer"]]["uri"]).open("rb") as file:
            file.seek(v.get("byteOffset", 0) + a.get("byteOffset", 0))
            return struct.iter_unpack(fmt, file.read(a["count"] * struct.calcsize(fmt)))

    for key in sections:
        attr = slots[key]
        assert attr == slots[key + "Outline"]
        joints, weights = stream(attr["JOINTS_0"], "<4H"), stream(attr["WEIGHTS_0"], "<4f")
        used = {names[j] for row, values in zip(joints, weights, strict=True) for j, w in zip(row, values) if w > 0}
        assert used and not used.intersection({"root", "component_root"})
        assert not any(n.startswith("sword0_") for n in used)
        assert len(used & animated) > 1, (key, used)


def inspect(name, scene):
    entities = scene["persistentLevel"]["entities"]
    leader, = [i for i, e in enumerate(entities) if "audioSource" in e["components"]]
    components = entities[leader]["components"]
    source = components["audioSource"]
    library = read(CONTENT / source["library"])
    assert source["clip"] in {c["id"] for c in library["clips"]}
    assert all((CONTENT / c["file"]).is_file() for c in library["clips"])
    rig = components["skeletalMesh"]
    mesh_path = CONTENT / rig["asset"]
    skin, = read(mesh_path)["skins"]
    skeleton = (mesh_path.parent / skin["extras"]["mikuSkeleton"]).resolve(strict=True)
    clip = read(CONTENT / rig["animation"]["clip"])
    assert (CONTENT / clip["skeleton"]).resolve(strict=True) == skeleton
    assert rig["animation"]["autoPlay"] and rig["animation"]["loop"]
    assert clip["duration"] > 0 and any(len(t["keys"]) > 1 for t in clip["tracks"])
    assert any("worldEnvironment" in e["components"] for e in entities)
    assert any(v["enabled"] and v["settings"]["postProcessMaterials"]
               for e in entities if (v := e["components"].get("postProcessVolume")))
    if name == "Alf":
        assert rig["boneRotationInputs"]["HeadRotation"] == "head"
        assert rig["bonePositionInputs"]["HeadPosition"] == "head"
        model = read(mesh_path)
        check_alf_outlines(mesh_path, model, 10)
        overrides = rig["slotOverrides"]
        for slot, part in (("C_Skin01_A", "Skin"), ("U_Face01_A", "Face"), ("U_Special01_A", "FaceDetails")):
            name_in_mesh = "MI_AlfDefault_" + slot
            assert name_in_mesh not in overrides
            mesh_slot, = [m for m in model["materials"] if m["name"] == name_in_mesh]
            asset = (mesh_path.parent / mesh_slot["extras"]["mikuMaterial"]).relative_to(CONTENT).as_posix()
            assert asset == f"Characters/Alf/Materials/{part}.mat"
            sections = [p for mesh in model["meshes"] for p in mesh["primitives"]
                        if model["materials"][p["material"]]["name"] == name_in_mesh]
            assert sections
            if part == "Skin":
                assert all({"_CAPTURE_COLOR", "_MATERIAL_DATA"} <= p["attributes"].keys() for p in sections)
            else:
                params = read(CONTENT / asset)["parameters"]
                assert params["SDFDirectionLocator"] == [9, 10, 20]
                assert params["FaceShadowAnchors"] == "Characters/Alf/Textures/Face_ShadowAnchors.dds"
                assert (CONTENT / params["FaceShadowAnchors"]).stat().st_size == 148 + 24 * 16
        spots = {e["name"] for e in entities if e["components"].get("spotLight", {}).get("intensity", 0) > 0}
        assert {"Portrait spotlight", "Cool side spot"} <= spots
        shapes = {n for mesh in model["meshes"] for n in mesh.get("extras", {}).get("targetNames", [])}
        curves = {t["target"]: t["keys"] for t in clip["morphTracks"]}
        assert len(curves) == 13 and curves.keys() <= shapes
        assert curves["Mouth_Neko02"][0]["weight"] == 1 and min(k["weight"] for k in curves["Mouth_Neko02"]) == 0
        for side in ("L", "R"):
            assert max(k["weight"] for k in curves["Eye_Close01_" + side]) == 1
        rifle, = [e["components"]["skeletalMesh"] for e in entities
                  if e.get("parent") == leader and "skeletalMesh" in e["components"]]
        path = CONTENT / rifle["asset"]
        check_alf_outlines(path, read(path), 3)
        weapon_skin, = read(path)["skins"]
        motion = read(CONTENT / rifle["animation"]["clip"])
        assert motion["tracks"] and motion["duration"] == clip["duration"]
        entrance = read(CONTENT / "Characters/Alf/Animations/ShowcaseEnter.anim")
        weapon_entrance = read(CONTENT / "Characters/Alf/Animations/ShowcaseEnterRifle.anim")
        assert entrance["skeleton"] == clip["skeleton"] and weapon_entrance["skeleton"] == motion["skeleton"]
        assert entrance["duration"] == weapon_entrance["duration"] and len(entrance["morphTracks"]) == 61
        assert {t["target"] for t in entrance["morphTracks"]} <= shapes
        assert (path.parent / weapon_skin["extras"]["mikuSkeleton"]).resolve(strict=True) == (CONTENT / motion["skeleton"]).resolve(strict=True)
        for mesh in (rig, rifle):
            assert mesh["animation"]["autoPlay"] and mesh["animation"]["loop"]
    if name == "Cinderella":
        assert rig["animation"]["clip"] == "Characters/Cinderella/Animations/Showcase.anim"
        hand, = [e for e in entities if e["components"].get("skeletalMesh", {}).get("asset") ==
                 "Characters/Cinderella/CinderellaHandSword-Skeletal.gltf"]
        mic, = [e for e in entities if e["components"].get("skeletalMesh", {}).get("asset") ==
                "Characters/Cinderella/Microphone/Microphone-Skeletal.gltf"]
        assert hand["parent"] == leader and not hand["visible"]
        assert mic["parent"] == leader and mic["visible"] and mic["components"]["skeletalMesh"]["followParentPose"]
        assert any(e["name"] == "Handheld close-up" and "camera" in e["components"] for e in entities)
        mic_path = CONTENT / mic["components"]["skeletalMesh"]["asset"]
        prop = read(mic_path)
        for slot in prop["materials"]:
            material = read(mic_path.parent / slot["extras"]["mikuMaterial"])
            assert material["shader"] == "Characters/Cinderella/Shaders/Gilding.hlsl"
            for key in ("BaseColorMap", "NormalMap", "SurfaceMasks", "HighlightMatCap"):
                assert (CONTENT / material["parameters"][key]).is_file()
        sword = hand["components"]["skeletalMesh"]
        playback = sword["animation"]
        assert playback["autoPlay"] and playback["loop"] and not sword.get("followParentPose")
        motion = read(CONTENT / playback["clip"])
        assert clip["duration"] == motion["duration"] == 8 and clip["sampleRate"] == motion["sampleRate"]
        rear, = [e for e in entities if e["components"].get("skeletalMesh", {}).get("asset") ==
                 "Characters/Cinderella/CinderellaSwords-Skeletal.gltf"]
        rear_rig = rear["components"]["skeletalMesh"]
        assert rear["visible"] and rear_rig["followParentPose"]
        check_sword_skin(CONTENT / rear_rig["asset"], clip, ("FloatingProps", "Chains"))
        check_sword_skin(CONTENT / sword["asset"], motion, ("HandProps",))
    if name == "Feisi":
        assert rig["animation"]["clip"] == "Characters/Feisi/Animations/Idle.anim"
    if name in ("Cinderella", "Feisi"):
        followers = [e for e in entities if e["components"].get("skeletalMesh", {}).get("followParentPose")]
        assert len(followers) == (3 if name == "Cinderella" else 1)
        for overlay in followers:
            assert overlay["parent"] == leader
            assert "animation" not in overlay["components"]["skeletalMesh"]
            path = CONTENT / overlay["components"]["skeletalMesh"]["asset"]
            overlay_skin, = read(path)["skins"]
            assert (path.parent / overlay_skin["extras"]["mikuSkeleton"]).resolve(strict=True) == skeleton
            assert skin["joints"] == overlay_skin["joints"]
    print(f"{name}: {len(skin['joints'])} joints, {len(library['clips'])} audio clips, {rig['animation']['clip']}", flush=True)
    return rig


def render(exe, path, target, frames):
    # The launcher rejects existing output paths. Publish only a complete
    # capture, so a failed second run leaves the last valid frame intact.
    with tempfile.TemporaryDirectory(dir=target.parent, prefix="Capture-") as directory:
        pending = Path(directory) / target.name
        text = capture_frame(exe, path, pending, target.with_suffix(".log"), frames)
        pending.replace(target)
        return text


def capture_frame(exe, path, target, log_path, frames):
    command = [exe, "--project", PROJECT, "--map", path.relative_to(CONTENT), "--frames", str(frames),
               "--fixed-fps", "60", "--frames-in-flight", "2", "--width", "1280", "--height", "720", "--capture", target]
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = subprocess.SW_HIDE
    with log_path.open("wb") as log:
        result = subprocess.run(command, cwd=ROOT, startupinfo=startup, stdout=log,
                                stderr=subprocess.STDOUT, timeout=180, check=False)
    text = log_path.read_text(encoding="utf-8", errors="replace")
    error = re.search(r"^.*\b(?:errors?|failed|failure|missing|invalid|cannot|could not|not found|unresolved|"
                      r"incompatible|fallback|fatal|exception|unavailable|does not exist|mismatch|unsupported)\b.*$",
                      text, re.I | re.M)
    if error:
        raise RuntimeError(f"{log_path}: {error.group(0)}")
    required = ("Scene load finished", f"({path.name})", "Frame captured:", f"Rendered {frames} frames")
    if (result.returncode or not target.is_file()
            or any(marker not in text for marker in required)):
        raise RuntimeError(f"Capture failed. Check {log_path}")
    with target.open("rb") as image:
        if image.read(8) != b"\x89PNG\r\n\x1a\n":
            raise RuntimeError(f"Invalid PNG: {target}")
    return text


# Test unused variants on the closest matching source geometry, without changing
# the glTF or its defaults. Keys are model stems and actual glTF slot names.
VARIANTS = {
    "Alf": {
        "Alf": {"MI_AlfDefault_C_Pupil01_A": "MI_AlfDefault_C_Pupil01_A_LOD"},
        "AlfShow": {"MI_AlfDefault_U_Pupil01_A": "MI_AlfDefault_U_Pupil01_A_LOD"},
        "SK_AlfDefault_C_Reactor01": {
            "MI_AlfDefault_C_Glass01_A02": "MI_AlfDefault_C_Glass01_A06",
            "MI_AlfDefault_C_Reactor01_A": "MI_AlfDefault_C_Reactor01_B",
        },
    },
    "Cinderella": {
        "Cinderella": {
            "MI_AshleyDefault_C_Pupil01_A": "MI_AshleyDefault_C_Pupil01_A_LOD",
            "MI_AshleyDefault_C_Body01_B02": "MI_AshleyDefault_C_Shoes01_A",
            "MI_AshleyDefault_C_Skin01_A": "MI_AshleyHurt_C_Skin01_A",
        },
        "CinderellaShow": {"MI_AshleyDefault_U_Pupil01_A": "MI_AshleyDefault_U_Pupil01_A_LOD"},
        "CinderellaWorld": {"MI_AshleyWorld_Pupil01_A": "MI_AshleyWorld_Pupil01_A_LOD"},
        "SK_AshleyDefault_C_PumpkinCar01": {
            "MI_AshleyDefault_C_PumpkinCar01_Low_A": "MI_AshleyDefault_C_PumpkinCar01_Low_Diss_A"},
        "SK_AshleyDefault_C_Sword01": {"MI_AshleyDefault_C_Sword01_A": "MI_AshleyDefault_C_Sword01_A_SFX"},
        "SK_AshleyDefault_C_Sword02": {"MI_AshleyDefault_C_Sword01_A": "MI_AshleyDefault_C_Sword01_Dissolve_A"},
        "SK_AshleyWorldNoAC_FoldedClothes01": {
            "MI_AshleyWorld_C_Body01_A": "MI_AshleyWorldNoAC_FoldedClothes01_A",
            "MI_AshleyWorld_C_Body01_B01": "MI_AshleyWorldNoAC_FoldedClothes01_B01",
            "MI_AshleyWorld_C_Hat01_A": "MI_AshleyWorldNoAC_FoldedHat01_A",
        },
    },
    "Feisi": {
        "Feisi": {
            "MI_FaessyDefault_C_Pupil01_A": "MI_FaessyDefault_C_Pupil01_A_LOD",
            "MI_FaessyDefault_C_Body01_A": "MI_FaessyDefault_C_Body01_C",
        },
        "FeisiShow": {"MI_FaessyDefault_U_Pupil01_A": "MI_FaessyDefault_U_Pupil01_A_LOD"},
    },
}
# model count, material count, non-default count in the imported character pack
EXPECTED = {"Alf": (7, 38, 4), "Cinderella": (21, 69, 11), "Feisi": (10, 24, 3)}


def model_cases(role):
    root = CONTENT / "Characters" / role / "Client"
    files = list(root.rglob("*.mat"))
    materials = {p.stem: p.relative_to(CONTENT).as_posix() for p in files}
    if len(materials) != len(files):
        raise ValueError(f"{role}: duplicate material names")
    if role == "Alf":
        for path in files:
            check_alf_material(path)
    models = {}
    defaults = set()
    for path in sorted(root.rglob("*.gltf")):
        model = read(path)
        primitives = [p for mesh in model["meshes"] for p in mesh["primitives"]]
        positions = [model["accessors"][p["attributes"]["POSITION"]] for p in primitives]
        lo = [min(p["min"][i] for p in positions) for i in range(3)]
        hi = [max(p["max"][i] for p in positions) for i in range(3)]
        slots = {}
        for i in sorted({p["material"] for p in primitives}):
            slot = model["materials"][i]
            ref = (path.parent / slot["extras"]["mikuMaterial"]).resolve(strict=True)
            key = ref.relative_to(CONTENT).as_posix()
            if key != materials[ref.stem] or slot["name"] in slots:
                raise ValueError(f"Invalid slot in {path}: {slot}")
            slots[slot["name"]] = key
            defaults.add(ref.stem)
        if path.stem in models or len(model["skins"]) != 1 or not slots:
            raise ValueError(f"Ambiguous or unskinned model: {path}")
        models[path.stem] = dict(asset=path.relative_to(CONTENT).as_posix(), slots=slots, bounds=(lo, hi))
    # These front-hair textures have low alpha at the tips. Treating that
    # channel as a cutout removes entire strands in both Default and Show.
    bangs = [ref for stem, ref in materials.items() if stem.endswith("_Hair01_A02")]
    if not bangs:
        raise ValueError(f"{role}: no front hair in imported materials")
    for ref in bangs:
        material = read(CONTENT / ref)
        if role == "Alf":
            state = material["renderState"]
            assert state["depthWrite"] and not state["depthPrepass"] and state["translucencySortPriority"] > 0
            for suffix in ("A01", "A02"):
                hair = read(CONTENT / materials[f"MI_AlfDefault_C_Hair01_{suffix}"])
                assert hair["shader"] == "Characters/Alf/Shaders/Hair.hlsl"
            for face in ("Face01_A", "Pupil01_A"):
                for part in ("C", "U"):
                    receiver = read(CONTENT / materials[f"MI_AlfDefault_{part}_{face}"])
                    assert receiver["renderState"]["customDepth"]["stencil"]["reference"] == 128
        if material.get("alphaMode", "OPAQUE") != ("BLEND" if role == "Alf" else "OPAQUE") or "alphaCutoff" in material:
            raise ValueError(f"Front hair must keep its full silhouette: {ref}")
    variants = VARIANTS[role]
    extras = {stem for edits in variants.values() for stem in edits.values()}
    if (len(models), len(materials), len(extras)) != EXPECTED[role] or materials.keys() - defaults != extras:
        raise ValueError(f"{role}: unexpected model/material coverage, unassigned: {sorted(materials.keys() - defaults)}")
    cases = [dict(model, overrides={}) for model in models.values()]
    for stem, overrides in variants.items():
        model = models[stem]
        if not overrides.keys() <= model["slots"].keys():
            raise ValueError(f"{stem}: missing slots {overrides.keys() - model['slots'].keys()}")
        cases.append(dict(model, overrides={slot: materials[key] for slot, key in overrides.items()}))
    return cases


def model_batch(cases):
    # Fit a separate instance in each cell. The range includes both tiny shell
    # casings and multi-metre weapon chains with origins well outside the mesh.
    rows = 1 if len(cases) <= 3 else 2
    columns = math.ceil(len(cases) / rows)
    cell = min(1., 16 / 9 * rows / columns)
    entities = [
        entity("Key", [0, 0, 0], directionalLight=dict(direction=[-.32, .65, .74], color=[1, .98, .97],
                                                      intensity=1.05, castsShadow=False)),
        entity("Batch", [0, 0, 7], camera=dict(nearClip=.01, farClip=100,
                                             verticalFovDegrees=math.degrees(2 * math.atan(rows * .54 / 7)))),
    ]
    for index, case in enumerate(cases):
        row, col = divmod(index, columns)
        count = min(columns, len(cases) - row * columns)
        center = [(col - (count - 1) / 2) * cell, ((rows - 1) / 2 - row) * cell, 0]
        lo, hi = case["bounds"]
        scale = cell * .8 / max(b - a for a, b in zip(lo, hi))
        position = [c - (a + b) * .5 * scale for c, a, b in zip(center, lo, hi)]
        transform = dict(position=position, rotationDegrees=[0, 0, 0], scale=[scale] * 3)
        mesh = {"asset": case["asset"]}
        if case["overrides"]:
            mesh["slotOverrides"] = {k: {"materialAsset": v} for k, v in case["overrides"].items()}
        label = f"{index + 1} {Path(case['asset']).stem}"
        entities.append(dict(name=label, visible=True, components=dict(transform=transform, skeletalMesh=mesh)))
    return {"version": 6, "persistentLevel": {"worldSettings": {"activeCamera": 1}, "entities": entities}}


def dependencies(cases):
    # Mesh import loads the defaults even when an instance overrides a slot.
    materials = {path for c in cases for path in (*c["slots"].values(), *c["overrides"].values())}
    shaders, textures = set(), set()
    for path in materials:
        material = read(CONTENT / path)
        shaders.add(material["shader"])
        textures.update(v for v in material.get("parameters", {}).values() if isinstance(v, str))
    for key in shaders | textures:
        if not (CONTENT / key).is_file():
            raise FileNotFoundError(key)
    return {"models": sorted({c["asset"] for c in cases}), "materials": sorted(materials),
            "shaders": sorted(shaders), "textures": sorted(textures)}


def check_uploads(log, assets):
    # Material registration is required for the world to commit; the engine
    # logs its inputs (mesh, pipeline, texture) rather than individual .mat files.
    events = set(re.findall(r"Asset load: (.+?) took [\d.]+ ms \((.+)\)", log))
    for kind, stages in {
        "models": ["Importing model", "Uploading mesh"],
        "shaders": ["Reading shader parameters", "Preparing shader (cache / compilation)", "Creating graphics pipeline"],
        "textures": ["Uploading texture / buffer"],
    }.items():
        for stage in stages:
            missing = [key for key in assets[kind] if (stage, key) not in events]
            if missing:
                raise RuntimeError(f"Missing '{stage}' in capture log: {missing}")


def check_all_models(exe, output, frames):
    report = []
    if exe:
        output.mkdir(exist_ok=True, parents=True)
        (output / "coverage.json").unlink(missing_ok=True)
    for role in VARIANTS:
        cases = model_cases(role)
        for i in range(0, len(cases), 6):
            batch = cases[i:i + 6]
            title = f"{role}-{1 + i // 6:02}"
            scene = model_batch(batch)
            assets = dependencies(batch)
            print(f"{title}: {len(batch)} instances, {len(assets['materials'])} materials", flush=True)
            if exe:
                with tempfile.TemporaryDirectory(dir=CONTENT / "Scenes", prefix="CharacterCheck-") as folder:
                    path = Path(folder) / (title + ".map")
                    path.write_text(json.dumps(scene, ensure_ascii=False), encoding="utf-8")
                    log = render(exe, path, output / (title + ".png"), frames)
                    check_uploads(log, assets)
            report.append(dict(batch=title, instances=batch, **assets))
    totals = {field: len({key for group in report for key in group[field]})
              for field in ("models", "materials", "shaders", "textures")}
    totals["overrides"] = sum(len(item["overrides"]) for group in report for item in group["instances"])
    if exe:
        (output / "coverage.json").write_text(json.dumps(dict(frames=frames, totals=totals, batches=report),
                                                         indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"All models: {totals}", flush=True)


def check_alf_views(exe, output):
    # Sample the same poses at 60 Hz, including both lids closing and a fast rifle turn.
    scene = read(CONTENT / "Scenes/Alf.map")
    level = scene["persistentLevel"]
    cameras = {entity["name"]: i for i, entity in enumerate(level["entities"])
               if "camera" in entity["components"]}
    rigs = {Path(rig["animation"]["clip"]).stem: rig["animation"]
            for entity in level["entities"] if (rig := entity["components"].get("skeletalMesh"))}
    assert cameras["Showcase"] == level["worldSettings"]["activeCamera"]
    output.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=CONTENT / "Scenes", prefix="CharacterCheck-") as folder:
        path = Path(folder) / "Alf.map"

        def view(label, camera, frame):
            level["worldSettings"]["activeCamera"] = cameras[camera]
            path.write_text(json.dumps(scene, ensure_ascii=False), encoding="utf-8")
            render(exe, path, output / (label + ".png"), frame)
            print(f"Alf {label}: {camera}, frame {frame}", flush=True)

        view("Match", "Showcase", 18)
        view("Portrait", "Portrait", 18)
        view("Blink", "Portrait", 12)
        view("Full", "Full body", 18)
        rigs["Showcase"]["clip"] = "Characters/Alf/Animations/ShowcaseEnter.anim"
        rigs["ShowcaseRifle"]["clip"] = "Characters/Alf/Animations/ShowcaseEnterRifle.anim"
        view("Aim", "Showcase", 72)
        view("Turn", "Showcase", 280)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--render", type=Path, help="Windows editor launcher to use for real frame captures")
    parser.add_argument("--output", type=Path, default=ROOT / "Build/Evidence/CharacterScenes")
    parser.add_argument("--clip", choices=["Idle", "Walk", "Run", "Attack"],
                        help="Also render the chosen clip on each portrait stage without separate showcase weapons")
    parser.add_argument("--frames", type=int, default=30)
    parser.add_argument("--alf-views", action="store_true",
                        help="Capture only Alf's showcase, portrait, blink, full body, aim and turn")
    parser.add_argument("--all-models", action="store_true",
                        help="Also check all Client models and materials, including non-default variants")
    args = parser.parse_args()
    if args.alf_views:
        if not args.render or args.all_models:
            parser.error("--alf-views requires --render and cannot be combined with --all-models")
        inspect("Alf", read(CONTENT / "Scenes/Alf.map"))
        check_alf_views(args.render.resolve(), args.output.resolve())
        return
    if args.frames < 1:
        parser.error("--frames must be positive")
    for name in ("Alf", "Cinderella", "Feisi"):
        path = CONTENT / "Scenes" / (name + ".map")
        scene = read(path)
        rig = inspect(name, scene)
        if not args.render:
            continue
        output = args.output.resolve()
        output.mkdir(exist_ok=True, parents=True)
        render(args.render.resolve(), path, output / (name + ".png"), args.frames)
        if args.clip and Path(rig["animation"]["clip"]).stem != args.clip:
            rig["animation"]["clip"] = f"Characters/{name}/Animations/{args.clip}.anim"
            for item in scene["persistentLevel"]["entities"]:
                if item["components"].get("skeletalMesh", {}).get("asset") in (
                        "Characters/Alf/RiflePortrait.gltf", "Characters/Cinderella/CinderellaHandSword-Skeletal.gltf",
                        "Characters/Cinderella/CinderellaSwords-Skeletal.gltf"):
                    item["visible"] = False
            # The editor accepts only Content-relative maps. Never modify an existing map for a test.
            with tempfile.TemporaryDirectory(dir=path.parent, prefix="CharacterCheck-") as folder:
                test_path = Path(folder) / (name + ".map")
                test_path.write_text(json.dumps(scene, ensure_ascii=False), encoding="utf-8")
                render(args.render.resolve(), test_path, output / f"{name}-{args.clip}.png", args.frames)
    if args.all_models:
        check_all_models(args.render.resolve() if args.render else None, args.output.resolve() / "AllModels", args.frames)


if __name__ == "__main__":
    main()
