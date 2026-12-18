"""Trace capture events or inventory MIKUEngine maps and glTF section/material references offline."""
import argparse
from collections import Counter, defaultdict
import json
import math
from pathlib import Path
import re
import struct
from urllib.parse import unquote


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def selections(paths):
    source = None
    events = defaultdict(list)
    for path in paths:
        group = read(path)
        digest = group["captureSha256"].lower()
        if not re.fullmatch("[0-9a-f]{64}", digest) or (source and digest != source):
            raise ValueError("Missing, invalid or mixed capture SHA-256: " + str(path))
        source = digest
        label = group.get("assetName") or path.parent.name
        for draw in group["draws"]:
            part = {key: draw[key] for key in ("name", "attributes", "baseColorResource") if key in draw}
            events[draw["event"]].append(dict(part, group=label, role="mesh"))
        for eid in group.get("supportEvents", []):
            events[eid].append({"group": label, "role": "support"})
    if not events:
        raise ValueError("Selections contain no events")
    if any(type(eid) is not int or eid <= 0 for eid in events):
        raise ValueError("Expected positive integer EIDs in the selection")
    return source, {eid: {"roles": events[eid]} for eid in sorted(events)}


def is_dispatch(action):
    # Inspect can include graphics state left bound during a compute dispatch.
    return ("Dispatch" in action.get("flags", "") or
            any(stage.endswith("Compute") for stage in action.get("stages", {})))


def attachments(action):
    if not is_dispatch(action):
        for slot, rid in enumerate(action.get("outputs", [])):
            yield rid, f"color[{slot}]"
        yield action.get("depth"), "depth"


def bindings(action):
    if not is_dispatch(action):
        if "indexBuffer" in action:
            yield "IA", "indexBuffer", action["indexBuffer"]
        for slot, buf in enumerate(action.get("vertexBuffers", [])):
            yield "IA", "vertexBuffer", dict(buf, slot=slot)
    for stage, state in action.get("stages", {}).items():
        for kind in ("readOnly", "readWrite", "constants"):
            for item in state.get(kind, []):
                if not item.get("unused"):
                    yield stage, kind, item


def event_resources(action):
    """Group Inspect bindings by ID. Attachments and UAVs are only potential writes."""
    uses, targets = defaultdict(set), defaultdict(set)

    def record(rid, usage, target=False):
        if rid in ("ResourceId::0", "ResourceId::Null", "", None):
            return
        uses[rid].add(usage)
        if target:
            targets[rid].add(usage)

    for rid, kind in attachments(action):
        record(rid, kind, True)
    for stage, kind, item in bindings(action):
        record(item["resource"], stage + "." + kind, kind == "readWrite")
    return uses, targets


def pass_candidates(actions, eid):
    anchors = [a for a in actions if a["event"] == eid]
    if len(anchors) != 1:
        raise ValueError(f"Expected one Inspect action for --pass-event {eid}, found {len(anchors)}")

    def describe(action, resources, ids):
        return {"eid": action["event"], "name": action.get("name"), "parents": action.get("parents", []),
                "bindings": {rid: sorted(resources[rid]) for rid in sorted(ids)}}

    inputs, outputs = event_resources(anchors[0])
    before, after = [], []
    for action in actions:
        if action["event"] == eid:
            continue
        uses, targets = event_resources(action)
        if action["event"] < eid:
            shared = targets.keys() & inputs.keys()
            if shared:
                before.append(describe(action, targets, shared))
        else:
            shared = uses.keys() & outputs.keys()
            if shared:
                after.append(describe(action, uses, shared))
    return {"anchor": describe(anchors[0], inputs, inputs), "before": before, "after": after,
            "limits": "One-hop resource ID matches, including shared attachments. Verify actual reads, "
                      "writes, versions, subresources and pixel coverage in replay. Copies and clears may be absent."}


