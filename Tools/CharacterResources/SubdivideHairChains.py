"""Subdivide weighted, long hair spans into articulated links. Requires NumPy.

Point --out at an empty staging directory. Apply the glTF, binary, follower
and secondary motion files together. To play the original clips, the engine
must accept transparent translation-only intermediates in the bind hierarchy.
"""

import argparse
import json
from pathlib import Path
import re

import numpy as np

from RefineHairChains import Skin


def split_weights(stream, spans, original_count, source):
    """Partition each parent influence without changing any other bone's weight."""
    name, points, joints, weights = stream
    old_j, old_w = joints.copy(), weights.copy()
    # Move the parent's contribution to successive link centres along the bind axis.
    # Never discard a smaller influence to make room for a new one.
    for k in range(4):
        for parent, (origin, vector, palette) in spans.items():
            ids = np.flatnonzero((old_j[:, k] == parent) & (old_w[:, k] > 0))
            if not len(ids):
                continue
            t = (points[ids] - origin) @ vector / np.dot(vector, vector)
            x = np.clip(t * len(palette) - .5, 0, len(palette) - 1)
            a = x.astype(int)
            mix = x - a
            free = np.argmin(weights[ids], axis=1)
            ok = (x > 0) & ((mix == 0) | (weights[ids, free] == 0))
            ids, a, mix, free = ids[ok], a[ok], mix[ok], free[ok]
            joints[ids, k] = palette[a]
            weights[ids, k] = old_w[ids, k] * (1 - mix)
            blend = mix > 0
            i, f = ids[blend], free[blend]
            joints[i, f] = palette[a[blend] + 1]
            weights[i, f] = old_w[i, k] - weights[i, k]
    # A helper rotating by identity has exactly its original parent's skin
    # transform. Collapse this equivalence class to verify animation playback.
    mapped = np.r_[np.arange(original_count), source].astype(int)[joints]
    for k in range(4):
        before = np.sum(old_w * (old_j == old_j[:, k, None]), axis=1)
        after = np.sum(weights * (mapped == old_j[:, k, None]), axis=1)
        if not np.allclose(before, after, atol=2e-7, rtol=0):
            raise ValueError(f"Joint weights changed for {name}")
    changed = np.count_nonzero((joints != old_j).any(axis=1))
    if changed:
        print(f"{name}: {changed} reweighted vertex records")


def insert(model, additions, replacements):
    model.extend(additions)
    for (parent, child), extra in replacements.items():
        p, q = (model.joints[model.ids[n]] for n in (parent, child))
        first, last = (model.joints[model.ids[n]] for n in (extra[0], extra[-1]))
        children = model.nodes[p]["children"]
        children.remove(first)
        children[children.index(q)] = first
        model.nodes[last]["children"] = [q]
        # Helpers have identity rotation and scale. The product of their
        # translations and the shortened original local bind is unchanged.
        node = model.nodes[q]
        offset = np.sum([model.nodes[model.joints[model.ids[n]]]["translation"]
                         for n in extra], axis=0)
        old = np.array(node["translation"])
        remaining = (old - offset).astype(np.float32)
        if not np.allclose(remaining + offset, old, atol=1e-7, rtol=0):
            raise ValueError(f"Reference translation changed on {child}")
        node["translation"] = remaining.tolist()


