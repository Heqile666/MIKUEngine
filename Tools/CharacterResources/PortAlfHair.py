"""Port the two Alf SM6 cartoon base-pass pixel programs to the project surface ABI.

The generated functions retain the decompiler's SSA names. Bind material
constants, engine lighting, and the live head frame at the program boundary.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re

from AlfUniforms import MANIFEST, SOURCE, material_values, read, uniforms


OUTPUT = Path(__file__).resolve().parents[2] / "Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Generated/Hair.hlsli"
REAR = "B270E406F6C83AA9F55E558005B5F637D496740A"
FRONT = "39C22E9CDC043A0FAAF07069F0CD6B5D0720F95F"
REAR_ALT = "834BAD5E266B009D431E68400860D44C2A502A34"


def block(lines, first, last):
    def index(key):
        pos, = [i for i, line in enumerate(lines) if re.match(rf"    (?:precise )?float[234]? _{key} =", line)]
        return pos
    return "\n".join(lines[index(first):index(last) + 1])


def canonical(text):
    """Ignore only the numeric allocation of registers when comparing permutations."""
    names = {}
    return re.sub(r"\b_(\d+)", lambda m: "_" + str(names.setdefault(m[1], len(names))), text)


def material_fields():
    """Map client parameter names to the editable fields of Hair.hlsl."""
    names = {
        "Normal Intensity": "NormalStrength",
        "Extra SpN Range": "ExtraCorrection.x",
        "Kajiya1 Extra SpNormal Correction Strength": "ExtraCorrection.y",
        "Extra SpN Smooth": "ExtraSmooth",
        "Scatter Front Mask": "ScatterMasks.x", "Scatter Up Mask": "ScatterMasks.y",
        "Scatter Down Mask": "ScatterMasks.z", "Scatter Radius": "ScatterRadius",
        "Scatter Strength": "ScatterStrength", "Scatter Flatten Shading": "ScatterFlatten",
        "Scatter Opacity": "ScatterOpacity", "OpacityBrow Shade Opacity Intensity": "BrowTransmission.y",
        "OpacityBrow Light Opacity Intensity": "BrowTransmission.x",
        "BaseKajiya_ Normal Detail": "BaseNormalDetail", "BaseKajiya Blend Mode": "BaseBlend",
        "BaseKajiya_SpecularShift": "BaseLobe.x", "BaseKajiya Roughness": "BaseLobe.y",
        "BaseKajiya_Width": "BaseLobe.z", "BaseKajiya_Smooth": "BaseLobe.w",
        "FresnelWidth": "FacingRange.x", "FresnelSmooth": "FacingRange.y",
        "Kajiya1_Total Width": "Band1.x", "Kajiya1_Total_Smooth": "Band1.y",
        "Kajiya1_Inner Width": "BandInner.x", "Kajiya1_Inner Color Smooth": "BandInner.y",
        "Kajiya1 EdgeColor in Shade Brighten": "StrandShade",
        "Kajiya2_Width": "Band2.x", "Kajiya2_Smooth": "Band2.y", "Kajiya2 ON-OFF": "StrandStrength",
        "Lines_Shift": "LineBand.x", "Lines_Width": "LineBand.y", "Lines_Smooth": "LineBand.z",
        "Center_Brighten Strength": "StrandBrighten.x", "Center_Brighten Strength in Shade": "StrandBrighten.y",
        "Center_Brighten Normal Detail": "StrandDetail.x", "Edge_Brighten Normal Detail": "StrandDetail.y",
        "Edge_Brighten Strength": "RimStrength", "Edge_Brighten width": "RimWidth",
        "Edge_Brighten smooth": "EdgeSmooth",
    }

    def vector(source, target, channels="rgb"):
        for lane, component in zip(channels, "xyzw"):
            names[f"{source}.{lane}"] = f"{target}.{component}"

    for source, target in (("Extra SpNormal Offset", "ExtraOffset"), ("Scatter Position Offset", "ScatterPosition"),
                           ("Scatter Color", "ScatterTint"), ("BaseKajiya_Color", "BaseHighlightTint"),
                           ("Kajiya1_Inner Color", "HighlightTint"), ("Kajiya1_Edge Color", "StrandEdge"),
                           ("Kajiya2_Color", "StrandTint"), ("Lines_Color", "LineTint")):
        vector(source, target)
    vector("Lines_Tilling&Offset", "LineScale", "rg")
    for i, axis in enumerate("xy", 1):
        names[f"Kajiya{i} SpNormal Correction Strength"] = f"StrandCorrection.{axis}"
        names[f"Kajiya{i}_Specular Shift"] = f"StrandShift{i}"
        names[f"Kajiya{i} Roughness"] = f"StrandRoughness{i}"
        for j, layer in enumerate(("Jitter", "Jitter2"), 1):
            prefix = f"Kajiya{i}_{layer}"
            vector(prefix + " Tilling&Offset", f"JitterUV{i}{j}", "rgba")
            names[prefix + " Strength"] = f"JitterStrength{i}.{'xy'[j-1]}"
    return names


def literal(value):
    text = f"{value:.9g}"
    return text + ("f" if "." in text or "e" in text else ".0f")


def constants(record, source, program):
    # Use the actual b4 preshader of this shader map. Keep exposed parameters
    # live inside products and ramps, fold all other lanes to cooked floats.
    instance, = [item for item in read(source / "Bindings.json") if item["name"] == record["material"]]
    params, _ = material_values(instance, read(source / (record["hash"] + ".json")))
    original = {name: value for group in params for value, name in group}
    fields = material_fields()
    token = re.compile("|".join(re.escape(k) for k in sorted(original, key=len, reverse=True)))

    def lane(row, component):
        index = "xyzw".index(component)
        value = record["cb"][row][index]
        expr = record["expressions"][row][index]
        if value is None or expr is None:
            raise ValueError(f"Unassigned b4[{row}].{component} for {record['material']}")
        if not any(k in fields for k in token.findall(expr)):
            return literal(value)
        return token.sub(lambda m: fields.get(m[0], literal(original[m[0]])), expr)

    values = {}
    for key, row, swizzle in re.findall(r"(_63_m0\[(\d+)u\]\.([xyzw]+))", program):
        components = [lane(int(row), c) for c in swizzle]
        values[key] = components[0] if len(components) == 1 else ", ".join(components)
    return values


def translate(body, inputs, material, tables):
    values = constants(material, tables, body)
    for k, name in inputs.items():
        values[f"_{k}" if isinstance(k, int) else k] = name
    pattern = r"\b(?:_\d+_m0\[\d+u\]\.[xyzw]+|TEXCOORD\d+_centroid|_\d+)\b"
    body = body.replace("TEXCOORD[0u]", "p.uv")
    body = re.sub(pattern, lambda m: values.get(m[0], m[0]), body)
    declared = set(re.findall(r"\bfloat[234]? (_\d+) =", body))
    unbound = set(re.findall(r"\b_\d+\b", body)) - declared
    if unbound or any(x in body for x in ("_m0[", "TEXCOORD", "PRIMITIVE_ID", ".Load(", "SV_Target")):
        raise ValueError(f"Unbound hair inputs in {material['material']}: {sorted(unbound)}")
    return body


def port(program, source, front, tables, manifest):
    name = "Front" if front else "Rear"
    shift = int(front)
    slot = f"MI_AlfDefault_C_Hair01_A0{1 + shift}"
    material = uniforms(slot, program, tables, manifest)
    if (material["platform"] != "SP_PCD3D_SM6" or "PCD3D_SM6/" + program not in material["programs"] or
            "cbuffer _61_63 : register(b4, space0)" not in source):
        raise ValueError(f"Unexpected material constant buffer in {slot}")
    textures = material["textures"]
    if (textures[7]["asset"] != "T_Jitter_Combined_N" or
            "Texture2D<float4> _36 : register(t21, space0);" not in source):
        raise ValueError(f"Unexpected packed hair texture in {slot}")
    frame = {"TEXCOORD10_centroid": "T", "TEXCOORD11_centroid": "N",
             253: "B.x", 254: "B.y", 255: "B.z"}
    normal = translate(block(source, 604 + shift, 640 + shift), {**frame, 597 + shift: "sampleXY"}, material, tables)
    output = [f"// Hair01_A0{1 + shift}  {program}", f"// Material map  {material['hash']}",
              f"float3 Decode{name}HairNormal(float2 sampleXY, float3 N, float3 T, float3 B)",
              "{", normal, f"    return float3(_{638+shift}, _{639+shift}, _{640+shift});", "}", ""]

    # The engine works in metres relative to the scene. Hair inputs use
    # centimetres relative to the animated head, with world tile and head
    # translation both zero. Preserve the shader's normalized radial frames.
    inputs = {k: "p." + v for k, v in frame.items()}
    inputs.update({32: "HighlightMask", 33: "LightingMask", 34: "HairMask", 36: "StripeMasks",
                   37: "StrandLines", 66: "anisotropicWrap",
                   2121 + shift: "0.0f", 3241 + shift: "p.occlusion", 3251 + shift: "p.shadow",
                   2534 + shift: "0.0f", 2556 + shift: "0.0f", 2578 + shift: "0.0f"})
    for i, c in enumerate("xyz"):
        inputs[f"_43_m0[110u].{c}"] = "0.0f"
        inputs[f"_43_m0[113u].{c}"] = f"(-p.camera.{c})"
        inputs[473+i] = "p.position." + c
        inputs[589+shift+i] = "p.V." + c
        inputs[638+shift+i] = "p.normal." + c
        inputs[2531+shift+i] = "p.up." + c
        inputs[3025+shift+i] = "p.L." + c
        for j, axis in enumerate(("up", "forward", "right")):
            inputs[((3061, 3071, 3081), (3087, 3090, 3093), (3099, 3102, 3105))[i][j]+shift] = f"p.{axis}.{c}"
        if front:
            inputs[2008+i] = f"p.albedo.{c}"
            inputs[4140+2*i] = f"(_{3640+i} * p.light.{c})"
        else:
            inputs[3928+2*i] = f"(p.albedo.{c} * p.light.{c})"
        inputs[(4013 if front else 3834)+i] = f"p.key.{c}"
        inputs[(4228 if front else 4017)+i] = f"p.light.{c}"
        inputs[(4282 if front else 4069)+i] = f"p.light.{c}"
    # Miku evaluates the key/fill scales in the scene lighting function.
    inputs[4012 if front else 3833] = "1.0f"
    inputs[4211 if front else 4000] = "1.0f"
    parts = [block(source, 2859 + shift, 2870 + shift), block(source, 3028 + shift, 3053 + shift),
             block(source, 3112, 3171 + shift)]
    if front:
        # Evaluate the front program's own scatter sphere and opacity,
        # including the original view-to-strand angle and second terminator.
        inputs.update({6123: "p.alpha", 6143: "p.up", 6162: "p.forward", 6181: "p.right",
                       6144: "p.up.x", 6163: "p.forward.x", 6182: "p.right.x",
                       6147: "0.0f", 6166: "0.0f", 6185: "0.0f", 6597: "p.shadow", 6615: "0.0f",
                       3626: "_6382", 3491: "_6258", 3492: "_6259", 3493: "_6260"})
        for i, c in enumerate("xyz"):
            inputs[470+i] = f"(p.position.{c} - p.camera.{c})"
            inputs[6636+i] = "p.L." + c
        parts.extend([block(source, 3481, 3483), block(source, 3576, 3576),
                      block(source, 3802, 3804), block(source, 6189, 6400),
                      block(source, 6639, 6721), block(source, 3628, 3642), block(source, 4023, 4101),
                      block(source, 4302, 5400)])
        target, = [line for line in source if line.strip().startswith("SV_Target.w =")]
        parts.append(target.replace("SV_Target.w =", "float opacity ="))
        result = "float4(lerp(float3(_5398, _5399, _5400), float3(_5293, _5294, _5295), _4036), opacity)"
    else:
        # The source bounds come from the primitive buffer and TEXCOORD1.
        # The project instead stores the same limits in HairBounds.
        inputs[4432] = "p.height"
        parts.extend([block(source, 3624, 3626), block(source, 3844, 3889),
                      block(source, 4089, 4406), block(source, 4435, 5262)])
        result = "float4(lerp(float3(_5260, _5261, _5262), float3(_5256, _5257, _5258), _2861), 1.0f)"
    output.extend([f"float4 Evaluate{name}Hair(FAlfHairInputs p)", "{",
                   translate("\n".join(parts), inputs, material, tables), f"    return {result};", "}"])
    return "\n".join(output)


def generate(directory, tables=SOURCE, manifest=MANIFEST):
    programs = {r["id"]: r for r in json.loads((directory / "Programs.json").read_bytes())}
    with (directory / "Materials.csv").open(encoding="utf-8", newline="") as stream:
        bindings = {(r["Material"], r["HLSL"]): r["BytecodeSHA256"] for r in csv.DictReader(stream)
                    if r["Platform"] == "PCD3D_SM6" and r["Stage"] == "Pixel"}

    def source(program, suffix):
        record = programs["PCD3D_SM6/" + program]
        material = "MI_AlfDefault_C_Hair01_" + suffix
        data = (directory / record["hlsl"]).read_bytes()
        if (not record["checked"] or record["stage"] != "Pixel" or
                bindings[material, record["hlsl"]] != record["sha256"] or
                hashlib.sha256(data).hexdigest() != record["hlslSHA256"]):
            raise ValueError(f"Missing or unverified HLSL for {material} {program}")
        return data.decode().splitlines()

    rear, front = source(REAR, "A01"), source(FRONT, "A02")
    alt = source(REAR_ALT, "A01")
    for start, end, other_start, other_end in [(604, 640, 773, 809), (4089, 5262, 4768, 5939)]:
        if canonical(block(rear, start, end)) != canonical(block(alt, other_start, other_end)):
            raise ValueError(f"Rear hair permutations diverged at _{start}")
    return ("// Generated by Tools/CharacterResources/PortAlfHair.py from Alf PCD3D_SM6 Pixel.\n\n" +
            port(REAR, rear, False, tables, manifest) + "\n\n" + port(FRONT, front, True, tables, manifest) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--source", type=Path, default=SOURCE, help="Alf uniform expression tables")
    parser.add_argument("--manifest", type=Path, default=MANIFEST, help="Client/Shaders/manifest.json")
    parser.add_argument("--verify", action="store_true")
    args = parser.parse_args()
    text = generate(args.directory, args.source, args.manifest)
    if args.verify:
        if OUTPUT.read_text(encoding="utf-8") != text:
            raise SystemExit("Generated hair functions are out of date")
    else:
        OUTPUT.parent.mkdir(exist_ok=True, parents=True)
        OUTPUT.write_text(text, encoding="utf-8", newline="\n")