def add_inventory(report, path, pass_event=None):
    data = read(path)
    if data["sha256"].lower() != report["captureSha256"]:
        raise ValueError("Inspect inventory belongs to a different capture")
    events = report["events"]
    metadata = {r["resource"]: r for key in ("textures", "buffers") for r in data[key]}
    seen = set()
    candidates = {}
    resources = report["boundResources"] = {}
    report.update(api=data["api"], frame=data["frame"])
    actions = sorted(data["actions"], key=lambda a: a["event"])
    if pass_event is not None:
        report["passCandidates"] = pass_candidates(actions, pass_event)
    for action in actions:
        eid = action["event"]
        if eid in events:
            if eid in seen:
                raise ValueError("Duplicate inventory EID " + str(eid))
            seen.add(eid)
            keys = ("name", "flags", "parents", "numInstances", "instanceOffset", "numIndices",
                    "indexOffset", "baseVertex", "vertexOffset", "topology", "outputs", "depth", "attributes")
            events[eid]["action"] = {k: action[k] for k in keys if k in action}
            events[eid]["shaders"] = {k: v.get("shader") for k, v in action.get("stages", {}).items()}
            for stage, kind, item in bindings(action):
                rid = item["resource"]
                if rid in ("ResourceId::0", "ResourceId::Null", "", None):
                    continue
                res = resources.setdefault(rid, {"info": metadata.get(rid), "bindings": []})
                keys = ("set", "binding", "slot", "arrayElement", "firstMip", "numMips", "firstSlice",
                        "numSlices", "byteOffset", "byteSize", "byteStride", "name", "format")
                view = {k: item[k] for k in keys if k in item}
                # Attachments and UAVs may be read-only in practice. Inspect omits copies and clears.
                view.update(eid=eid, stage=stage, kind=kind, lastCandidate=candidates.get(rid))
                res["bindings"].append(view)
        outputs = [(rid, kind.split("[")[0]) for rid, kind in attachments(action)]
        for stage, state in action.get("stages", {}).items():
            outputs.extend((item["resource"], stage + ".readWrite")
                           for item in state.get("readWrite", []) if not item.get("unused"))
        for rid, kind in outputs:
            if rid:
                candidates[rid] = {"eid": eid, "kind": kind}
    if seen != set(events):
        raise ValueError("Missing inventory EIDs: " + str(sorted(set(events) - seen)))
    report["limits"] = ("lastCandidate matches resource ID only. Check actual writes, ranges, copies and "
                        "history in replay. Null does not imply static. Inspect cannot prove GPU-driven draws.")


def content_directory(path, explicit):
    if explicit is not None:
        return Path(explicit).resolve()
    return next((p for p in path.parents if p.name.lower() == "content"), path.parent)


def content_file(root, key, extension):
    if (not isinstance(key, str) or re.search(r'[\\:*?"<>|\x00-\x1f]', key)
            or any(not p or p.endswith((".", " ")) for p in key.split("/"))
            or Path(key).suffix.lower() != extension):
        raise ValueError(f"Invalid Content-relative {extension} key: {key}")
    path = (root / key).resolve()
    path.relative_to(root)
    return path


def index_in(value, items):
    return type(value) is int and 0 <= value < len(items)


def vector3(value):
    return (isinstance(value, list) and len(value) == 3
            and all(type(v) in (int, float) and math.isfinite(v) for v in value))


def count_level(data, level_name, level_visible, groups):
    version = data["version"]
    if type(version) is not int or version not in (2, 4, 6, 7) or (version == 7) != ("streamingLevels" in data):
        raise ValueError(f"Expected v2 scene, v4/v6 map or v7 map with streamingLevels: {level_name}")
    if version == 2:
        entities, active = data["entities"], data.get("activeCamera")
    else:
        level = data["persistentLevel"]
        entities = level["actors" if version == 4 else "entities"]
        active = level["worldSettings"]["activeCamera"]
        if version >= 6 and (data.keys() - {"version", "persistentLevel", "streamingLevels", "userData"}
                             or set(level) != {"entities", "worldSettings"}
                             or set(level["worldSettings"]) != {"activeCamera"}):
            raise ValueError(f"Invalid persistentLevel in {level_name}")
    if not isinstance(entities, list):
        raise ValueError(f"Expected entity array in {level_name}")
    if version >= 6 and active is not None and (not index_in(active, entities)
                                                or "camera" not in entities[active]["components"]):
        raise ValueError(f"Invalid active camera in {level_name}")

    declared, candidates = Counter(), Counter()
    for i, entity in enumerate(entities):
        comps = entity if version == 2 else entity["components"]
        if version >= 6:
            transform = comps.get("transform", {})
            if (entity.keys() - {"name", "parent", "visible", "folder", "components"}
                    or not isinstance(entity["name"], str) or not entity["name"]
                    or type(entity["visible"]) is not bool or type(entity.get("folder", False)) is not bool
                    or not all(vector3(transform.get(k)) for k in ("position", "rotationDegrees", "scale"))
                    or not all(isinstance(v, dict) for v in comps.values())
                    or {"staticMesh", "skeletalMesh"} <= comps.keys()):
                raise ValueError(f"Invalid entity {i} in {level_name}")
        # IsVisible uses the entire parent chain in v6/7. Keep old scenes' own flag separate.
        visible = level_visible and entity.get("visible")
        ancestor, seen = entity, {i}
        while version >= 6 and "parent" in ancestor:
            parent = ancestor["parent"]
            if not index_in(parent, entities) or parent in seen:
                raise ValueError(f"Invalid or cyclic parent for entity {i} in {level_name}")
            seen.add(parent)
            ancestor = entities[parent]
            visible = visible and ancestor["visible"]
        excluded = {"name", "parent", "visible", "folder", "transform"} if version == 2 else {"transform"}
        for key in sorted(comps.keys() - excluded):
            entry = dict(level=level_name, index=i, name=entity["name"], visible=entity.get("visible"),
                         visibleCandidate=visible)
            if key in ("staticMesh", "skeletalMesh", "meshRenderer"):
                for field in ("asset", "sectionIndex", "slotOverrides", "followParentPose"):
                    if field in comps[key]:
                        entry[field] = comps[key][field]
            groups[key].append(entry)
            declared[key] += 1
            candidates[key] += int(bool(visible))
    return dict(entityCount=len(entities), activeCamera=active, declaredCounts=dict(declared),
                visibleCandidateCounts=dict(candidates))


