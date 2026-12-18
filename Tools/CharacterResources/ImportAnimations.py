"""Convert CharacterResources UEFormat v10 bone tracks to editable Miku clips.

python Tools/CharacterResources/ImportAnimations.py PATH_TO_CHARACTER_RESOURCES
Use --library after importing the character models to pack all matched clips.
Use --include 'NBattle/Role/Move/*.ueanim' for additional editable clips. Paths are
relative to each Client/Animations directory. See https://github.com/h4lfheart/UEFormat
and CUE4Parse-Conversion/Writers/UEFormat/UEAnim.cs at the manifest revision.
"""

import argparse
import base64
import csv
from concurrent.futures import ProcessPoolExecutor
import json
import math
from pathlib import Path
import struct


CONTENT = Path(__file__).resolve().parents[2] / "Projects/HatsuneMiku/Content"
ROLES = {"Alf": ("Alf", "ShotGun"), "Cinderella": ("Ashley", "Blade"), "Feisi": ("Faessy", "Suitcase")}
IDENTITY = (0., 0., 0., 0., 0., 0., 1., 1., 1., 1.)


class Reader:
    def __init__(self, data):
        self.data = memoryview(data)
        self.pos = 0

    def take(self, size):
        if size < 0 or self.pos + size > len(self.data):
            raise ValueError("Invalid UEFormat block size")
        self.pos += size
        return self.data[self.pos - size:self.pos]

    def unpack(self, fmt):
        return struct.unpack("<" + fmt, self.take(struct.calcsize("<" + fmt)))

    def count(self):
        value, = self.unpack("i")
        if value < 0:
            raise ValueError("Negative UEFormat count")
        return value

    def string(self):
        return bytes(self.take(self.count())).decode("utf-8")

    def samples(self, width, frames):
        count = self.count()
        data = self.take(4 * (1 + width) * count)
        keys = {}
        for frame, *value in struct.iter_unpack(f"<i{width}f", data):
            if not 0 <= frame < frames or not all(map(math.isfinite, value)):
                raise ValueError("Invalid animation key")
            keys[frame] = value
        if 0 not in keys:
            raise ValueError("Missing initial animation key")
        return keys


def read_animation(file, morphs=None):
    stream = Reader(file.read_bytes())
    if (stream.take(8) != b"UEFORMAT" or stream.string() != "UEANIM" or
            stream.unpack("B") != (10,)):
        raise ValueError("Expected a UEFormat v10 animation")
    stream.string()  # object name
    stream.string()  # object path
    if stream.unpack("B") != (0,):
        raise ValueError("Expected the uncompressed CharacterResources export")
    attrs = {stream.string(): stream.take(stream.count()) for _ in range(stream.count())}
    if "TRACKS" not in attrs or "METADATA" not in attrs:
        raise ValueError("No bone animation")
    metadata = Reader(attrs["METADATA"])
    frames, rate = metadata.unpack("if")
    metadata.string()
    additive, _, _ = metadata.unpack("BBi")
    if not 1 <= frames <= 65535 or not math.isfinite(rate) or rate <= 0:
        raise ValueError("Invalid UEFormat frame count or rate")
    # CUE4Parse exports NumFrames / SequenceLength. The final frame is the
    # endpoint of the clip, not an additional hold of one sample interval.
    duration = frames / rate
    tracks = Reader(attrs["TRACKS"])
    result = {}
    for _ in range(tracks.count()):
        name = tracks.string().casefold()
        if name in result:
            raise ValueError(f"Duplicate track {name}")
        result[name] = tuple(tracks.samples(w, frames) for w in (3, 4, 3))
    if tracks.pos != len(tracks.data):
        raise ValueError("Unexpected bytes after the animation tracks")
    if morphs is not None and "CURVES" in attrs:
        curves = Reader(attrs["CURVES"])
        for _ in range(curves.count()):
            name = curves.string()
            # UEFormat can stamp the last curve key at NumFrames rather
            # than NumFrames - 1. It coincides with the final bone pose.
            samples = curves.samples(1, frames + 1)
            if frames in samples:
                if frames - 1 in samples:
                    raise ValueError(f"Ambiguous end key for curve {name}")
                samples[frames - 1] = samples.pop(frames)
            if name not in morphs:
                continue  # camera, gameplay and rig controls are not blend shapes
            if morphs[name]:
                raise ValueError(f"Duplicate morph curve {name}")
            values = [(index, value[0]) for index, value in sorted(samples.items())]
            for i, (index, weight) in enumerate(values):
                # Keep both sides of held intervals, including either side of a blink.
                if i and values[i - 1][1] == weight and (i + 1 == len(values) or values[i + 1][1] == weight):
                    continue
                morphs[name].append(dict(time=duration * index / max(1, frames - 1), weight=weight))
        if curves.pos != len(curves.data):
            raise ValueError("Unexpected bytes after animation curves")
    return frames, duration, result, additive


