"""Bind verified PC pixel programs to the renderer's existing portrait pass."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re

from AlfUniforms import SOURCE, uniforms
from ShaderArchive import ShaderArchive


ROOT = Path(__file__).resolve().parents[2]
CONTENT = ROOT / "Projects/HatsuneMiku/Content"
OUTPUT = CONTENT / "Characters/Alf/Shaders/Generated"
DUMPS = ROOT / "Build/CharacterTools/AlfShaders"
PC = "PCD3D_SM6"
BASE = "44A438589FBDD0B2"
SILK = "07D23275AD1C95D24AD80B0ED3E8503472B1C1D0"
SILK_SLOT = "MI_AlfDefault_C_Body01_B02"
SURFACES = {
    "9C1C84D1A7B8A9AF6A7F452619B4FFF2785207B8": ("C_Body01_A", "C_Hat01_A"),
    "D38415DCA6AFF239BAF6A43DABB753779811FB4B": ("C_Body01_B01", "C_Body01_B03"),
    "3189E422A4D4AC896DF794B48A080974E86314E7": ("C_Body01_B04",),
    "2A8CE315E2932FD4830FC8245092645575F45DAD": ("C_Flamethrower01_A", "C_Rifle01_A",
                                                 "C_Reactor01_A", "C_Suitcase01_A"),
    "16953D89F4C0F9B8DFA4822A5A16AA40EA29DEC6": ("C_Rifle01_B", "U_Bucket01_A"),
}
SLOTS = {"MI_AlfDefault_" + k: program for program, keys in SURFACES.items() for k in keys}
MATERIALS = Path(__file__).with_name("AlfSurfaceBindings.json")


def program(directory, archive, slot, shader, event=None):
    """Check slot, pass, binary and decompiler output before reading a single instruction."""
    key = f"{PC}/{shader}"
    if shader not in archive.pass_programs(slot, PC, BASE):
        raise ValueError(f"{key} does not implement the base pass of {slot}")
    record, = (r for r in json.loads((directory / "Programs.json").read_bytes()) if r["id"] == key)
    data = (directory / record["hlsl"]).read_bytes()
    if (not record["checked"] or record["stage"] != "Pixel"
            or hashlib.sha256(data).hexdigest() != record["hlslSHA256"]
            or record["sha256"] != archive._digests[key].hex()):
        raise ValueError(f"Unverified shader {key}")
    if event:
        with Path(__file__).with_name("CapturePrograms.csv").open(encoding="utf-8-sig") as stream:
            if not any(r["Capture"] == "Feisi" and r["Slot"] == event and r["Stage"] == "Pixel"
                       and shader in r["ShaderHashes"].split("|") and slot in r["PixelMaterials"].split("|")
                       and record["sha256"] == r["BytecodeSHA256"] for r in csv.DictReader(stream)):
                raise ValueError(f"No matching capture for {slot} / {event}")
    return data.decode()


def section(text, start, end, replacement):
    pos = text.index(start)
    stop = text.index(end, pos)
    return text[:pos] + replacement + text[stop:]


def instructions(text, first, last, bindings):
    begin = text.index(f"    float _{first} =")
    end = text.index("\n", text.index(f"    float _{last} =", begin))
    code = text[begin:end]
    for token, value in bindings.items():
        if isinstance(token, int):
            code = re.sub(rf"\b_{token}\b", value, code)
        else:
            code = code.replace(token, value)
    if "_m0[" in code or "TEXCOORD" in code:
        raise ValueError("Unbound register: " + code)
    return code


def vector(first, name):
    return {first+i: f"{name}.{c}" for i, c in enumerate("xyz")}


def silk_shader(ps):
    # The capture and the client share one binary. Reuse the renderer's
    # translation of the view/lighting inputs and un-bake the material uniforms.
    text = (CONTENT / "Characters/Feisi/Shaders/Generated/Stockings.hlsl").read_text(encoding="utf-8-sig")
    parameters = """// Generated from Alf PC SM6 """ + SILK + """
