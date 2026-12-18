"""Evaluate Alf's cooked material preshaders offline using CUE4Parse tables.

Inputs are Source/Bindings.json (instance layers in child-to-parent order),
Source/<MapHash>.json (FUniformExpressionSet), and Client/Shaders/manifest.json.
Run with --verify to compare every evaluated buffer with the existing export.
For example, --material MI_AlfDefault_C_Body01_B02 --program 07D23275 prints
the stockings buffer. A program prefix must identify one map for that material.

Values come from material instances and their defaults. View, light and other
runtime uniforms belong to separate buffers. Unwritten lanes remain null.
"""
import argparse
from functools import lru_cache
import json
import math
from pathlib import Path
import struct


ROOT = Path(__file__).resolve().parents[2]
WORK = ROOT / "Build/CharacterTools/AlfUniforms"
SOURCE = WORK / "Source"
MANIFEST = ROOT.parent / "sandlance/Build/CharacterResources/Alf/Client/Shaders/manifest.json"


@lru_cache(maxsize=None)
def read(path):
    return json.loads(Path(path).read_bytes())


def f32(number):
    return struct.unpack("<f", struct.pack("<f", number))[0]


def scalar(value, expr):
    return [(f32(value), expr)]


def vector(value, expr):
    if isinstance(value, list):
        return [(f32(x), f"{expr}.{lane}") for lane, x in zip("rgba", value)]
    return scalar(value, expr)


def combine(a, b, operation, symbol):
    # UE broadcasts scalars when mixing scalar and vector shader values.
    if len(a) == 1:
        a = a * len(b)
    if len(b) == 1:
        b = b * len(a)
    result = []
    for (x, left), (y, right) in zip(a, b, strict=True):
        expr = f"({left} {symbol} {right})" if len(symbol) == 1 else f"{symbol}({left}, {right})"
        result.extend(scalar(operation(x, y), expr))
    return result


ARITHMETIC = {
    0x04: (float.__add__, "+"), 0x05: (float.__sub__, "-"),
    0x06: (float.__mul__, "*"), 0x07: (float.__truediv__, "/"),
    0x09: (min, "min"), 0x0A: (max, "max"),
}


def evaluate(code, parameters):
    """Interpret the numeric opcodes present in the exported SM5 and SM6 tables."""
    data = bytes.fromhex(code)
    stack = []
    i = 0
    while i < len(data):
        op = data[i]
        i += 1
        if op == 0x02:  # Constant, EShaderValueType.Float1 .. Float4
            count = data[i]
            if not 1 <= count <= 4:
                raise ValueError(f"Unsupported constant type {count}")
            values = struct.unpack_from(f"<{count}f", data, i + 1)
            i += 1 + 4 * count
            stack.append([(v, f"{v:.9g}") for v in values])
        elif op == 0x03:  # Parameter
            index, = struct.unpack_from("<H", data, i)
            i += 2
            stack.append(parameters[index])
        elif op in ARITHMETIC:
            b, a = stack.pop(), stack.pop()
            stack.append(combine(a, b, *ARITHMETIC[op]))
        elif op == 0x0B:
            hi, lo, value = stack.pop(), stack.pop(), stack.pop()
            stack.append(combine(combine(value, lo, max, "max"), hi, min, "min"))
        elif op == 0x13:
            terms = combine(stack.pop(), stack.pop(), float.__mul__, "*")
            stack.append(scalar(sum(v for v, _ in terms), " + ".join(s for _, s in terms)))
        elif op == 0x18:
            value = stack.pop()
            norm = math.sqrt(sum(v * v for v, _ in value))
            expr = "normalize(" + ", ".join(s for _, s in value) + ")"
            stack.append(vector([v / norm if norm else 0 for v, _ in value], expr))
        elif op in (0x19, 0x1A):
            label = "saturate" if op == 0x19 else "abs"
            stack.append([(min(1., max(0., x)) if op == 0x19 else abs(x), f"{label}({s})")
                          for x, s in stack.pop()])
        elif op == 0x24:  # ComponentSwizzle has four source indices, including padding.
            count, *indices = struct.unpack_from("<5B", data, i)
            i += 5
            value = stack.pop()
            stack.append([value[k] for k in indices[:count]])
        elif op == 0x25:  # AppendVector
            b = stack.pop()
            stack.append(stack.pop() + b)
        else:
            raise ValueError(f"Unsupported preshader opcode 0x{op:02X} at {i-1}")
    if len(stack) != 1:
        raise ValueError(f"Unexpected stack depth {len(stack)}")
    return stack[0]