def read_bind_pose(file):
    with file.open("rb") as glb:
        magic, version, size, length, kind = struct.unpack("<4sIII4s", glb.read(20))
        if magic != b"glTF" or version != 2 or size != file.stat().st_size or kind != b"JSON":
            raise ValueError(f"Invalid GLB {file}")
        model = json.loads(glb.read(length))
    return skin_joints(model)


def skin_joints(model):
    bones = {}
    parents = {child: n["name"].casefold() for n in model["nodes"] if "name" in n
               for child in n.get("children", [])}
    for index in model["skins"][0]["joints"]:
        node = model["nodes"][index]
        name = node["name"].casefold()
        if name in bones or "matrix" in node or any(abs(x - 1) > 1e-5 for x in node.get("scale", ())):
            raise ValueError(f"Expected a unique TRS joint with unit bind scale: {name}")
        bones[name] = dict(node, parent=parents.get(index))
    return bones


def normalize(q):
    length = math.hypot(*q)
    if length < 1e-7:
        raise ValueError("Invalid zero quaternion")
    return tuple(v / length for v in q)


def multiply(a, b):
    x, y, z, w = a
    i, j, k, r = b
    return (w*i + x*r + y*k - z*j, w*j - x*k + y*r + z*i,
            w*k + x*j - y*i + z*r, w*r - x*i - y*j - z*k)


def inverse_q(q):
    return (-q[0], -q[1], -q[2], q[3])


def restore_additive(tracks, bones, kind):
    # Some exports include both complete animation tracks and zero-based additive
    # channels. Bake only the latter against the reference pose. In UE mesh space
    # a parent's world-space rotation delta must be removed before going local.
    offsets = {name: keys for name, keys in tracks.items()
               if all(abs(x) < .001 for x in keys[2][0])}
    world = {}

    def bind_rotation(name):
        if name not in bones:
            return IDENTITY[3:7]
        if name not in world:
            node = bones[name]
            world[name] = normalize(multiply(bind_rotation(node["parent"]), node.get("rotation", IDENTITY[3:7])))
        return world[name]

    def rotation(value):
        x, y, z, w = value
        return normalize((x, z, y, -w))

    for name, (pos, rot, scale) in offsets.items():
        node = bones[name]
        x, y, z = node.get("translation", IDENTITY[:3])
        t = {i: (a + x*100, b + z*100, c + y*100) for i, (a, b, c) in pos.items()}
        s = {i: (a+1, b+1, c+1) for i, (a, b, c) in scale.items()}
        parent = node["parent"]
        parent_rot = offsets[parent][1] if kind == 2 and parent in offsets else {}
        reference = bind_rotation(parent) if kind == 2 else IDENTITY[3:7]
        local = node.get("rotation", IDENTITY[3:7])
        r = {}
        p = IDENTITY[3:7]
        for frame in sorted(rot.keys() | parent_rot.keys()):
            if frame in parent_rot:
                p = inverse_q(rotation(parent_rot[frame]))
            if frame in rot:
                q = rotation(rot[frame])
            delta = multiply(multiply(inverse_q(reference), multiply(p, q)), reference)
            i, j, k, w = multiply(delta, local)
            r[frame] = (i, k, j, -w)
        tracks[name] = t, r, s


