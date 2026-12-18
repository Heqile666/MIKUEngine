"""Join capture selections to Inspect, trace candidate pass events and count Map components."""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import re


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


def map_counts(path):
    data = read(path)
    if data["version"] == 4:
        level = data["persistentLevel"]
        actors, active = level["actors"], level["worldSettings"]["activeCamera"]
    elif data["version"] == 2:
        actors, active = data["entities"], data.get("activeCamera")
    else:
        raise ValueError("Expected a v4 Map or v2 scene")
    groups = defaultdict(list)
    for i, actor in enumerate(actors):
        components = actor["components"] if data["version"] == 4 else actor
        # Include new component types without needing a new script for every engine revision.
        excluded = {"transform"} if data["version"] == 4 else {"name", "parent", "visible", "folder", "transform"}
        for key in sorted(components.keys() - excluded):
            groups[key].append({"index": i, "name": actor["name"], "visible": actor.get("visible")})
    return {"file": str(path), "actorCount": len(actors), "activeCamera": active,
            "declaredCounts": {k: len(v) for k, v in groups.items()}, "actorsByComponent": groups}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("selection", nargs="+", type=Path, help="One or more selection.json files")
    parser.add_argument("--inventory", type=Path, help="Same-frame inventory.json produced by Inspect")
    parser.add_argument("--pass-event", type=int, metavar="EID",
                        help="List earlier and later candidate events for one Draw or Dispatch in --inventory")
    parser.add_argument("--map", type=Path, help="Count declared components in an existing .map or .scene")
    parser.add_argument("--output", type=Path, help="Create a new JSON report instead of writing stdout")
    args = parser.parse_args()
    if args.pass_event is not None and not args.inventory:
        parser.error("--pass-event requires --inventory")
    try:
        sha, events = selections(args.selection)
        report = {"captureSha256": sha, "eventCount": len(events), "events": events,
                  "limits": "Selection roles only. No inventory, resource origins and submission are unknown."}
        if args.inventory:
            add_inventory(report, args.inventory, args.pass_event)
        if args.map:
            report["scene"] = map_counts(args.map)
        encoded = json.dumps(report, indent=2, ensure_ascii=not args.output)
        if args.output:
            with args.output.open("x", encoding="utf-8") as stream:
                stream.write(encoded + "\n")
        else:
            print(encoded)
    except (OSError, ValueError, KeyError, AttributeError, TypeError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
