"""Compare active VMD tracks with a PMD or PMX without modifying either file."""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct

from ExportPmdSkeleton import text


def field(raw):
    return raw.split(b"\0", 1)[0]


def motion_tracks(path):
    data = path.read_bytes()
    if len(data) < 50 or not data.startswith(b"Vocaloid Motion Data 0002"):
        raise ValueError(f"Expected a VMD 0002 file: {path}")
    cursor = 50
    tracks = {}
    # Translation and quaternion xyz determine bone activity. Ignore identity w and interpolation.
    for kind, layout in (("bone", "<15s4x6f68x"), ("morph", "<15s4xf")):
        record = struct.Struct(layout)
        if cursor + 4 > len(data):
            raise ValueError(f"Missing {kind} count in {path}")
        count, = struct.unpack_from("<I", data, cursor)
        cursor += 4
        end = cursor + count * record.size
        if end > len(data):
            raise ValueError(f"Truncated {kind} section in {path}")
        active = set()
        for name, *values in record.iter_unpack(memoryview(data)[cursor:end]):
            name = field(name)
            if name not in active and any(abs(v) > 1e-6 for v in values):
                active.add(name)
        tracks[kind] = active
        cursor = end
    return field(data[30:50]), tracks


def encoded(name):
    if isinstance(name, bytes):
        return field(name)
    try:
        return name.encode("cp932")
    except UnicodeEncodeError:
        return None


def compare(model, is_pmd, target, tracks):
    # VMD can cut a CP932 character in half. Compare fixed-width bytes before decoding.
    name = encoded(model.name)
    header = "different"
    if name and name[:20] == target:
        header = "prefix" if len(target) == 20 else "equal"
    result = dict(model=text(model.name), target=text(target), target_hex=target.hex(),
                  header_match=header)
    for kind, items in (("bone", model.bones), ("morph", model.morphs)):
        names = Counter()
        for item in items:
            if kind == "morph" and is_pmd and item.type == 0:
                continue
            key = encoded(item.name)
            if key:
                names[key[:15]] += 1
        used = tracks[kind]
        result[kind] = dict(total=len(used), matched=sum(names[k] == 1 for k in used),
                            unmatched=sorted(text(k) for k in used if not names[k]),
                            ambiguous=sorted(text(k) for k in used if names[k] > 1))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--model", type=Path, required=True)
    parser.add_argument("--motion", type=Path, nargs="+", required=True)
    args = parser.parse_args()
    suffix = args.model.suffix.lower()
    if suffix not in (".pmd", ".pmx"):
        parser.error("Expected a PMD or PMX model")
    try:
        if suffix == ".pmd":
            from pymeshio.pmd import reader
        else:
            from pymeshio.pmx import reader
    except ImportError:
        parser.exit(1, "Install pymeshio==3.0.1 to read PMD and PMX files.\n")
    model = reader.read_from_file(str(args.model))
    reports = {str(p): compare(model, suffix == ".pmd", *motion_tracks(p)) for p in args.motion}
    print(json.dumps(reports, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