def local_poses(node, samples, frames, in_place):
    # The UEFormat streams use centimeters and Z up. SharpGLTF exchanges Y/Z,
    # which also changes the handedness of rotations. Miku multiplies the
    # authored local TRS offset on the right of the glTF local bind matrix.
    bind = node.get("translation", (0, 0, 0))
    q = normalize(node.get("rotation", (0, 0, 0, 1)))
    inverse = inverse_q(q)
    pos, rot, scale = samples
    previous = IDENTITY[3:7]
    for frame in range(frames):
        # CUE4Parse omits *unchanged* channels. Hold the last sample independently
        # for each stream until the next source frame where its value changes.
        if frame in pos:
            x, y, z = pos[frame]
            delta = (x * .01 - bind[0], z * .01 - bind[1], y * .01 - bind[2], 0.)
            if in_place:
                delta = (0., delta[1], 0., 0.)
            translation = multiply(multiply(inverse, delta), q)[:3]
        if frame in rot:
            x, y, z, w = rot[frame]
            current = normalize(multiply(inverse, (x, z, y, -w)))
            if sum(a*b for a, b in zip(current, previous)) < 0:
                current = tuple(-v for v in current)
            previous = current
        if frame in scale:
            x, y, z = scale[frame]
            scaling = (x, z, y)  # already relative to rest, per UEAnim.SampleTrackKeys
        yield translation + previous + scaling


def error_ratio(a, b):
    # Bounds per authored frame, in local joint space: 0.02 mm, 0.04 degrees,
    # 0.01% scale. Unit quaternion chord length is 2 sin(angle / 4).
    return max(math.dist(a[:3], b[:3]) / .00002,
               math.dist(a[3:7], b[3:7]) / .00034906585,
               math.dist(a[7:], b[7:]) / .0001)


def reduce_keys(poses):
    if all(error_ratio(v, IDENTITY) <= 1 for v in poses):
        return []
    if all(error_ratio(v, poses[0]) <= 1 for v in poses):
        return [0]
    # Bound the error against ozz's normalized linear interpolation, not
    # component-wise interpolation of an unnormalized quaternion.
    kept = {0, len(poses) - 1}
    ranges = [(0, len(poses) - 1)]
    while ranges:
        start, end = ranges.pop()
        if end - start < 2:
            continue
        a, b = poses[start], poses[end]
        if sum(u*v for u, v in zip(a[3:7], b[3:7])) < 0:
            split = (start + end) // 2
        else:
            split, largest = None, 1.
            for i in range(start + 1, end):
                ratio = (i - start) / (end - start)
                interp = tuple(u + (v - u) * ratio for u, v in zip(a, b))
                error = error_ratio(poses[i], interp[:3] + normalize(interp[3:7]) + interp[7:])
                if error > largest:
                    split, largest = i, error
            if split is None:
                continue
        kept.add(split)
        ranges.extend([(start, split), (split, end)])
    return sorted(kept)


def pack_samples(poses, indices):
    # .anim v3 samples are little-endian. Channel bits select translation
    # float3, signed-normalized quaternion int16x4 and scale float3.
    channels = 0
    for index in indices:
        value = poses[index]
        if math.hypot(*value[:3]) > 1e-7:
            channels |= 1
        if math.hypot(*value[3:6]) > 1e-7:
            channels |= 2
        if math.dist(value[7:], IDENTITY[7:]) > 1e-7:
            channels |= 4
    samples = bytearray()
    for index in indices:
        v = poses[index]
        samples.extend(struct.pack("<H", index))
        if channels & 1:
            samples.extend(struct.pack("<3f", *v[:3]))
        if channels & 2:
            samples.extend(struct.pack("<4h", *(round(x*32767) for x in v[3:7])))
        if channels & 4:
            samples.extend(struct.pack("<3f", *v[7:]))
    return dict(channels=channels, samples=base64.b64encode(samples).decode("ascii"))