float3 SilkTint = float3(1, 1, 1); // @group("Silk") @color
float SilkNormalStrength = 1; // @group("Silk")
float2 SilkWidth = float2(1, 1); // @group("Silk") @label("Width (light / shade)")
float2 SilkSmooth = float2(1, 1); // @group("Silk") @label("Smoothness (light / shade)")
float2 SilkStrength = float2(1, 1); // @group("Silk") @label("Strength (light / shade)")
float2 DetailScale = float2(1, 1); // @group("Weave")
float DetailStrength = 1; // @group("Weave")
float3 HighlightTint = float3(1, 1, 1); // @group("Weave") @color
float3 HighlightTint2 = float3(1, 1, 1); // @group("Weave") @color
float2 AnisotropyDirection = float2(0, 0); // @group("Weave")
float2 AnisotropyRoughness = float2(0.5, 0.5); // @group("Weave")
float AnisotropyOffset = 0; // @group("Weave")
float AnisotropyIntensity = 1; // @group("Weave")
float HighlightBaseBlend = 1; // @group("Weave")
float4 DividingLine = float4(0.6, 0.4, 0.5, 0.1); // @group("Lighting")
float4 LightResponse = float4(1, 1, 1, 1); // @group("Lighting")
"""
    text = section(text, "// Generated from DXIL.", "Texture2D NormalMap", parameters)
    text = text.replace("Texture2D BaseColorMap;", "Texture2D BaseColorMap; // @srgb")
    # Preshader 5F89D9DE, material floats 28..33. The normal is interpolated
    # before squaring N.V. Do not add a Fresnel term on top of this color.
    mix = instructions(ps, 1399, 1437, {
        **vector(571, "N"), **vector(522, "V"), "TEXCOORD11_centroid": "meshN",
        "_62_m0[6u].w": "SilkNormalStrength",
        "_62_m0[7u].x": "SilkWidth.y", "_62_m0[7u].y": "lower.y", "_62_m0[7u].z": "floorValue.y",
        "_62_m0[7u].w": "SilkWidth.x", "_62_m0[8u].x": "lower.x"})
    color = instructions(ps, 2694, 2709, {1647: "0.0f", 2688: "light", **vector(1395, "base"),
                                        "_62_m0[8u].y": "floorValue.x", "_62_m0[10u]": "SilkTint"})
    function = """float3 EvaluateSilk(float3 base, float3 meshN, float3 N, float3 V, float light)
{
    float2 lower = SilkWidth * (1 - SilkSmooth);
    float2 floorValue = 1 - SilkStrength;
""" + mix + "\n" + color + """
    return float3(_2707, _2708, _2709);
}

"""
    text = text.replace("FSurfaceChannels EvaluateChannels", function + "FSurfaceChannels EvaluateChannels")
    text = section(text, "    float _166 =", "    float _253 =", """    float3 silk = saturate(EvaluateSilk(_147.rgb, P.Normal.xyz, float3(_138, _139, _140),
                                         float3(_76, _77, _78), 0));
    float _245 = silk.x;
    float _247 = silk.y;
    float _249 = silk.z;
""")
    text = section(text, "    float _191 =", "    float _211 =", "")
    text = section(text, "    float _370 =", "    float _374 =", """    float shift = lerp(DividingLine.z, lerp(DividingLine.y, DividingLine.x, saturate(_336)), abs(_336));
    float _370 = saturate((DividingLine.w - 0.5 + _342.y - shift + _359 * 0.5) / (2 * DividingLine.w));
""")
    text = section(text, "    float _383 =", "    float _399 =", """    float3 silk = EvaluateSilk(_171.rgb, P.Normal.xyz, float3(_162, _163, _164),
                               float3(_112, _113, _114), _376);
    float _387 = silk.x;
    float _391 = silk.y;
    float _394 = silk.z;
""")
    text = text.replace("P.UVPair.x * 7.0f, P.UVPair.y * 6.0f", "P.UVPair.xy * DetailScale")
    text = section(text, "    float _502 =", "    float _525 =", """    float _511 = _375;
    float _520 = 1 - (1 - saturate(_336)) * (0.5 - 0.25 * LightResponse.w);
""")
    for key in (594, 598):
        text = text.replace(f"float _{key} = (-0.0f) - mad", f"float _{key} = -DetailStrength * mad")
    text = text.replace("0.300000012f - (_110 * 0.600000024f)", "AnisotropyDirection.x * (2 * _110 - 1)")
    # Dry path. The two lobes have independent widths and axes, even if the
    # captured material happened to have identical roughnesses.
    lobes = instructions(ps, 3596, 3713, {
        **vector(3558, "weave"), **vector(522, "V"), **vector(3384, "H"),
        3577: "_605", 3579: "_607", 3581: "_609", 3588: "_616", 3590: "_618", 3592: "_620",
        3467: "AnisotropyRoughness.x", 3468: "AnisotropyRoughness.y", 3391: "vh2",
        3489: "false", 3394: "0.0f", 2488: "_306", "_62_m0[20u].w": "AnisotropyOffset",
        "_62_m0[19u].x": "AnisotropyDirection.x", "_62_m0[19u].y": "(-AnisotropyDirection.x)",
        "_62_m0[21u].x": "AnisotropyDirection.y", "_62_m0[21u].y": "(-AnisotropyDirection.y)"})
    text = section(text, "    float _625 =", "    float _718 =", """    float3 weave = float3(_490, _493, _496);
    float3 V = float3(_112, _113, _114);
    float3 H = float3(_582, _583, _584);
    float vh2 = max(_589 * _589, 1e-8);