def map_counts(path, content_root=None):
    path = Path(path)
    data = read(path)
    root = content_directory(path.resolve(), content_root)
    groups = defaultdict(list)
    summary = count_level(data, "persistent", True, groups)
    levels = data.get("streamingLevels", [])
    if not isinstance(levels, list):
        raise ValueError("Expected a streamingLevels array")
    children, seen = [], {path.resolve()}
    for item in levels:
        target = content_file(root, item["map"], ".map")
        if target in seen or not target.is_file():
            raise ValueError(f"Missing, duplicate or self-referenced streaming map: {target}")
        seen.add(target)
        record = {k: item[k] for k in ("map", "loaded", "visible", "alwaysLoaded")}
        if (item.keys() - record.keys() - {"volumes"}
                or not all(type(item[k]) is bool for k in ("loaded", "visible", "alwaysLoaded"))
                or (not item["loaded"] and (item["visible"] or item["alwaysLoaded"]))):
            raise ValueError(f"Invalid streaming state or recovery-only snapshot in {target}")
        volumes = item.get("volumes", [])
        if not isinstance(volumes, list) or any(
                set(v) != {"center", "halfExtent"} or not vector3(v["center"])
                or not vector3(v["halfExtent"]) or min(v["halfExtent"]) <= 0
                for v in volumes):
            raise ValueError(f"Invalid streaming volumes in {target}")
        record["volumeCount"] = len(volumes)
        if item["loaded"]:
            child = read(target)
            if child["version"] != 6 or "streamingLevels" in child:
                raise ValueError(f"Expected a flat v6 sublevel: {target}")
            record.update(count_level(child, item["map"], item["visible"], groups))
            summary["entityCount"] += record["entityCount"]
            for field in ("declaredCounts", "visibleCandidateCounts"):
                for name, count in record[field].items():
                    summary[field][name] = summary[field].get(name, 0) + count
        children.append(record)
    return dict(summary, file=str(path), version=data["version"], actorCount=summary["entityCount"],
                actorsByComponent=groups, streamingLevels=children,
                limits="Persistent and saved loaded levels only. Local indices per level. Visibility candidates "
                       "use saved level, entity and (v6/7) ancestor flags, not preview volumes, component "
                       "activation, culling or actual pixel contribution. Transform excluded.")


def gltf_document(path):
    if path.suffix.lower() == ".gltf":
        return read(path)
    if path.suffix.lower() != ".glb":
        raise ValueError(f"Expected a .gltf or .glb model: {path}")
    # Only the first (JSON) chunk is needed. Do not read vertex or texture buffers.
    with path.open("rb") as stream:
        magic, version, length, size, tag = struct.unpack("<4sIII4s", stream.read(20))
        if (magic != b"glTF" or version != 2 or tag != b"JSON" or size % 4
                or length != path.stat().st_size or size > length - 20):
            raise ValueError(f"Invalid GLB 2 header: {path}")
        return json.loads(stream.read(size))


def model_key(path, root, uri):
    if not isinstance(uri, str) or re.search(r"%(?![0-9a-fA-F]{2})", uri):
        raise ValueError(f"Invalid glTF file URI: {uri}")
    decoded = unquote(uri, errors="strict")
    if not decoded or decoded.startswith("/") or re.search(r'[\\:\x00-\x1f]', decoded):
        raise ValueError(f"Expected a model-relative URI: {uri}")
    return (path.parent / decoded).resolve().relative_to(root).as_posix()