def convert(target, skeleton, bones, animation, in_place=False, packed=False, morphs=None):
    frames, duration, tracks, additive = animation
    if tracks.keys() != bones.keys():
        raise ValueError("Bone names differ from the target skin")
    if additive:
        restore_additive(tracks, bones, additive)
    sample_rate = max(1, round((frames - 1) / duration))
    clip = dict(version=3 if packed else 2, skeleton=skeleton, sourceFrameRate=sample_rate, sampleRate=sample_rate,
                constraintsBaked=True, duration=duration, tracks=[])
    if packed:
        clip["frameCount"] = frames
    for name, node in bones.items():
        count = 1 if all(len(s) == 1 for s in tracks[name]) else frames
        poses = list(local_poses(node, tracks[name], count, in_place and name == "root"))
        indices = reduce_keys(poses)
        if not indices:
            continue
        if packed:
            clip["tracks"].append(dict(bone=node["name"], **pack_samples(poses, indices)))
            continue
        keys = []
        for index in indices:
            values = [round(v, 7) or 0 for v in poses[index]]
            key = dict(time=duration * index / max(1, frames - 1),
                       translation=values[:3], rotation=values[3:7])
            if values[7:] != [1, 1, 1]:
                key["scale"] = values[7:]
            keys.append(key)
        if keys:
            clip["tracks"].append(dict(bone=node["name"], keys=keys))
    if morphs:
        clip["morphTracks"] = [dict(target=name, keys=keys) for name, keys in morphs.items() if keys]
    if not clip["tracks"]:
        raise ValueError("No bone keys beyond the reference pose")
    data = json.dumps(clip, ensure_ascii=False, allow_nan=False, separators=(",", ":"))
    # The editor reads references from the first line before "tracks".
    # One key per line also keeps edits to regular v2 clips diffable.
    data = data.replace('{"bone":', '\n{"bone":').replace('{"time":', '\n{"time":') + "\n"
    target.parent.mkdir(parents=True, exist_ok=True)
    encoded = data.encode("utf-8")
    if not target.exists() or target.read_bytes() != encoded:
        target.write_bytes(encoded)
    if not packed:
        print(f"{target.name}: {duration:.3f}s, {len(clip['tracks'])} tracks, "
              f"{sum(len(t['keys']) for t in clip['tracks'])} keys", flush=True)


def import_alf_showcase(client, folder, skeleton, bones, sequence, output):
    motions = client / "Animations"
    body, = motions.rglob(f"AN_Alf_U_Attrs_{sequence}.ueanim")
    weapon, = motions.rglob(f"AN_AlfRifle01_U_Attrs_{sequence}.ueanim")
    rifle, = (client / "Meshes/Default").rglob("SK_AlfDefault_C_Rifle01.glb")
    model = json.loads((folder.parent / "Client/Default/AlfShow.gltf").read_bytes())
    morphs = {name: [] for mesh in model["meshes"] for name in mesh.get("extras", {}).get("targetNames", [])}
    pose, prop = read_animation(body, morphs), read_animation(weapon)
    if pose[:2] != prop[:2]:
        raise ValueError("Alf showcase and rifle clips have different timings")
    # Both rigs were keyed in the same sequence space, in cm. Move their
    # animated roots together to place the origin between the character's feet.
    for clip, joint in ((pose, "pelvis"), (prop, "component_root")):
        positions = clip[2][joint][0]
        for frame, (x, y, z) in positions.items():
            positions[frame] = (x - 58, y + 455, z + 1.2)
    convert(folder / f"{output}.anim", skeleton, bones, pose, morphs=morphs)
    rifle_skeleton = "Characters/Alf/Client/Default/Weapons/SK_AlfDefault_C_Rifle01.skeleton"
    convert(folder / f"{output}Rifle.anim", rifle_skeleton, read_bind_pose(rifle), prop)