def subdivide(args):
    model = Skin(args.mesh.resolve())
    models = [model, *(Skin(path.resolve()) for path in args.follower)]
    for m in models:
        if args.out.resolve() == m.path.parent:
            raise ValueError("Select a staging folder separate from the model directory")
        if m.names != model.names or m.children != model.children or not np.allclose(m.inverse, model.inverse):
            raise ValueError(f"Follower does not share the original skeleton: {m.path}")
        if m.data.get("animations"):
            raise ValueError("Embedded glTF animations require updating local translation tracks")
    if not .01 <= args.spacing <= .5:
        raise ValueError("Spacing must be in metres, between 0.01 and 0.5")

    preset = model.path.with_suffix(".secondarymotion")
    text = preset.read_text(encoding="utf-8-sig")
    settings = json.loads(text)
    layers = settings.get("hairSurface", {}).get("layers", [])
    slots = {slot for group in layers for slot in group}
    streams = list(model.streams(slots))
    original_count = len(model.names)
    source, additions, spans, replacements = [], [], {}, {}
    for chain in settings["chains"]:
        for parent, child in zip(chain["joints"], chain["joints"][1:]):
            p, q = model.ids[parent], model.ids[child]
            origin = model.bind[p, :3, 3]
            vector = model.bind[q, :3, 3] - origin
            count = round(np.linalg.norm(vector) / args.spacing)
            if count < 2:
                continue
            if child not in model.children[parent]:
                raise ValueError(f"{child} is not a direct child of {parent}")
            local = model.nodes[model.joints[q]].get("translation")
            if local is None or not np.allclose(model.bind[p, :3, :3] @ local, vector, atol=1e-5):
                raise ValueError(f"Expected a TRS bind for {child}")
            # Require real vertex support beyond each proposed pivot.
            # Avoid manufacturing an unweighted extra link on sparse cards.
            samples = []
            for _, points, joints, weights in streams:
                active = ((joints == p) & (weights >= .25)).any(axis=1)
                t = (points[active] - origin) @ vector / np.dot(vector, vector)
                samples.extend(zip(t, weights[active].min(axis=1) == 0))
            while count >= 2:
                # Packed vertices may transfer their entire contribution to
                # the distal link. Only split a weight when a slot is free.
                support = np.zeros(count, dtype=int)
                for t, free in samples:
                    x = min(count - 1, max(0., t * count - .5))
                    if free or x == int(x):
                        for i in {int(x), int(np.ceil(x))}:
                            if abs(x - i) <= .75:
                                support[i] += 1
                if support[1:].min() >= 3:
                    break
                count -= 1
            if count < 2:
                continue
            if p in spans:
                raise ValueError(f"Cannot split multiple branches of the same driver {parent}")
            delta = (np.asarray(local) / count).astype(np.float32)
            extra = []
            first = original_count + len(additions)
            for i in range(1, count):
                name = f"{child}__span{i:02d}"
                additions.append((extra[-1] if extra else parent, name, delta))
                source.append(p)
                extra.append(name)
            replacements[parent, child] = extra
            spans[p] = origin, vector, np.array([p, *range(first, first + count - 1)])
            print(f"{parent}: {np.linalg.norm(vector):.3f} m -> {count} spans")
    if not spans:
        raise ValueError("No long weighted hair spans eligible for subdivision")
    support = np.zeros(original_count + len(additions))
    for stream in streams:
        split_weights(stream, spans, original_count, source)
        _, _, joints, weights = stream
        np.add.at(support, joints, weights)
    if np.any(support[original_count:] <= 0):
        raise ValueError("A new link received no skin weights. Increase the target spacing.")
    for m in models:
        insert(m, additions, replacements)

    # Preserve the JSON formatting of all unrelated configuration.
    def expand(names):
        result = []
        for i, name in enumerate(names):
            if i:
                result.extend(replacements.get((names[i - 1], name), []))
            result.append(name)
        return result

    def replace(match):
        names = json.loads(match[2])
        output = expand(names)
        return match[0] if names == output else match[1] + json.dumps(output, ensure_ascii=False)

    updated = re.sub(r'("joints"\s*:\s*)(\[[^\]]*\])', replace, text)
    for chain in settings["chains"]:
        chain["joints"] = expand(chain["joints"])
    if json.loads(updated) != settings:
        raise ValueError("Unexpected preset formatting")
    args.out.mkdir(parents=True, exist_ok=True)
    for m in models:
        m.save(args.out)
    (args.out / preset.name).write_text(updated, encoding="utf-8", newline="\n")
    print(f"{original_count} -> {len(model.names)} joints, {len(spans)} subdivided spans")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mesh", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--follower", type=Path, action="append", default=[])
    parser.add_argument("--spacing", type=float, default=.08, help="Target span length in metres")
    subdivide(parser.parse_args())
