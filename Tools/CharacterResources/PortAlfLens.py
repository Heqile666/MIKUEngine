"""Translate Alf's SM6 rifle lens base pass and bind its three live textures."""
import argparse
from pathlib import Path
import re

from AlfUniforms import SOURCE, uniforms
from PortAlfSurfaces import DUMPS, OUTPUT, program
from ShaderArchive import ShaderArchive


LENS_SLOT = "MI_AlfDefault_C_Rifle01_C"
LENS = "D212D83B308090BA0E7CD17902419659C764BAE0"
TEXTURES = {"NormalMap": "T_nor_gravity_Crystal", "BaseColorMap": "T_Fire", "RefractionMap": "q_nois01a"}


def bind_lens(instance):
    # D212D83 samples Central Tex and Refraction Map. M_FlowingStar is
    # a legacy override absent from this compiled material's texture table.
    params = instance["parameters"]
    for key, asset in TEXTURES.items():
        if Path(params[key]).stem != asset:
            raise ValueError(f"Unexpected lens texture {key}: {params[key]}")
    for key in ("FlowMap", "FlowSpeed", "FlowStrength"):
        params.pop(key, None)
    instance["shader"] = "Characters/Alf/Shaders/Generated/Lens.hlsl"
    # Opacity Masked Value = 1 disables the dither clip in the PC program.
    # The alpha of the animated central texture does not control coverage.
    instance["alphaMode"] = "OPAQUE"
    instance.pop("alphaCutoff", None)
    return instance


def lens_parameters(record):
    # These are the cooked expression names, not assumed register offsets.
    # The material cbuffer is b3 on this program (b4 on hair and cloth).
    uniform = {expr: (i, c, value) for i, (row, values) in enumerate(zip(record["expressions"], record["cb"]))
               for c, expr, value in zip("xyzw", row, values) if expr}
    declarations = []
    mapping = {}

    def key(name):
        slot, c, _ = uniform[name]
        return f"_51_m0[{slot}u].{c}"

    def field(name, expressions, annotation="", default=None):
        values = [uniform[e][2] for e in expressions] if default is None else default
        kind = "float" if len(values) == 1 else f"float{len(values)}"
        items = ", ".join(f"{v:.9g}" for v in values)
        init = items if len(values) == 1 else f"{kind}({items})"
        declarations.append(f"{kind} {name} = {init};" + (" // " + annotation if annotation else ""))
        for e, c in zip(expressions, "xyzw"):
            mapping[key(e)] = name if len(values) == 1 else f"{name}.{c}"

    def vector(name, source, channels="rgba", annotation=""):
        field(name, [source + "." + c for c in channels], annotation)

    def band(name, source):
        high = f"({source} Width + {source} Smooth)"
        low = f"({source} Width - {source} Smooth)"
        a, b = uniform[high][2], uniform[low][2]
        field(name, (), '@label("Width / smoothness")', [(a + b) * 0.5, (a - b) * 0.5])
        mapping[key(high)] = f"({name}.x + {name}.y)"
        mapping[key(low)] = f"({name}.x - {name}.y)"

    vector("NormalUV", "Normal Tilling and Offset")
    field("NormalStrength", ["Normal Intensity"])
    for channel, c in zip("rgb", "xyz"):
        mapping[key("Base Color." + channel)] = "draw.baseColorFactor." + c
    mapping["_51_m0[1u].yzw"] = "draw.baseColorFactor.rgb"
    field("Metallic", ["Metallic"], "@range(0, 1)")
    roughness = "max(Roughness, 0.0700000003)"
    field("Roughness", [roughness], "@range(0.07, 1)")
    mapping[key(roughness)] = "max(Roughness, 0.07f)"
    field("LightIntensity", ["LightIntensity"])
    field("RotatorSpeed", ["Rotator Speed"], '@group("Central texture")')
    vector("CenterUV", "Central Tex Tilling and Offset")
    field("ParallaxStrength", ["Parallax Strength"])
    vector("PannerSpeed", "Panner Speed", "rg")
    field("UsePanner", ["Choose Rotator or Panner"], "@range(0, 1)")
    field("CentralContrast", ["Central Texture Contrast"])
    field("CenterBrightening", ["Central Texture Center Brighten Strength"])
    field("CentralIntensity", ["Central Tex Total Intensity"])
    band("CenterBand", "Central Refract Color")
    vector("CenterTint", "Center Color Tint", "rgb", "@color")
    vector("EdgeTint", "Edge Color Tint", "rgb", "@color")
    field("RefractionNormal", ["Refraction Normal Strength"], '@group("Refraction")')
    vector("RefractionUV", "Refraction UV Tilling&Offset")
    field("RefractionSlowdown", ["Refraction SlowDown"])
    field("RefractionStrength", ["Refraction Strength"])
    band("RefractionBand", "Refraction")
    if uniform["Opacity Masked Value"][2] < 0.99:
        raise ValueError("Lens needs the active temporal dither pass")
    for expr in uniform:
        mapping.setdefault(key(expr), f"{uniform[expr][2]:.9g}")
    return "\n".join(declarations), mapping


