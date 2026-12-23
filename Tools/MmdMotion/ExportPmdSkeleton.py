"""Export PMD bones, IK and morph counts to a Bones.json sidecar."""
import argparse
import json
import os
from pathlib import Path


def text(value):
    return value.split(b"\0", 1)[0].decode("cp932", "replace") if isinstance(value, bytes) else value


def morph_summary(morph):
    # pymeshio 3.0.1 populates the two arrays but leaves Morph.vertex_count at zero.
    count = len(morph.indices)
    if count != len(morph.pos_list):
        raise ValueError(f"Unequal index and offset counts in morph {text(morph.name)!r}")
    return dict(name=text(morph.name), kind=morph.type, vertex_count=count)


def skeleton(model, source):
    bones = []
    for index, bone in enumerate(model.bones):
        parent = -1 if bone.parent_index == 0xffff else bone.parent_index
        if not -1 <= parent < len(model.bones):
            raise ValueError(f"Invalid parent of bone {index}")
        bones.append(dict(index=index, name=text(bone.name), parent_index=parent,
                          tail_index=bone.tail_index, type=bone.type, ik_index=bone.ik_index,
                          pos=[bone.pos.x, bone.pos.y, bone.pos.z]))
    ik = [dict(index=c.index, target=c.target, iterations=c.iterations,
               weight=c.weight, children=list(c.children)) for c in model.ik_list]
    # Type zero is the PMD reference vertex table, not an animated expression.
    morphs = [morph_summary(m) for m in model.morphs if m.type != 0]
    return dict(model=text(model.name), source=source,
                coordinates="PMD original, Y up, model-space rest positions, indices start at 0, parent -1 is root",
                bones=bones, IK=ik, morphs=morphs)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--model", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    try:
        from pymeshio.pmd import reader
    except ImportError:
        parser.exit(1, "Install pymeshio==3.0.1 to read PMD files.\n")
    model, output = args.model.resolve(), args.output.resolve()
    if model.suffix.lower() != ".pmd" or output.suffix.lower() != ".json":
        parser.error("Expected a .pmd source and a .json output")
    data = skeleton(reader.read_from_file(str(model)), Path(os.path.relpath(model, output.parent)).as_posix())
    payload = (json.dumps(data, ensure_ascii=False, indent=2, allow_nan=False) + "\n").encode("utf-8")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(payload)


if __name__ == "__main__":
    main()
