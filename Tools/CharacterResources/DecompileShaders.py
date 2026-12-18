"""Translate archived PC raster/compute programs to inspection HLSL and compile-check it.

Uses the bundled RenderDocBread tools. Outputs are indexed by UE program ID, not
material name: multiple instances can share a program and each has multiple passes.
Resource names and original source-level control flow are not recoverable here.
"""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import csv
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
from tempfile import TemporaryDirectory

from ShaderArchive import ShaderArchive, FORMATS, chunks


ROOT = Path(__file__).resolve().parents[2]
PROFILES = {"Vertex": "vs_6_6", "Pixel": "ps_6_6", "Compute": "cs_6_6"}


def run(*args):
    proc = subprocess.run(args, capture_output=True, timeout=90)
    if proc.returncode:
        raise ValueError((proc.stderr or proc.stdout).decode(errors="replace")[-1500:] or str(proc.returncode))
    return proc.stdout


def restore_semantics(text, source):
    # A DX signature can pack several semantics into separate lanes of one
    # register. Cross names them all TEXCOORD<location>. Recover the exact
    # semantic and index, including the first index of each array.
    blob = source.read_bytes()
    parts = chunks(blob, 32, struct.unpack_from("<I", blob, 28)[0])
    names = {}
    for tag in (b"ISGN", b"OSGN", b"ISG1", b"OSG1"):
        if tag not in parts:
            continue
        sig = parts[tag]
        count, offset = struct.unpack_from("<II", sig)
        extended = tag.endswith(b"1")
        for i in range(count):
            pos = offset + i * (32 if extended else 24) + (4 if extended else 0)
            start, index, _, _, location = struct.unpack_from("<5I", sig, pos)
            name = sig[start:sig.index(0, start)].decode("ascii")
            field = f"{name}_{index}" if index else name
            names[tag[:1].decode(), location, field.lower()] = f"{name}{index}"

    def interface(match):
        def semantic(field):
            key = match[1][0], int(field[3]), field[1].lower()
            return f"{field[1]}{field[2]} : {names[key]};"
        return re.sub(r"(\w+)(\[\d+\]|) : TEXCOORD(\d+);", semantic, match[0])

    text = re.sub(r"struct SPIRV_Cross_(Input|Output)\b[^}]*}", interface, text)
    # Some DXBC programs export both the captured field and SPIR-V's Layer
    # builtin. Fold only the duplicate output when both store the same SSA ID.
    if "uint SV_RenderTargetArrayIndex : SV_RenderTargetArrayIndex0;" in text and \
            "uint gl_Layer : SV_RenderTargetArrayIndex;" in text:
        index = re.findall(r"^ +SV_RenderTargetArrayIndex = (_\d+);$", text, re.M)
        layer = re.findall(r"^ +gl_Layer = int\((_\d+)\);$", text, re.M)
        if len(index) != 1 or index != layer:
            raise ValueError("Conflicting layer outputs in vertex shader")
        text = re.sub(r"^ +(?:uint gl_Layer : SV_RenderTargetArrayIndex|stage_output.gl_Layer = gl_Layer);\n",
                      "", text, flags=re.M)
    return text


def scalar_views(tools, spv, reflection, tmp):
    # Cross cannot flatten a dynamically indexed float[] with 4-byte
    # stride. Use its byte-address emitter on a private translation copy.
    # Only the affected scalar views change. The original SPIR-V, descriptor
    # set and binding stay authoritative for the final HLSL below.
    views = {}
    for block in reflection.get("ubos", []):
        member, = reflection["types"][block["type"]]["members"]
        if member["type"] == "float" and member["array_stride"] == 4:
            views[block["type"]] = block
    if not views:
        raise ValueError("No scalar UBO views for dynamic indexing")
    asm = tmp / "view.spvasm"
    run(tools / "spirv-dis.exe", "--raw-id", spv, "-o", asm)
    text = asm.read_text(encoding="utf-8")
    for key in views:
        pattern = f"OpDecorate %{int(key[1:])} Block"
        if text.count(pattern) != 1:
            raise ValueError(f"Cannot locate UBO decoration for {key}")
        text = text.replace(pattern, pattern.replace(" Block", " BufferBlock"))
    asm.write_text(text, encoding="utf-8", newline="\n")
    path = tmp / "view.spv"
    run(tools / "spirv-as.exe", "--preserve-numeric-ids", asm, "-o", path)
    return path, views