def material_values(instance, table):
    overrides = {}
    references = []
    for layer in reversed(instance["layers"]):
        if "referenced" in layer:
            references = layer["referenced"]
            continue
        for kind in ("scalar", "vector", "texture"):
            for item in layer[kind]:
                overrides[kind, item["name"].casefold()] = item["value"]

    parameters = []
    for p in table["parameters"]:
        if p["i"] != len(parameters):
            raise ValueError("Non-sequential material parameter index")
        key = p["type"].lower(), p["name"].casefold()
        parameters.append(vector(overrides.get(key, p["val"]), p["name"]))
    textures = []
    for t in table["textures"]:
        name = t["name"]
        value = overrides.get(("texture", name.casefold()))
        if not value and 0 <= t["index"] < len(references):
            value = references[t["index"]]
        textures.append({"parameter": name, "asset": value})
    return parameters, textures


def buffer(instance, table, programs):
    parameters, textures = material_values(instance, table)
    values = [[None] * 4 for _ in range(table["size"])]
    formulas = [[None] * 4 for _ in range(table["size"])]
    for op in table["ops"]:
        result = evaluate(op["code"], parameters)
        for field in op["fields"]:
            width = int(field["type"].removeprefix("Float"))
            for n in range(width):
                row, col = divmod(field["offset"] + n, 4)
                if values[row][col] is not None:
                    raise ValueError(f"Overlapping preshader fields at {row}.{col}")
                value, expression = result[field["index"] + n]
                values[row][col] = value
                formulas[row][col] = expression
    return {"material": instance["name"], "owner": instance["owner"], "hash": table["hash"],
            "platform": table["platform"], "programs": programs, "cb": values,
            "expressions": formulas, "textures": textures}


def tables(source, manifest):
    archive = read(manifest)
    programs = {m["MapHash"]: m["Programs"] for m in archive["ShaderMaps"]}
    expected = {(b["Material"], b["MapHash"]) for b in archive["MaterialBindings"]}
    instances = read(source / "Bindings.json")
    actual = {(b["name"], h) for b in instances for h in b["maps"]}
    if actual != expected:
        raise ValueError(f"Different material bindings: {sorted(actual ^ expected)}")
    for instance in instances:
        for key in instance["maps"]:
            table = read(source / f"{key}.json")
            if table["hash"] != key:
                raise ValueError(f"Mismatched shader map {key}")
            yield instance, table, programs[key]


def uniforms(material, program, source=SOURCE, manifest=MANIFEST):
    """Select by material name and shader hash prefix (or exact shader map hash)."""
    candidates = []
    for instance, table, ids in tables(source, manifest):
        if instance["name"] != material:
            continue
        if program.upper() == table["hash"] or any(p.split("/")[-1].startswith(program.upper()) for p in ids):
            candidates.append((instance, table, ids))
    if len(candidates) != 1:
        raise ValueError(f"{material} / {program}: expected one map, found {len(candidates)}")
    return buffer(*candidates[0])


def export(source, manifest, output, verify):
    materials = set()
    maps = set()
    count = 0
    for instance, table, ids in tables(source, manifest):
        record = buffer(instance, table, ids)
        name, key = record["material"], record["hash"]
        path = output / name / f"{key}.json"
        data = (json.dumps(record, ensure_ascii=False, allow_nan=False, indent=2) + "\n").encode()
        if not path.is_file() or path.read_bytes() != data:
            if verify:
                raise ValueError(f"Missing or different buffer: {path}")
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        materials.add(name)
        maps.add(key)
        count += 1
    print(f"{len(materials)} materials, {len(maps)} shader maps, {count} material buffers")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=SOURCE)
    parser.add_argument("--manifest", type=Path, default=MANIFEST)
    parser.add_argument("--output", type=Path, default=WORK / "Evaluated")
    parser.add_argument("--verify", action="store_true")
    parser.add_argument("--material")
    parser.add_argument("--program")
    args = parser.parse_args()
    if args.material or args.program:
        if not (args.material and args.program):
            parser.error("--material and --program must be specified together")
        print(json.dumps(uniforms(args.material, args.program, args.source, args.manifest),
                         indent=2, ensure_ascii=False, allow_nan=False))
    else:
        export(args.source, args.manifest, args.output, args.verify)