def import_cinderella_showcase(client, folder, skeleton, bones):
    motions = client / "Animations"
    body, = motions.rglob("AN_Ashley_U_Attrs_Loop.ueanim")
    hand, = motions.rglob("AN_AshleySword02_U_Attrs_Loop.ueanim")
    sword, = (client / "Meshes/Default").rglob("SK_AshleyDefault_C_Sword02.glb")
    pose, prop = read_animation(body), read_animation(hand)
    if pose[:2] != prop[:2]:
        raise ValueError("Cinderella and Sword02 must use the same sequence clock")
    # The capture and the two UE sequences share one stage origin. Shift the
    # entire rig, including Sword_root (a sibling of the pelvis), in UE cm.
    for clip, root in ((pose, "root"), (prop, "component_root")):
        positions = clip[2][root][0]
        for frame, (x, y, z) in positions.items():
            positions[frame] = (x - 41.634, y + 268.719, z - 0.8585)
    convert(folder / "Showcase.anim", skeleton, bones, pose)
    hand_skeleton = "Characters/Cinderella/Client/Default/Weapons/SK_AshleyDefault_C_Sword02.skeleton"
    convert(folder / "ShowcaseSword.anim", hand_skeleton, read_bind_pose(sword), prop)


def import_role(resources, role, content, include):
    client = resources / role / "Client"
    character, weapon = ROLES[role]
    body, = (client / "Meshes/Default").rglob("*_C_Body01.glb")
    bones = read_bind_pose(body)
    print(f"{role}: {len(bones)} bones", flush=True)
    skeleton = f"Characters/{role}/Client/Default/{role}.skeleton"
    folder = content / "Characters" / role / "Animations"
    motions = client / "Animations"
    for key, action in (("Idle", "O_IdleLoop_F"), ("Walk", "M_WalkLoop_F"), ("Run", "M_RunLoop_F")):
        source = motions / f"NBattle/Role/Move/AN_{character}_N_{action}.ueanim"
        convert(folder / f"{key}.anim", skeleton, bones, read_animation(source), key in ("Walk", "Run"))
    source = motions / f"Battle/Role/ATK/AN_{character}_{weapon}_C_A_Attack1.ueanim"
    convert(folder / "Attack.anim", skeleton, bones, read_animation(source))
    if role == "Alf":
        import_alf_showcase(client, folder, skeleton, bones, "Loop", "Showcase")
        import_alf_showcase(client, folder, skeleton, bones, "Enter", "ShowcaseEnter")
    elif role == "Cinderella":
        import_cinderella_showcase(client, folder, skeleton, bones)
    for file in sorted({f for pattern in include for f in motions.glob(pattern) if f.suffix == ".ueanim"}):
        if not file.resolve().is_relative_to(motions.resolve()):
            raise ValueError(f"Not a character animation: {file}")
        output = folder / "Editable" / library_path(file.relative_to(motions))
        try:
            convert(output, skeleton, bones, read_animation(file))
        except ValueError as e:
            print(f"Skipped {file}: {e}")


def load_rigs(content, role):
    global rigs
    rigs = {}
    for skeleton in sorted((content / "Characters" / role / "Client").rglob("*.skeleton")):
        if skeleton.stem.endswith("Show"):
            continue
        model = skeleton.with_suffix(".gltf")
        if not model.is_file():
            continue
        try:
            bones = skin_joints(json.loads(model.read_bytes()))
        except ValueError:
            continue  # unused props with non-unit rest scale
        shared = json.loads(skeleton.read_bytes())
        if set(bones) != {n["name"].casefold() for n in shared["bones"]}:
            raise ValueError(f"Skeleton differs from mesh: {skeleton}")
        key = skeleton.relative_to(content).as_posix()
        rigs.setdefault(frozenset(bones), []).append((key, bones))
    if not rigs:
        raise ValueError(f"Import {role} models first")


