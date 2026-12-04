"""Check the imported fixture in the target skeleton's space. Requires NumPy."""
import argparse
from bisect import bisect_right
import json
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory
import numpy as np


def matrix(translation, quaternion):
    x, y, z, w = quaternion / np.linalg.norm(quaternion)
    return np.array([
        [1 - 2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w), translation[0]],
        [2*(x*y+z*w), 1 - 2*(x*x+z*z), 2*(y*z-x*w), translation[1]],
        [2*(x*z-y*w), 2*(y*z+x*w), 1 - 2*(x*x+y*y), translation[2]],
        [0, 0, 0, 1],
    ])


def sample(keys, time):
    upper = bisect_right(keys, time, key=lambda key: key["time"])
    a = keys[max(0, upper - 1)]
    b = keys[min(len(keys) - 1, upper)]
    t = (time - a["time"]) / (b["time"] - a["time"]) if b["time"] > a["time"] else 0
    p = (1 - t)*np.array(a["translation"]) + t*np.array(b["translation"])
    qa, qb = np.array(a["rotation"]), np.array(b["rotation"])
    if np.dot(qa, qb) < 0:
        qb = -qb
    angle = np.arccos(np.clip(np.dot(qa, qb), -1, 1))
    if angle > 1e-4:
        q = (np.sin((1-t)*angle)*qa + np.sin(t*angle)*qb) / np.sin(angle)
    else:
        q = (1-t)*qa + t*qb
    return matrix(p, q)


def verify(mesh, animation):
    clip = json.loads(animation.read_text(encoding="utf-8"))
    nodes = json.loads(mesh.read_text(encoding="utf-8"))["nodes"]
    parents = {child: i for i, node in enumerate(nodes) for child in node.get("children", [])}
    tracks = {track["bone"]: track["keys"] for track in clip["tracks"]}
    names = {node["name"]: i for i, node in enumerate(nodes)}

    def world_transforms(time):
        globals_ = {}

        def visit(i):
            if i not in globals_:
                node = nodes[i]
                local = np.array(node.get("matrix", np.identity(4))).reshape((4, 4)).T
                if node["name"] in tracks:
                    local = local @ sample(tracks[node["name"]], time)
                globals_[i] = visit(parents[i]) @ local if i in parents else local
            return globals_[i]
        return {name: visit(names[name])[:3, 3] for name in ("右足首", "左足首", "左足ＩＫ", "センター")}

    assert clip["duration"] == 2.0
    assert clip["constraintsBaked"] is True
    neutral = world_transforms(0)
    poses = [world_transforms(t / 60) for t in range(121)]
    support_drift = max(np.linalg.norm(pose["右足首"] - neutral["右足首"]) for pose in poses)
    swing_error = max(np.linalg.norm(pose["左足首"] - pose["左足ＩＫ"]) for pose in poses)
    swing_lift = max(pose["左足首"][1] - neutral["左足首"][1] for pose in poses)
    center_travel = max(np.linalg.norm(pose["センター"] - neutral["センター"]) for pose in poses)
    # This fixture's first VMD arm key is the same 25° rotation baked into the target's bind.
    # The exporter must remove that rotation from its delta, or the upper arm turns twice.
    arm_delta = sample(tracks["左腕"], 0)[:3, :3]
    assert np.allclose(arm_delta, np.eye(3), atol=1e-5), "The standing arm pose was applied twice"
    assert support_drift < .003 and swing_error < .003, (support_drift, swing_error)
    assert swing_lift > .05 and center_travel > .05, (swing_lift, center_travel)
    for bone in neutral:
        assert np.allclose(poses[-1][bone], neutral[bone], atol=.0005), bone
    print(f"121 samples: planted ankle drift {support_drift*1000:.2f} mm; "
          f"swing ankle/IK error {swing_error*1000:.2f} mm; foot lift {swing_lift*100:.2f} cm; "
          f"center travel {center_travel*100:.2f} cm; arm bind and loop verified.")