""" + lobes + """
    float _628 = _3606;
    float3 specular = lerp(1, silk, HighlightBaseBlend)
                    * (_3637 * HighlightTint + _3713 * HighlightTint2 * AnisotropyIntensity);
""")
    text = section(text, "    float _1170 =", "    Result.x =", """    float _1170 = lerp(LightResponse.x, 1, _306) * lerp(LightResponse.z, LightResponse.y, _376);
    float _1175 = 1;
""")
    for axis in "xyz":
        line, = [s for s in text.splitlines() if f"Result.{axis} = min(max(((((_1170" in s]
        text = text.replace(line, section(line, "(_1170 * ", " * (((_7", f"(_1170 * specular.{axis})"))
    return text


def bind_silk(material, binding):
    old = material["parameters"]
    params = dict(BaseColorMap=old["BaseColorMap"], NormalMap=old["NormalMap"], DetailNormal=old["DetailNormal"],
                  SurfaceMasks=old["MaterialMap"], DetailMask=old["LightingMask"], RegionMasks=old["WetMask"],
                  StreakMasks=old["Drips"], DitherNoise="Characters/Feisi/Textures/Shared_DitherNoise.dds")
    params.update(binding["parameters"])
    material.update(shader="Characters/Alf/Shaders/Generated/Stockings.hlsl", parameters=params)


LINES = {
    "AnisotropyNormal": ("Aniso Nomral Map Strength",),
    "AnisotropyRoughness": ("Aniso Roughness", "Aniso Roughness2"),
    "AnisotropyDirection": ("Aniso Dirction", "Aniso Dirction2"),
    "AnisotropyOffset": ("AnisotropyHighLight02 Offset",),
    "AnisotropyIntensity": ("AnisotropyHighLight02 Intensity",),
    "HighlightTint": tuple("AnisotropyHighLight01 Color." + c for c in "rgb"),
    "HighlightTint2": tuple("AnisotropyHighLight02 Color." + c for c in "rgb"),
    "HighlightBaseBlend": ("Aniso BaseColor Blend",),
    "HighlightSaturation": ("AnisotropyHighLight01 Saturation", "AnisotropyHighLight02 Saturation"),
    "LightIntensity": ("Light Intensity",),
    "ShadowStrength": ("Shadow Intensity",)
}


def anisotropy(ps, buffer):
    # Start at the R-mask test and stop after the RGB sum of the two lobes.
    # Identify material inputs by preshader expression, never by a common
    # register index: C_Body01_A and B01 already differ by two floats.
    k = ps.index("0.025329999")
    first = ps.rindex("\n    }", 0, ps.rindex("\n    if (", 0, k)) + 7
    last = ps.index("    float ", ps.index("\n    }\n", ps.index("0.02533029", k)) + 8)
    code = ps[first:last] + "\n".join(ps[last:].splitlines()[:3])
    variables = list(dict.fromkeys(re.findall(r"\b_\d+\b", code)))
    external = [v for v in variables if not re.search(r"\bfloat " + v + r"\b", code)]
    names = ("mask.x", "ts.x", "ts.y", "B.x", "B.y", "B.z", "L.x", "V.x", "L.y", "V.y", "L.z", "V.z",
             "N.x", "N.y", "N.z", "mask.y", "base.x", "base.y", "base.z",
             "AnisotropyRoughness.x", "AnisotropyRoughness.y")
    inputs = dict(zip(external, names, strict=True))
    internal = {v: f"_{i}" for i, v in enumerate(v for v in variables if v not in inputs)}
    mapping = {name: key + ("." + c if len(names) > 1 else "")
               for key, names in LINES.items() for name, c in zip(names, "xyzw")}

    def parameter(m):
        row, col = int(m[1]), "xyzw".index(m[2])
        return mapping[buffer["expressions"][row][col]]

    code = re.sub(r"_\d+_m0\[(\d+)u\]\.(\w)", parameter, code)
    code = re.sub(r"\b_\d+\b", lambda m: (inputs | internal)[m[0]], code)
    code = code.replace("TEXCOORD11_centroid", "meshN").replace("TEXCOORD10_centroid", "T")
    result = ", ".join(s.split()[1] for s in code.splitlines()[-3:])
    return """float3 EvaluateAnisotropy(float2 mask, float3 base, float3 ts, float3 meshN, float3 T,
                           float3 B, float3 N, float3 L, float3 V)
{
""" + code + "\n    return float3(" + result + ");\n}\n"


def bind_surface(slot, instance, archive, bindings):
    binding = bindings[slot]
    shader = SLOTS.get(slot, SILK)
    if shader != binding["program"] or shader not in archive.pass_programs(slot, PC, BASE):
        raise ValueError(f"Unexpected pixel program for {slot}")
    if slot == SILK_SLOT:
        return bind_silk(instance, binding)
    params = instance["parameters"]
    params.pop("UseMeshTangentSign", None)
    params.update(binding["parameters"])
    instance["shader"] = "Characters/Alf/Shaders/" + binding["entry"]


def generate(directory, archive, source, manifest):
    bindings = {}
    code = None
    for slot, shader in SLOTS.items():
        ps = program(directory, archive, slot, shader)
        buffer = uniforms(slot, shader, source, manifest)
        body = anisotropy(ps, buffer)
        if code is not None and body != code:
            raise ValueError(f"Different anisotropy calculation in {slot}, refusing to merge")
        code = body
        by_name = {name: v for row, nums in zip(buffer["expressions"], buffer["cb"])
                   for name, v in zip(row, nums) if name}
        params = {key: [by_name[n] for n in names] if len(names) > 1 else by_name[names[0]]
                  for key, names in LINES.items()}
        cloth = shader.startswith(("9C1C84", "D38415"))
        bindings[slot] = dict(program=shader, shaderMap=buffer["hash"],
                              entry="Cloth.hlsl" if cloth else "Weapon.hlsl", parameters=params)
    yield OUTPUT / "Anisotropy.hlsli", "// Generated from identical PC SM6 lobe calculations.\n" + \
        "".join("// " + h + "\n" for h in SURFACES) + code
    ps = program(directory, archive, SILK_SLOT, SILK, "Stockings")
    silk = uniforms(SILK_SLOT, SILK, source, manifest)
    cb = silk["cb"]
    bindings[SILK_SLOT] = dict(program=SILK, shaderMap=silk["hash"], entry="Stockings.hlsl", parameters=dict(
        SilkTint=cb[10][:3], SilkNormalStrength=cb[6][3], SilkWidth=[cb[7][3], cb[7][0]],
        SilkSmooth=[1 - cb[8][0] / cb[7][3], 1 - cb[7][1] / cb[7][0]],
        SilkStrength=[1 - cb[8][1], 1 - cb[7][2]], DividingLine=cb[9],
        LightResponse=[*cb[22][1:], cb[16][2]], DetailScale=cb[15][:2], DetailStrength=cb[18][3],
        HighlightTint=cb[17][:3], HighlightTint2=cb[20][:3], HighlightBaseBlend=cb[16][3],
        AnisotropyDirection=[cb[19][0], cb[21][0]], AnisotropyRoughness=[cb[17][3], cb[18][0]],
        AnisotropyOffset=cb[20][3], AnisotropyIntensity=cb[21][2]))
    yield OUTPUT / "Stockings.hlsl", silk_shader(ps)
    # Only share a portrait shader when the complete captured pixel program
    # matches. Read the constant buffer independently for each material map.
    for key in ("U_Face01_A", "U_Special01_A", "C_Face01_A", "C_Special01_A", "C_Skin01_A"):
        slot = "MI_AlfDefault_" + key
        skin = "Skin01" in key
        shader = ("E2F73AE16F80D373BE90762875C34871FB5D7D13" if skin else
                  "2F963684AD1035B4E3D72E603A39E5D7368527DC")
        entry = "Skin" if skin else "Face"
        program(directory, archive, slot, shader, entry)
        buffer = uniforms(slot, shader, source, manifest)
        cb = buffer["cb"]
        params = {}
        if not skin:
            params = dict(EyeOffset=[*cb[17][:3], 0], ShadowTint=[*cb[18][:3], int("Face01" in key)],
                          JawTint=[*cb[19][:3], 0], Reddening=cb[20], FaceBase=cb[0], FaceAccent=cb[1],
                          NoseBounds=cb[22], NoseShape=[*cb[23][:3], 0])
            if "Special01" in key:
                params["EyeSurface"] = [*cb[14][:2], 0, 0]
        bindings[slot] = dict(program=shader, shaderMap=buffer["hash"], entry=entry + ".hlsl", parameters=params)
    yield MATERIALS, json.dumps(bindings, indent=2, allow_nan=False) + "\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("resources", type=Path)
    parser.add_argument("--directory", type=Path, default=DUMPS)
    parser.add_argument("--source", type=Path, default=SOURCE)
    parser.add_argument("--verify", action="store_true")
    args = parser.parse_args()
    manifest = args.resources / "Alf/Client/Shaders/manifest.json"
    for path, code in generate(args.directory, ShaderArchive(args.resources / "Alf"), args.source, manifest):
        if args.verify:
            if path.read_text(encoding="utf-8") != code:
                raise SystemExit(f"Stale {path}")
        else:
            path.parent.mkdir(exist_ok=True, parents=True)
            path.write_text(code, encoding="utf-8", newline="\n")