def block(code, first, last):
    def position(key):
        entry, = re.finditer(rf"^    float4? _{key} =", code, re.M)
        return entry.start()
    return code[position(first):code.index("\n", position(last))]


def translate(code, bindings):
    # Only bind external values. All computations between those boundaries
    # retain their original scalar instructions and channel order.
    pattern = r"\b(?:_\d+_m0\[\d+u\]\.[xyzw]+|TEXCOORD\d*_centroid|TEXCOORD|_\d+)\b"
    code = re.sub(pattern, lambda m: bindings.get(m[0], m[0]), code)
    defined = set(re.findall(r"\b(?:float[234]?|bool) (_\d+) =", code))
    unbound = set(re.findall(r"\b_\d+\b", code)) - defined
    if unbound or "_m0[" in code or "TEXCOORD" in code or ".Load(" in code:
        raise ValueError(f"Unmapped lens input: {sorted(unbound)}")
    return code


def generate(directory, archive, source=SOURCE):
    code = program(directory, archive, LENS_SLOT, LENS)
    record = uniforms(LENS_SLOT, LENS, source, archive.directory / "manifest.json")
    if ("cbuffer _49_51 : register(b3, space0)" not in code or
            [t["asset"] for t in record["textures"][:3]] != list(TEXTURES.values())):
        raise ValueError("Unexpected SM6 lens register layout")
    fields, inputs = lens_parameters(record)
    for i, name in enumerate(TEXTURES):
        if f"Texture2D<float4> _{27+i} : register(t{12+i}, space0);" not in code:
            raise ValueError(f"Unexpected SM6 lens binding for {name}")
        inputs[f"_{27+i}"] = name
    inputs.update({"TEXCOORD": "input.uv", "TEXCOORD11_centroid": "input.normal",
                   "TEXCOORD10_centroid": "input.tangent.xyz", "_54": "anisotropicWrap"})
    for i, axis in enumerate("xyz"):
        inputs[f"_{165+i}"] = f"B.{axis}"
    normal = translate(block(code, 379, 422), inputs)

    # The two UE shadow tests, irradiance and directional light come from
    # the portrait renderer. Miku's HDR targets precede exposure correction.
    for i, axis in enumerate("xyz"):
        for base, value in ((361, "V"), (1546, "keyRadiance"), (1584, "L"),
                            (1471, "stage.Diffuse"), (420, "normal")):
            inputs[f"_{base+i}"] = f"{value}.{axis}"
        inputs[f"_{1401+2*i}"] = f"stage.Diffuse.{axis}"
        inputs[f"_{2190+i}"] = inputs[f"_{2084+i}"] = "0.0f"
    inputs.update({"_600": "0.0f", "_1514": "1.0f", "_1534": "key.diffuseScale",
                   "_1557": "shadow", "_1652": "shadow", "_1691": "key.specularScale",
                   "_2201": "false", "_2517": "1.0f", "_36_m0[155u].z": "view.worldTimeSeconds",
                   "_36_m0[421u].x": "1.0f", "_36_m0[454u].y": "0.0f"})
    # Both passes compute this same normal. The second decode is normalized
    # after multiplication by the tangent frame in the source terminator.
    for i, axis in enumerate("xyz"):
        inputs[f"_{1619+i}"] = f"normal.{axis}"

    sections = [(426, 441), (1515, 1517), (1549, 1551), (1587, 1602), (1626, 1639),
                (1654, 1679), (1696, 1937), (2220, 2510), (2518, 2673), (2732, 2734)]
    main = "\n".join(block(code, first, last) for first, last in sections)
    # The shipped refraction width is 2 and both endpoints are exactly 2.
    # Facing^2 and the cubic Fresnel term are below that threshold. The
    # limiting saturated ramp is therefore zero for every fragment.
    for register in (2428, 2448, 2494):
        pattern = rf"float _{register} = clamp\((.*) / (.*), 0.0f, 1.0f\);"
        main, count = re.subn(pattern, rf"float _{register} = LensRamp(\1, \2);", main)
        if count != 1:
            raise ValueError(f"Cannot identify ramp _{register}")
    main = translate(main, inputs)
    return f"""// @domain Surface
// Generated by Tools/CharacterResources/PortAlfLens.py
// Alf PCD3D_SM6 Pixel {LENS}
// Material map {record['hash']}  b3
Texture2D NormalMap; // @default(normal)
Texture2D BaseColorMap; // @srgb @label("Central texture")
Texture2D RefractionMap; // @default(gray)
{fields}
#include "../../../../Shaders/Surfaces/Client/PortraitLightingParameters.hlsli" // @parameters
#include "../../../../Shaders/Surfaces/Portrait/PortraitLighting.hlsli"

float LensRamp(float numerator, float span)
{{
    if (span == 0.0f) {{ return numerator > 0.0f ? 1.0f : 0.0f; }}
    return clamp(numerator / span, 0.0f, 1.0f);
}}

float3 LensNormal(VertexOutput input, float3 B)
{{
{normal}
    return float3(_420, _421, _422);
}}

float4 DepthNormalsPSMain(VertexOutput input, out float4 surfaceMask : SV_Target1) : SV_Target0
{{
    float3 B = cross(input.normal, input.tangent.xyz) * input.tangent.w;
    surfaceMask = PortraitSurfaceMask(0);
    return float4(LensNormal(input, B) * 0.5 + 0.5, 1);
}}

float4 PSMain(VertexOutput input) : SV_Target0
{{
    float3 B = cross(input.normal, input.tangent.xyz) * input.tangent.w;
    float3 normal = LensNormal(input, B);
    float3 V = GetPortraitView(input);
    ViewUniforms view = GetViewUniforms();
    SceneLight key = GetPortraitKeyLight();
    float3 L;
    float attenuation;
    EvaluateLight(key, input.worldPosition, L, attenuation);
    float3 keyRadiance = key.color * key.intensity * attenuation;
    float shadow = view.hasShadows ? SampleSceneShadow(input.worldPosition, normal, view.shadowLightIndex) : 1;
    FPortraitLighting stage = EvaluatePortraitLighting(input, normal, 48, 0);
{main}
    return SurfaceOutput(float3(_2732, _2733, _2734), 1.0f);
}}
"""


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("resources", type=Path, help="CharacterResources directory")
    parser.add_argument("--directory", type=Path, default=DUMPS)
    parser.add_argument("--source", type=Path, default=SOURCE)
    parser.add_argument("--verify", action="store_true")
    args = parser.parse_args()
    text = generate(args.directory, ShaderArchive(args.resources / "Alf"), args.source)
    path = OUTPUT / "Lens.hlsl"
    if args.verify:
        if path.read_text(encoding="utf-8") != text:
            raise SystemExit(f"Stale {path}")
    else:
        path.parent.mkdir(exist_ok=True, parents=True)
        path.write_text(text, encoding="utf-8", newline="\n")