def sm5_buffers(text, reflection, views):
    # The DXBC frontend aliases each constant buffer for float/uint loads.
    # SPIRV-Cross cannot pack those blocks directly. Coalesce identical ranges
    # into their original b-register after --flatten-ubo.
    blocks = {r["type"]: r for r in reflection.get("ubos", [])}
    sizes = {}
    for block in blocks.values():
        key = block["set"], block["binding"]
        sizes[key] = max(sizes.get(key, 0), block["block_size"] // 16)
    # Declare all b-registers before the accessors, regardless of whether
    # the first view emitted by Cross was the scalar or the vector alias.
    declarations = "".join(
        f"cbuffer CB_{space}_{slot} : register(b{slot}, space{space}) "
        f"{{ float4 data_{space}_{slot}[{count}]; }};\n"
        for (space, slot), count in sorted(sizes.items()))

    def replace(match):
        var = match[1]
        block = blocks[var]
        return f"#define {var} data_{block['set']}_{block['binding']}"

    text = re.sub(r"^uniform float4 (\w+)\[\d+\];", replace, text, flags=re.M)
    for block in views.values():
        space, slot = block["set"], block["binding"]
        # The raw ID of the variable is distinct from its struct type ID.
        var = "_" + block["name"].split("_")[-1]
        signature = f"RWByteAddressBuffer {var} : register(u{slot}, space{space});"
        if text.count(signature) != 1:
            raise ValueError(f"Unexpected scalar buffer declaration for {var}")
        name = f"data_{space}_{slot}"
        load = f"load{var}"
        text = text.replace(signature, f"float {load}(uint offset) "
                            f"{{ return {name}[offset >> 4u][(offset >> 2u) & 3u]; }}")
        text = text.replace(f"{var}.Load<float>(", f"{load}(")
        if re.search(rf"\b{var}\b", text):
            raise ValueError(f"Unhandled access to scalar buffer {var}")
    return declarations + text


def translate(archive, output, tools, item, digest):
    source = archive.directory / item["File"]
    base = output / item["Id"]
    base.parent.mkdir(exist_ok=True, parents=True)
    spv, hlsl, binary = (base.with_suffix(ext) for ext in (".spv", ".hlsl", ".recompiled.dxil"))
    platform = item["Format"]
    result = dict(id=item["Id"], stage=item["Stage"], source=item["File"], sha256=digest)
    try:
        run(tools / "dxil-spirv.exe", source, "--output", spv)
        cross = tools / "spirv-cross.exe"
        # This Windows build can truncate large writes to stdout. Use its
        # file writer for both outputs, then publish only complete text.
        with TemporaryDirectory(dir=output) as directory:
            tmp = Path(directory)
            raw = tmp / "cross.txt"
            run(cross, spv, "--reflect", "--output", raw)
            reflection = json.loads(raw.read_bytes())
            base.with_suffix(".json").write_text(json.dumps(reflection, indent=2) + "\n", encoding="utf-8")
            flags = ["--hlsl", "--shader-model", "66", "--output", raw]
            views = {}
            if platform == "dxbc":
                flags.append("--flatten-ubo")
            try:
                run(cross, spv, *flags)
            except ValueError as exc:
                if platform != "dxbc" or "Array stride for dynamic indexing" not in str(exc):
                    raise
                alternate, views = scalar_views(tools, spv, reflection, tmp)
                run(cross, alternate, *flags)
            text = raw.read_text(encoding="utf-8")
        if platform == "dxbc":
            text = sm5_buffers(text, reflection, views)
        text = restore_semantics(text, source)
        hlsl.write_text(f"// {item['File']}\n// SHA-256 {digest}\n" + text, encoding="utf-8", newline="\n")
        result.update(hlsl=hlsl.relative_to(output).as_posix(), lines=text.count("\n"),
                      hlslSHA256=hashlib.sha256(hlsl.read_bytes()).hexdigest())
        run(tools / "dxc.exe", "-T", PROFILES[item["Stage"]], "-E", "main", "-Fo", binary, hlsl)
        result["checked"] = True
    except (ValueError, KeyError, subprocess.TimeoutExpired) as exc:
        result.update(checked=False, error=str(exc))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("role", type=Path, help="CharacterResources/<role> directory")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--tools", type=Path, default=ROOT / "Build/Bin/Dist/Tools/RenderDocBread/replaylab/tools")
    parser.add_argument("--jobs", type=int, default=6)
    args = parser.parse_args()
    archive = ShaderArchive(args.role)
    programs, bindings = {}, []
    for platform in reversed(FORMATS):
        for material, item, digest in archive.material_programs(platform):
            if item["Stage"] in PROFILES:
                programs[item["Id"]] = item, digest
                bindings.append((material, platform, item["Stage"], item["Bytes"], item["Id"] + ".hlsl", digest))
    args.output.mkdir(exist_ok=True, parents=True)
    with (args.output / "Materials.csv").open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["Material", "Platform", "Stage", "Bytes", "HLSL", "BytecodeSHA256"])
        writer.writerows(sorted(bindings, key=lambda row: (row[:3], -row[3])))
    work = sorted(programs.values(), key=lambda pair:
                  (pair[0]["Stage"] != "Pixel", pair[0]["Format"] != "dxil", -pair[0]["Bytes"]))
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        results = list(pool.map(lambda pair: translate(archive, args.output, args.tools, *pair), work))
    (args.output / "Programs.json").write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    print(Counter((r["id"].split("/")[0], r["stage"], r["checked"]) for r in results))
    if any(not r["checked"] for r in results):
        raise SystemExit("Check Programs.json for translation or compilation failures")


if __name__ == "__main__":
    main()
