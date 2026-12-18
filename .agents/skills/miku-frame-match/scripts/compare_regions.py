"""Measure local RGB error in equal-size 8-bit PNGs. Ignores alpha. No implicit alignment."""
import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from PIL import Image


# Source pixels, left/top inclusive, right/bottom exclusive. Context boxes, not masks.
REPLAY_6532 = "e8cf024ad0f0c80b8dc368350f42282408742d90701e16eb84349927c297220a"
BOXES_6532 = {
    "face": (1750, 570, 1980, 770),
    "cheeks": (1815, 655, 1925, 708),
    "eyes": (1750, 586, 1975, 655),
    "hair": (1620, 480, 2110, 590),
    "horns": (1615, 250, 2070, 475),
    "leftCollar": (1240, 730, 1640, 1095),
    "clothing": (1600, 960, 1980, 1320),
    "hemGlow": (995, 1490, 1635, 1760),
    "backdrop": (850, 265, 1260, 675),
}
REPLAY_6369 = "7426585590f433f5c81e7e57fe6e3d07db1de87d938cf42974ad9a9ef1ff79be"
BOXES_6369 = {
    "face": (1725, 555, 1960, 755),
    "cheeks": (1795, 645, 1905, 695),
    "eyes": (1728, 570, 1955, 645),
    "hair": (1603, 460, 2080, 576),
    "horns": (1596, 240, 2055, 461),
    "leftCollar": (1228, 722, 1630, 1089),
    "clothing": (1573, 945, 1961, 1301),
    "hemGlow": (958, 1458, 1605, 1725),
    "backdrop": (835, 265, 1260, 658),
}
PRESETS = {REPLAY_6532: ("frame6532", BOXES_6532), REPLAY_6369: ("frame6369", BOXES_6369)}


def load(path):
    with path.open("rb") as stream:
        header = stream.read(26)
        if (header[:8] != b"\x89PNG\r\n\x1a\n" or len(header) < 26
                or header[24] != 8 or header[25] not in (2, 6)):
            raise ValueError("Expected an 8-bit RGB or RGBA PNG: " + str(path))
        stream.seek(0)
        digest = hashlib.sha256()
        for block in iter(lambda: stream.read(2 ** 20), b""):
            digest.update(block)
        stream.seek(0)
        with Image.open(stream) as image:
            rgb = image.convert("RGB")
    sha = digest.hexdigest()
    return rgb, {"path": str(path.resolve()), "sha256": sha,
                 "archivedReplay": PRESETS[sha][0] if sha in PRESETS else None}


def boxes_for(ref_hash, custom, width, height):
    if not custom:
        if ref_hash in PRESETS and (width, height) == (3840, 2160):
            return PRESETS[ref_hash][1]
        raise ValueError("No preset for this reference. Supply --roi name=left,top,right,bottom")
    boxes = {}
    for item in custom:
        name, _, raw = item.partition("=")
        bounds = tuple(int(value) for value in raw.split(","))
        if not name.strip() or name in boxes or len(bounds) != 4:
            raise ValueError("Expected a unique name and four coordinates: " + item)
        x0, y0, x1, y1 = bounds
        if not (0 <= x0 < x1 <= width and 0 <= y0 < y1 <= height):
            raise ValueError("Invalid or out-of-bounds region: " + item)
        boxes[name] = bounds
    return boxes


def measure(reference, rendered, box):
    diff = np.asarray(rendered.crop(box), dtype=np.float32) - reference
    peak = np.abs(diff).max(axis=2)
    return {
        "mae": float(np.abs(diff).mean(dtype=np.float64)),
        "rmse": float(np.sqrt(np.mean(diff * diff, dtype=np.float64))),
        "p95MaxChannelError": float(np.percentile(peak, 95)),
        "percentWithin2": float(np.mean(peak <= 2) * 100),
        "biasRGB": diff.mean(axis=(0, 1), dtype=np.float64).tolist(),
    }


def compare(args):
    reference, ref_id = load(args.reference)
    flip = getattr(args, "flip_reference_y", False)
    if flip:
        reference = reference.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
    regions = boxes_for(ref_id["sha256"], args.roi, *reference.size)
    report = {"reference": ref_id, "extent": reference.size, "units": "RGB8",
              "referenceFlippedY": flip,
              "preset": None if args.roi else ref_id["archivedReplay"], "regions": {}}
    renders = {}
    for role, path in (("actual", args.actual), ("before", args.before)):
        if path is None:
            continue
        image, info = load(path)
        if image.size != reference.size:
            raise ValueError("Render extent {} does not match reference {}: {}".format(
                image.size, reference.size, path))
        info["sameFileBytesAsReference"] = info["sha256"] == ref_id["sha256"]
        if info["archivedReplay"]:
            info["warning"] = "Archived replay used as render. Do not claim engine fidelity from this comparison."
        elif info["sameFileBytesAsReference"]:
            info["warning"] = "Identical reference and render bytes. Verify the render source independently."
        report[role] = info
        renders[role] = image
    for name, box in regions.items():
        expected = np.asarray(reference.crop(box), dtype=np.float32)
        entry = report["regions"][name] = {"box": box}
        for role, image in renders.items():
            entry[role] = measure(expected, image, box)
        if "before" in entry:
            entry["maeDelta"] = entry["actual"]["mae"] - entry["before"]["mae"]
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("actual", type=Path)
    parser.add_argument("--before", type=Path, help="Earlier render with identical capture settings")
    parser.add_argument("--flip-reference-y", action="store_true",
                        help="Flip only the reference vertically before cropping, as in CompareFrames.py")
    parser.add_argument("--roi", action="append",
                        help="Repeat name=x0,y0,x1,y1 in render coordinates (exclusive end); overrides defaults")
    parser.add_argument("--output", type=Path, help="Optional new JSON file in an existing directory")
    args = parser.parse_args()
    try:
        encoded = json.dumps(compare(args), ensure_ascii=False, indent=2)
        if args.output:
            with args.output.open("x", encoding="utf-8") as out:
                out.write(encoded + "\n")
        print(encoded)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