def surface_defaults(root, key):
    data = read(content_file(root, key, ".mat"))
    if (type(data.get("version")) is not int or data["version"] != 1 or data.get("domain", "Surface") != "Surface"
            or not isinstance(data.get("shader"), str) or not isinstance(data.get("parameters", {}), dict)):
        raise ValueError(f"Expected a version 1 Surface material with named parameters: {key}")
    return dict(source="mat", materialAsset=key, shader=data["shader"],
                parameterNames=sorted(data.get("parameters", {})))


def slot_material(path, root, material):
    extras = material.get("extras", {})
    result = dict(source="builtin", materialAsset=None, shader="")
    if not isinstance(extras, dict):
        return result
    legacy = {"mikuShader", "mikuSurface", "mikuRenderState"} & extras.keys()
    if "mikuMaterial" in extras:
        if legacy:
            raise ValueError("Cannot mix mikuMaterial with legacy glTF surface fields")
        key = model_key(path, root, extras["mikuMaterial"])
        result = surface_defaults(root, key)
    elif legacy:
        result.update(source="legacy", warning="Obsolete glTF surface fields. Migrate to mikuMaterial.")
        if "mikuShader" in extras:
            result["shader"] = model_key(path, root, extras["mikuShader"])
        result["parameterNames"] = sorted(extras.get("mikuSurface", {}).get("parameters", {}))
    else:
        return result
    if result["shader"]:
        key = result["shader"]
        ext = ".shader" if legacy and key.lower().endswith(".shader") else ".hlsl"
        result["shaderExists"] = content_file(root, key, ext).is_file()
    return result


def scene_nodes(data):
    """Follow the selected scene depth-first, including separate nodes using the same mesh."""
    nodes, scenes = data.get("nodes", []), data.get("scenes", [])
    if scenes or "scene" in data:
        scene = data.get("scene", 0)
        if not index_in(scene, scenes):
            raise ValueError("Invalid glTF scene index")
        roots = scenes[scene].get("nodes", [])
    else:
        children = {i for node in nodes for i in node.get("children", [])}
        roots = [i for i in range(len(nodes)) if i not in children]
    pending, seen = list(reversed(roots)), set()
    while pending:
        i = pending.pop()
        if not index_in(i, nodes) or i in seen:
            raise ValueError(f"Invalid, duplicate or cyclic glTF node: {i}")
        seen.add(i)
        node = nodes[i]
        pending.extend(reversed(node.get("children", [])))
        if "mesh" in node:
            yield i, node


def model_summary(path, content_root=None):
    path = Path(path)
    model = path.resolve()
    root = content_directory(model, content_root)
    data = gltf_document(path)
    meshes, materials = data.get("meshes", []), data.get("materials", [])
    sections, slots, uses, skins = [], [], defaultdict(list), set()
    for i, node in scene_nodes(data):
        mesh = node["mesh"]
        if not index_in(mesh, meshes) or "EXT_mesh_gpu_instancing" in node.get("extensions", {}):
            raise ValueError(f"Invalid mesh index or unsupported GPU instancing at node {i}")
        skins.add(node.get("skin"))
        if len(skins) > 1:
            raise ValueError("MIKUEngine cannot mix different skins or skinned and unskinned mesh nodes")
        for j, primitive in enumerate(meshes[mesh]["primitives"]):
            mode = primitive.get("mode", 4)
            if mode not in (4, 5, 6):  # Other primitive modes are skipped by AppendPrimitive.
                continue
            if "KHR_draco_mesh_compression" in primitive.get("extensions", {}):
                raise ValueError("MIKUEngine does not support Draco-compressed geometry")
            index = primitive.get("material")
            if "material" in primitive and not index_in(index, materials):
                raise ValueError(f"Invalid material index at mesh {mesh}, primitive {j}")
            uses[index].append(len(sections))
            sections.append(dict(section=len(sections), node=i, mesh=mesh, primitive=j, mode=mode))
    if not sections:
        raise ValueError(f"No triangle geometry in glTF scene: {path}")
    # MeshAssetLoader compacts referenced slots in source material order and reserves original names.
    names = {i: mat.get("name", f"Material {i + 1}") for i, mat in enumerate(materials) if i in uses}
    if None in uses:
        names[None] = "Default material"
    reserved, assigned = set(names.values()), set()
    for index, original in names.items():
        name = base = original or f"Material {index + 1}"
        suffix = 2
        while name in assigned or (name in reserved and name != original):
            name = f"{base} [{suffix}]"
            suffix += 1
        assigned.add(name)
        rows = uses[index]
        for section in rows:
            sections[section]["slot"] = len(slots)
        binding = slot_material(model, root, materials[index] if index is not None else {})
        slots.append(dict(slot=len(slots), name=name, materialIndex=index, sections=rows, **binding))
    return dict(file=str(path), sectionCount=len(sections), slotCount=len(slots), sections=sections, slots=slots,
                skin=next(iter(skins)), limits="slots lists model defaults. Candidate sections per triangle primitive "
                "and node, not Draw counts. No geometry or shader validation. Fully degenerate primitives may "
                "disappear and shift indices. Empty shader means built-in.")


