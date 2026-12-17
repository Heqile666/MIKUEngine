"""Specialize captured constant buffers without changing a shader's calculations.

This produces an intermediate HLSL file for a capture port. It is not a replacement
for the runtime shader importer: textures and the mesh interface still need binding.
"""
import argparse
from ConversionFiles import work_directory
import json
from pathlib import Path
import re
import struct
import subprocess


def read_json(file):
    return json.loads(file.read_text(encoding="utf-8-sig"))


def align_register(offset):
    return (offset + 15) & ~15


class ConstantTypes:
    def __init__(self, source):
        self.structs = {}
        for name, body in re.findall(r"struct\s+(\w+)\s*\{(.*?)\};", source, re.S):
            self.structs[name] = self.fields(body)

    @staticmethod
    def fields(body):
        pattern = r"(?:(row_major|column_major)\s+)?(\w+)\s+(\w+)(?:\[(\d+)\])?\s*(?::\s*packoffset\(c(\d+)(?:\.([xyzw]))?\))?\s*;"
        return [(major, kind, name, int(count or 0),
                 16 * int(register) + 4 * "xyzw".index(component or "x") if register else None)
                for major, kind, name, count, register, component in re.findall(pattern, body)]

    def primitive(self, kind):
        match = re.fullmatch(r"(float|uint|int|bool)([1-4])?(?:x([1-4]))?", kind)
        if not match:
            return None
        return match[1], int(match[2] or 1), int(match[3] or 0)

    def size(self, kind, major="", count=0):
        primitive = self.primitive(kind)
        if primitive:
            base, rows, columns = primitive
            size = (rows if major == "row_major" else columns) * 16 if columns else rows * 4
        else:
            size = align_register(self.structure_layout(kind)[1])
        return align_register(size) * count if count else size

    def structure_layout(self, kind):
        cursor, members = 0, []
        for major, member_type, name, count, explicit in self.structs[kind]:
            primitive = self.primitive(member_type)
            size = self.size(member_type, major, count)
            if explicit is not None:
                cursor = explicit
            elif count or not primitive or primitive[2] or cursor % 16 + size > 16:
                cursor = align_register(cursor)
            members.append((major, member_type, name, count, cursor))
            cursor += size
        return members, cursor

    @staticmethod
    def word(raw, offset, base):
        bits = struct.unpack_from("<I", raw, offset)[0]
        if base == "float":
            return "asfloat(0x{:08x}u)".format(bits)
        if base == "int":
            return "asint(0x{:08x}u)".format(bits)
        if base == "bool":
            return "true" if bits else "false"
        return "0x{:08x}u".format(bits)

    def initializer(self, kind, raw, offset, major="", count=0):
        if count:
            stride = align_register(self.size(kind, major))
            return "{\n" + ",\n".join(self.initializer(kind, raw, offset + i * stride, major)
                                          for i in range(count)) + "\n}"
        primitive = self.primitive(kind)
        if not primitive:
            members, size = self.structure_layout(kind)
            return "{" + ", ".join(self.initializer(member_type, raw, offset + start, member_major, member_count)
                                    for member_major, member_type, name, member_count, start in members) + "}"
        base, rows, columns = primitive
        if not columns:
            values = [self.word(raw, offset + 4 * i, base) for i in range(rows)]
        else:
            values = [self.word(raw, offset + (r * 16 + c * 4 if major == "row_major" else c * 16 + r * 4), base)
                      for r in range(rows) for c in range(columns)]
        return values[0] if len(values) == 1 else kind + "(" + ", ".join(values) + ")"


def specialize(export, event, output, cross):
    output = work_directory(output)
    bindings = read_json(export / ("Bindings/EID_{}/bindings.json".format(event)))
    shader = next(name for name in bindings["shaders"] if "_pixel." in name)
    output.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run([str(cross), str(export / shader), "--hlsl", "--shader-model", "66", "--output", str(output)], check=True)
    source = output.read_text(encoding="utf-8")
    types = ConstantTypes(source)
    receipts = []

    def replace_buffer(match):
        name, binding, space, body = match.groups()
        reference = next(value for value in bindings["constants"]["ShaderStage.Pixel"]
                         if value["binding"] == int(binding) and value["set"] == int(space))
        raw = (export / reference["rawPath"]).read_bytes()
        fields = types.fields(body)
        declarations = []
        for major, kind, variable, count, offset in fields:
            if offset is None:
                raise ValueError("Missing packoffset for " + variable)
            initializer = types.initializer(kind, raw, offset, major, count)
            declarations.append("static const {} {}{} = {};".format(kind, variable, "[{}]".format(count) if count else "", initializer))
        receipts.append({"binding": int(binding), "space": int(space), "source": reference["rawPath"], "fields": len(fields)})
        return "// Captured constant buffer {} ({} bytes).\n".format(name, len(raw)) + "\n".join(declarations)

    source = re.sub(r"cbuffer\s+(\w+)\s*:\s*register\(b(\d+),\s*space(\d+)\)\s*\{(.*?)\};",
                    replace_buffer, source, flags=re.S)
    # Flat integer varyings (instance IDs) are constant for the selected draw.
    bundle_path = export / ("Meshes/EID_{}/bundle.json".format(event))
    if bundle_path.exists():
        bundle = read_json(bundle_path)["mesh"]
        raw = (bundle_path.parent / "postvs_vertices.bin").read_bytes()
        inputs = dict(re.findall(r"\buint\s+(\w+)\s*:\s*TEXCOORD(\d+)", source))
        for name, location in inputs.items():
            attribute = next((value for value in bundle["postVSLayout"] if value["name"] == "_output" + location), None)
            if not attribute:
                continue
            values = {struct.unpack_from("<I", raw, index * bundle["postVSStride"] + attribute["offset"])[0]
                      for index in bundle["sourceVertexIndices"]}
            if len(values) != 1:
                raise ValueError("Expected a constant instance ID, found " + str(values))
            source = source.replace(name + " = stage_input." + name + ";", name + " = " + str(values.pop()) + "u;")
    output.write_text(source, encoding="utf-8")
    output.with_suffix(".constants.json").write_text(json.dumps(receipts, indent=2), encoding="utf-8")
    return len(receipts)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path)
    parser.add_argument("event", type=int)
    parser.add_argument("output", type=Path)
    parser.add_argument("--spirv-cross", required=True, type=Path)
    args = parser.parse_args()
    count = specialize(args.export.resolve(), args.event, args.output.resolve(), args.spirv_cross.resolve())
    print(json.dumps({"event": args.event, "output": str(args.output), "constantBuffers": count}))
