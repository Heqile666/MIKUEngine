"""Copy hidden, single-link PMX deformation constraints to a matching glTF skin.

Requires pymeshio==3.0.1. Run with --model Character.pmx --target Character.gltf.
Visible animation controllers and their IK switches belong to the motion baker.
"""
import argparse
import json
import os
from collections import Counter
from pathlib import Path
from tempfile import NamedTemporaryFile


def ancestors(index, parents):
    result = set()
    while index in parents:
        index = parents[index]
        if index in result:
            raise ValueError("Cyclic skeleton hierarchy")
        result.add(index)
    return result


def extract(model, document):
    if len(document["skins"]) != 1:
        raise ValueError("Expected one glTF skin")
    skin = document["skins"][0]
    nodes = document["nodes"]
    joints = {nodes[index]["name"]: index for index in skin["joints"]}
    counts = Counter(nodes[index]["name"] for index in skin["joints"])
    parents = {child: index for index, node in enumerate(nodes) for child in node.get("children", [])}
    bones = model.bones
    source_parents = {index: bone.parent_index for index, bone in enumerate(bones) if bone.parent_index >= 0}
    # Within a deformation layer PMX evaluates bones in file order.
    ordered = sorted(enumerate(bones), key=lambda pair: (pair[1].layer, pair[0]))
    result = []
    for target, controller in ordered:
        ik = controller.ik
        if not ik or controller.getVisibleFlag() or controller.getManipulatable() or controller.getAfterPhysicsDeformFlag():
            continue
        if len(ik.link) != 1 or ik.link[0].limit_angle:
            continue
        joint, effector = ik.link[0].bone_index, ik.target_index
        if not (0 <= joint < len(bones) and 0 <= effector < len(bones)):
            raise ValueError(f"Invalid bone index on {controller.name}")
        if bones[joint].getFixedAxisFlag() or bones[effector].parent_index != joint:
            continue
        if joint == target or joint in ancestors(target, source_parents) or target in ancestors(joint, source_parents):
            continue
        names = {"joint": bones[joint].name, "effector": bones[effector].name, "target": controller.name}
        if any(counts[name] != 1 for name in names.values()):
            raise ValueError(f"The glTF skin must contain one joint named for each member of {names}")
        j, e, t = (joints[names[key]] for key in ("joint", "effector", "target"))
        if parents.get(e) != j or j in ancestors(t, parents) or t in ancestors(j, parents):
            raise ValueError(f"Incompatible glTF hierarchy for {controller.name}")
        result.append(names)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--model", type=Path, required=True)
    parser.add_argument("--target", type=Path, required=True, help="Existing .gltf to update in place")
    args = parser.parse_args()
    if args.target.suffix.lower() != ".gltf":
        parser.error("Expected a JSON .gltf target")
    try:
        from pymeshio.pmx import reader
    except ImportError:
        parser.exit(1, "Install the offline converter dependency with python -m pip install pymeshio==3.0.1\n")
    with args.model.open("rb") as source:
        model = reader.read(source)
    original = args.target.read_bytes()
    document = json.loads(original)
    constraints = extract(model, document)
    extras = document["skins"][0].setdefault("extras", {})
    if extras.get("mikuSingleLinkIK") != constraints:
        extras["mikuSingleLinkIK"] = constraints
        newline = "\r\n" if b"\r\n" in original else "\n"
        temporary = None
        try:
            with NamedTemporaryFile(mode="w", encoding="utf-8", newline=newline, dir=args.target.parent, delete=False) as out:
                temporary = Path(out.name)
                json.dump(document, out, indent=2, ensure_ascii=False)
                out.write("\n")
            os.replace(temporary, args.target)
        finally:
            if temporary:
                temporary.unlink(missing_ok=True)
    print(f"{len(constraints)} deformation constraints on {args.target.name}")


if __name__ == "__main__":
    main()