def match_tracks(file, role, tracks):
    names = frozenset(tracks)
    matches = rigs.get(names)
    if matches:
        # Some accessories share the character rig. Prefer the full body.
        prefix = role + ("PlotC" if "PlotC" in file.parts else "World")
        return min(matches, key=lambda pair: (Path(pair[0]).stem not in (role, prefix), pair[0]))
    # Accept only known export differences. The GLB skin drops unweighted
    # helpers from the source hierarchy. Every retained track must still match
    # a joint by name, including the prefixed copy used by the weapon skin.
    for joints, candidates in rigs.items():
        for key, bones in candidates:
            stem = Path(key).stem
            if stem == "CinderellaAssistant" and joints - names == {"iris_l", "iris_r"} and names < joints:
                return key, {name: node for name, node in bones.items() if name in names}
            if not joints < names:
                continue
            extra = names - joints
            if stem == "SK_AshleyDefault_C_PumpkinCar01" and all(k.startswith("fire_") for k in extra):
                return key, bones
            if stem == "SK_AshleyDefault_C_MachineGun01" and extra == {"wp_grip"}:
                return key, bones
            if stem.startswith("SK_FaessyDefault_C_") and stem.endswith("02"):
                prefix = stem.removeprefix("SK_FaessyDefault_C_")[:-2].casefold() + "01_"
                if extra == {k.removeprefix(prefix) for k in joints if k != "component_root"}:
                    return key, bones
    raise ValueError("No matching skeleton")


def pack_file(task):
    file, target, role = task
    try:
        frames, duration, tracks, additive = read_animation(file)
        key, bones = match_tracks(file, role, tracks)
        animation = frames, duration, {name: tracks[name] for name in bones}, additive
        convert(target, key, bones, animation, packed=True)
        return None
    except ValueError as e:
        return str(e)


def library_path(relative):
    parts = relative.parts
    if len(parts) == 1:
        return relative.with_suffix(".anim")
    group = {"NBattle": "Explore", "Battle": "Combat", "PlotEdit": "Story",
             "Shared": "Show", "Skin": parts[1]}.get(parts[0], parts[0])
    category = "Weapons" if "Weapon" in parts else parts[-2]
    if category == "Vehicles":
        category = "Ride"
    folder = Path(group, category) if len(parts) > 2 else Path(group)
    return folder / relative.with_suffix(".anim").name


def import_library(resources, role, content, workers):
    motions = resources / role / "Client/Animations"
    folder = content / "Characters" / role / "Animations/Library"
    jobs = [(file, folder / library_path(file.relative_to(motions)), role)
            for file in sorted(motions.rglob("*.ueanim"))]
    if len({target.as_posix().casefold() for _, target, _ in jobs}) != len(jobs):
        raise ValueError(f"Ambiguous library paths for {role}")
    count = size = 0
    skipped = []
    with ProcessPoolExecutor(workers, initializer=load_rigs, initargs=(content, role)) as pool:
        for (file, target, _), error in zip(jobs, pool.map(pack_file, jobs, chunksize=4)):
            if error:
                print(f"Skipped {file}: {error}", flush=True)
                skipped.append((file.relative_to(resources).as_posix(), error))
            else:
                count += 1
                size += target.stat().st_size
                if count % 100 == 0:
                    print(f"{role}: {count} clips", flush=True)
    print(f"{role}: {count} of {len(jobs)} clips, {size:,} bytes", flush=True)
    return skipped


def write_report(file, skipped):
    file.parent.mkdir(parents=True, exist_ok=True)
    with file.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(("source", "reason"))
        writer.writerows(skipped)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("resources", type=Path)
    parser.add_argument("--content", type=Path, default=CONTENT)
    parser.add_argument("--role", choices=ROLES, action="append")
    parser.add_argument("--include", action="append", default=[])
    parser.add_argument("--library", action="store_true")
    parser.add_argument("--workers", type=int, default=4)
    parser.add_argument("--report", type=Path, help="Write excluded library clips and reasons to CSV")
    args = parser.parse_args()
    skipped = []
    for role in args.role or ROLES:
        if args.library:
            skipped.extend(import_library(args.resources, role, args.content, args.workers))
        else:
            import_role(args.resources, role, args.content, args.include)
    if args.library and args.report:
        write_report(args.report, skipped)