def verify_import(importer, model, motion, target):
    # Keep temporary assets on the same writable volume as the explicit test output.
    with TemporaryDirectory(dir=Path.cwd()) as folder:
        root = Path(folder)
        output = root / "再生テスト.anim"
        def run(pmx, vmd, gltf, success, *options):
            before = output.read_bytes() if output.exists() else None
            result = subprocess.run([importer, "--model", pmx, "--motion", vmd, "--target", gltf,
                                     "--output", output, *options], capture_output=True, timeout=30)
            assert (result.returncode == 0) == success, result.stderr
            if not success:
                assert output.read_bytes() == before, "A failed import changed the existing animation"
                return None
            return json.loads(output.read_bytes())

        initial = run(model, motion, target, True)
        verify(target, output)
        baseline = output.read_bytes()
        run(model, motion, target, True)
        assert output.read_bytes() == baseline, "Baking identical sources changed the output"
        # Package the actual geometry, skin and joint hierarchy in a binary glTF.
        glb = root / "Character.glb"
        document = json.loads(target.read_text("utf8"))
        payload = bytearray()
        offsets = []
        for buffer in document["buffers"]:
            offsets.append(len(payload))
            payload.extend((target.parent / buffer["uri"]).read_bytes())
            payload.extend(bytes(-len(payload) % 4))
        for view in document["bufferViews"]:
            view["byteOffset"] = offsets[view["buffer"]] + view.get("byteOffset", 0)
            view["buffer"] = 0
        for image in document.get("images", []):
            if "uri" in image:
                path = target.parent / image.pop("uri")
                picture = path.read_bytes()
                image.update(mimeType={"png": "image/png", "jpg": "image/jpeg", "jpeg": "image/jpeg"}[path.suffix[1:].lower()],
                             bufferView=len(document["bufferViews"]))
                document["bufferViews"].append({"buffer": 0, "byteOffset": len(payload), "byteLength": len(picture)})
                payload.extend(picture)
                payload.extend(bytes(-len(payload) % 4))
        document["buffers"] = [{"byteLength": len(payload)}]
        metadata = json.dumps(document, ensure_ascii=False).encode("utf8")
        metadata += b" " * (-len(metadata) % 4)
        chunks = struct.pack("<I4s", len(metadata), b"JSON") + metadata + struct.pack("<I4s", len(payload), b"BIN\0") + payload
        glb.write_bytes(struct.pack("<4sII", b"glTF", 2, 12 + len(chunks)) + chunks)
        alternate = run(model, motion, glb, True)
        assert initial["tracks"] == alternate["tracks"] and initial["importSource"] != alternate["importSource"]
        assert Path(alternate["importSource"]["targetMesh"]) == glb

        # Author with nonstandard content names, move the project, then reimport using only the saved recipe.
        project = root / "Original"
        content = project / "Art"
        content.mkdir(parents=True)
        (project / "Source").mkdir()
        source_model, source_motion = project / "Source/source.pmx", project / "Source/source.vmd"
        target_copy = content / "Actor.gltf"
        target_copy.write_bytes(target.read_bytes())
        skeleton = document["skins"][0].get("extras", {}).get("mikuSkeleton")
        if skeleton:
            (content / skeleton).parent.mkdir(parents=True, exist_ok=True)
            (content / skeleton).write_bytes((target.parent / skeleton).read_bytes())
        source_model.write_bytes(model.read_bytes())
        source_motion.write_bytes(motion.read_bytes())
        portable = run(source_model, source_motion, target_copy, True,
                       "--project-root", project, "--content-root", content, "--sample-rate", "120")
        assert portable["version"] == 2 and portable["sourceFrameRate"] == 30 and portable["sampleRate"] == 120
        recipe = portable["importSource"]
        assert recipe == {"model": "Source/source.pmx", "motion": "Source/source.vmd", "targetMesh": "Art/Actor.gltf"}
        project = project.rename(root / "Relocated")
        options = ["--project-root", project, "--content-root", project / "Art", "--sample-rate", str(portable["sampleRate"])]
        pmx, vmd, mesh = (project / recipe[key] for key in ("model", "motion", "targetMesh"))
        assert run(pmx, vmd, mesh, True, *options) == portable
        # Stretch the last matching bone key from frame 60 to 90.
        updated = bytearray(vmd.read_bytes())
        bones = struct.unpack_from("<I", updated, 50)[0]
        for i in range(bones):
            position = 54 + i * 111 + 15
            if struct.unpack_from("<I", updated, position)[0] == 60:
                struct.pack_into("<I", updated, position, 90)
        vmd.write_bytes(updated)
        rebuilt = run(pmx, vmd, mesh, True, *options)
        assert rebuilt["duration"] == 3.0 and rebuilt["tracks"] != portable["tracks"] and rebuilt["sampleRate"] == 120
        assert run(model, vmd, mesh, True, *options)["importSource"]["model"] == model.resolve().as_posix()
        run(pmx, vmd, mesh, False, "--sample-rate", "13")
        vmd.rename(vmd.with_suffix(".missing"))
        run(pmx, vmd, mesh, False, *options)
        broken = root / "bad.vmd"
        data = motion.read_bytes()
        for offset, replacement in [(50, struct.pack("<I", 0xffffffff)),  # Impossible record count.
                                    (73, struct.pack("<f", float("nan"))),  # First bone translation.
                                    (101, b"\xff"),  # First Bezier control point.
                                    (69, struct.pack("<I", 0xffffffff)),  # Unrepresentable bone clock.
                                    (69, struct.pack("<I", 1_000_000))]:  # Work budget exceeded.
            modified = bytearray(data)
            modified[offset:offset+len(replacement)] = replacement
            broken.write_bytes(modified)
            run(model, broken, target, False)
        invalid_model = root / "bad.pmx"
        invalid_model.write_bytes(model.read_bytes()[:17] + struct.pack("<I", 0xffffffff))
        run(invalid_model, motion, target, False)
        invalid_target = root / "bad.gltf"
        content = json.loads(target.read_text("utf8"))
        content["nodes"][content["skins"][0]["joints"][0]]["name"] = "Unknown joint"
        invalid_target.write_text(json.dumps(content), "utf8")
        run(model, motion, invalid_target, False)
    print("glTF/GLB pose parity, source recipes, relocated reimport at 120 fps, changed and missing sources, "
          "Unicode output and malformed input rejection verified.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("target", type=Path)
    parser.add_argument("clip", type=Path)
    parser.add_argument("--importer", type=Path)
    parser.add_argument("--model", type=Path)
    parser.add_argument("--motion", type=Path)
    args = parser.parse_args()
    verify(args.target, args.clip)
    if args.importer or args.model or args.motion:
        if not all((args.importer, args.model, args.motion)):
            parser.error("--importer, --model and --motion must be supplied together")
        verify_import(args.importer.resolve(), args.model, args.motion, args.target)