def mesh_instances(scene, model, root):
    """Resolve requested bindings, without claiming that a candidate section was rendered."""
    path = Path(model["file"]).resolve()
    for component in ("staticMesh", "skeletalMesh"):
        for entity in scene["actorsByComponent"].get(component, []):
            if not entity.get("asset") or (root / entity["asset"]).resolve() != path:
                continue
            selected = entity.get("sectionIndex", "all")
            edits = entity.get("slotOverrides", {})
            instance = {k: entity[k] for k in ("level", "index", "name", "visibleCandidate")}
            instance.update(component=component, sectionIndex=selected, bindings=[])
            if selected != "all" and not index_in(selected, model["sections"]):
                instance["warning"] = "sectionIndex outside candidate sections. Check the imported mesh."
                yield instance
                continue
            for slot in model["slots"]:
                if selected != "all" and selected not in slot["sections"]:
                    continue
                edit = edits.get(slot["name"], {})
                replacement = edit.get("materialAsset")
                defaults = surface_defaults(root, replacement) if replacement else slot
                shader = edit.get("shaderAsset") or defaults["shader"]
                # Material::ParametersFor suppresses defaults for a different program.
                inherited = defaults.get("parameterNames", []) if shader == defaults["shader"] else []
                changed = sorted(edit.get("shaderParameters", {}).keys())
                instance["bindings"].append(dict(
                    slot=slot["slot"], name=slot["name"], visible=edit.get("visible", True),
                    sections=slot["sections"] if selected == "all" else [selected],
                    materialAsset=defaults["materialAsset"], shader=shader,
                    defaultParameters=sorted(set(inherited) - set(changed)), overrideParameters=changed))
            yield instance


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("selection", nargs="*", type=Path, help="One or more selection.json files for capture analysis")
    parser.add_argument("--inventory", type=Path, help="Same-frame inventory.json produced by Inspect")
    parser.add_argument("--pass-event", type=int, metavar="EID",
                        help="List earlier and later candidate events for one Draw or Dispatch in --inventory")
    parser.add_argument("--map", type=Path, help="Count declared components in an existing .map or .scene")
    parser.add_argument("--model", action="append", type=Path, help="Inventory a .gltf or .glb model (repeatable)")
    parser.add_argument("--content-root", type=Path, help="Project Content root for sublevels, materials and shaders "
                        "(default: nearest Content ancestor, otherwise input directory)")
    parser.add_argument("--output", type=Path, help="Create a new JSON report instead of writing stdout")
    args = parser.parse_args()
    if args.pass_event is not None and not args.inventory:
        parser.error("--pass-event requires --inventory")
    if args.inventory and not args.selection:
        parser.error("--inventory requires at least one selection.json")
    if not (args.selection or args.map or args.model):
        parser.error("Specify a selection.json, --map or --model")
    try:
        report = {}
        if args.selection:
            sha, events = selections(args.selection)
            report = {"captureSha256": sha, "eventCount": len(events), "events": events,
                      "limits": "Selection roles only. No inventory, resource origins and submission are unknown."}
        if args.inventory:
            add_inventory(report, args.inventory, args.pass_event)
        if args.map:
            report["scene"] = map_counts(args.map, args.content_root)
        if args.model:
            report["models"] = [model_summary(path, args.content_root) for path in args.model]
            if args.map and report["scene"]["version"] >= 6:
                root = content_directory(args.map.resolve(), args.content_root)
                for model in report["models"]:
                    model["instances"] = list(mesh_instances(report["scene"], model, root))
                    model["limits"] += (" instances lists map requests before asset loading, "
                                        "outline filtering and culling.")
        encoded = json.dumps(report, indent=2, ensure_ascii=not args.output)
        if args.output:
            with args.output.open("x", encoding="utf-8") as stream:
                stream.write(encoded + "\n")
        else:
            print(encoded)
    except (OSError, ValueError, KeyError, AttributeError, TypeError, struct.error, OverflowError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
