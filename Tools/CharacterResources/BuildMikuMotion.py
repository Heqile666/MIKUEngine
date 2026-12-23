"""Make an optional animated copy of the sectioned Miku stage using the existing Breath You rig."""
import argparse
import json
from pathlib import Path


CONTENT = Path(__file__).resolve().parents[2] / "Projects/HatsuneMiku/Content"
STATIC = "Characters/BreathYou/BreathYou.gltf"
RIG = "Characters/BreathYou/BreathYou-Skeletal.gltf"
PRESET = "Characters/BreathYou/BreathYou-Skeletal.secondarymotion"


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def require(ok, message):
    if not ok:
        raise ValueError(message)


def shared_accessor(model, index):
    """Compare the exact byte ranges of indices and UVs in the shared geometry file."""
    accessor = model["accessors"][index]
    view = model["bufferViews"][accessor["bufferView"]]
    buffer = model["buffers"][view["buffer"]]
    path = (CONTENT / STATIC).parent / buffer["uri"]
    require(path.stat().st_size >= view.get("byteOffset", 0) + view["byteLength"], f"Truncated {path}")
    return buffer["uri"], view, accessor


def validate_sections(entities, clip):
    static, rig = read(CONTENT / STATIC), read(CONTENT / RIG)
    for key in ("materials", "textures", "images"):
        require(static[key] == rig[key], f"Different {key} on the two meshes")
    require(len(rig["skins"]) == len(rig["meshes"]) == 1, "Expected the single Breath You skin")
    skin = rig["skins"][0]
    skeleton = (CONTENT / RIG).parent / skin["extras"]["mikuSkeleton"]
    skeleton_key = skeleton.relative_to(CONTENT).as_posix()
    bones = read(skeleton)["bones"]
    names = {rig["nodes"][j]["name"] for j in skin["joints"]}
    require(len(names) == len(bones) == 403 and names == {b["name"] for b in bones}, "Wrong rig")
    require(read(CONTENT / PRESET)["skeleton"] == skeleton_key, "Wrong preset skeleton")
    if clip:
        require(read(CONTENT / clip)["skeleton"] == skeleton_key, "Wrong animation skeleton")

    source = [p for m in static["meshes"] for p in m["primitives"]]
    target = rig["meshes"][0]["primitives"]
    require(len(source) == len(target) == len(entities) == 14, "Expected all 14 Miku sections")
    triangles = 0
    for i, (entity, original, skinned) in enumerate(zip(entities, source, target)):
        # A single skin cannot preserve independently transformed, hidden or overridden sections.
        components = entity["components"]
        require(entity["visible"] and set(entity) == {"name", "visible", "components"} and
                set(components) == {"transform", "staticMesh"} and
                components["transform"] == entities[0]["components"]["transform"] and
                components["staticMesh"] == {"asset": STATIC, "sectionIndex": i},
                f"Section {i} has per-entity edits. Reconcile these before combining sections")
        slot = original["material"]
        require(slot == skinned["material"], f"Section {i} uses a different material")
        material = rig["materials"][slot]
        material_path = (CONTENT / RIG).parent / material["extras"]["mikuMaterial"]
        require((CONTENT / read(material_path)["shader"]).is_file(), f"Missing shader for {material_path}")
        attributes = skinned["attributes"]
        require({"JOINTS_0", "WEIGHTS_0", "_MIKU_SDEF_C", "_MIKU_SDEF_R0", "_MIKU_SDEF_R1"} <= attributes.keys(),
                f"Section {i} lacks skinning data")
        require(shared_accessor(static, original["indices"]) == shared_accessor(rig, skinned["indices"]) and
                shared_accessor(static, original["attributes"]["TEXCOORD_0"]) ==
                shared_accessor(rig, attributes["TEXCOORD_0"]), f"Section {i} topology or UV mismatch")
        count = rig["accessors"][skinned["indices"]]["count"]
        require(count % 3 == 0, f"Invalid triangles in section {i}")
        triangles += count // 3
        print(f'{i:2}  {material["name"]:18} {slot:2}  {material_path.name:20} {count // 3:6} triangles')
    print(f"{len(bones)} bones, {triangles} triangles, {len(target)} sections")


def build(clip, camera, motion):
    scene = read(CONTENT / "Scenes/Miku.map")
    level = scene["persistentLevel"]
    entities = level["entities"]
    sections = [e for e in entities if "staticMesh" in e["components"]]
    remaining = [e for e in entities if "staticMesh" not in e["components"]]
    require(entities == sections + remaining and all("parent" not in e for e in remaining),
            "Expected the original unparented Miku stage")
    validate_sections(sections, clip)
    mesh = {"asset": RIG}
    if motion:
        mesh["secondaryMotion"] = {"asset": PRESET, "enabled": True}
    if clip:
        mesh["animation"] = {"clip": clip, "autoPlay": True, "loop": True}
    actor = {"name": "Miku · Breath You", "visible": True,
             "components": {"transform": sections[0]["components"]["transform"], "skeletalMesh": mesh}}
    old_camera = entities[level["worldSettings"]["activeCamera"]]
    views = [e for e in remaining if "camera" in e["components"]]
    view = next((e for e in views if e["name"] == camera), None) if camera else old_camera
    require(view in views, "No matching camera")
    level["entities"] = [actor, *remaining]
    level["worldSettings"]["activeCamera"] = level["entities"].index(view)
    return scene


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--clip", choices=("WeightShift", "Wave", "none"), default="WeightShift")
    parser.add_argument("--camera", choices=("Portrait", "Three-quarter"), help="Defaults to the original camera")
    parser.add_argument("--no-motion", action="store_true", help="Use the skin without secondary motion")
    destination = parser.add_mutually_exclusive_group()
    destination.add_argument("--output", type=Path, default=CONTENT / "Scenes/MikuMotion.map")
    destination.add_argument("--check", action="store_true", help="Validate only")
    args = parser.parse_args()
    try:
        clip = None if args.clip == "none" else f"Animations/{args.clip}.anim"
        scene = build(clip, args.camera, not args.no_motion)
        if not args.check:
            require(args.output.suffix == ".map", "Output must be a .map file")
            data = json.dumps(scene, indent=2, ensure_ascii=False) + "\n"
            args.output.parent.mkdir(parents=True, exist_ok=True)
            with args.output.open("x", encoding="utf-8", newline="\n") as out:
                out.write(data)
            print(f"Wrote {args.output.name}")
    except (OSError, KeyError, IndexError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
