"""Bind Alf's animated pupil to the portrait shader used for the same PC program.

Run with the directory produced by DecompileShaders.py. Generation checks
the compiled shader, material preshaders and texture order. Importing the
material itself only needs the project's ordinary client and stage assets.
"""
import argparse
import hashlib
import json
from math import isclose
from pathlib import Path
import re

from AlfLighting import SDF_DIRECTION_LOCATOR, apply_material_lighting


ROOT = Path(__file__).resolve().parents[2]
CONTENT = ROOT / "Projects/HatsuneMiku/Content"
PORTRAIT = CONTENT / "Shaders/Surfaces/Portrait"
SHADER = "Characters/Alf/Shaders/Generated/Iris.hlsl"
CORNEA_SHADER = "Characters/Alf/Shaders/Generated/Cornea.hlsl"
SLOT = "MI_AlfDefault_U_Pupil01_A"
PROGRAM = "335D9F7C5F4B2F897A77EB52D003395EB0F5A0E2"
CORNEA = "CAA8315B3912DE6B579AF28E7AA6ECC8EAF4D2DE"
# Feisi E9061 and Cinderella E10231, CapturePrograms.csv.
DIGEST = "3c64ca564fcdaba382172a1b640b1e6317f7b291d8c96009a79527028c137421"
CORNEA_DIGEST = "3c0d30c0283aa0f1017f45a6dbcc6676e0999bd84f8a4b8aa939a26506bd9be0"


def pupil_inputs(source):
    if "IrisBase" in source:
        return {k: source[k] for k in ("BaseColorMap", "DirectionMask", "RadialMask", "Parallax",
                                       "IrisBase", "IrisTint", "Caustic", "EyeShape")}
    # The imported client material carries the instance overrides. The
    # unmodified lanes below are MIT_Eye defaults, checked against b3 below.
    return {
        "BaseColorMap": source["BaseColorMap"],
        "DirectionMask": source["FaceShadow"],
        "RadialMask": source["EyeHighlights"],
        "Parallax": [1 / max(1e-5, source["ParallaxRadius"]), 1 / max(1e-5, 1 - source["ParallaxHardness"]),
                     source["ParallaxStrength"]],
        "IrisBase": [source["CausticNormal"], source["LightRoughness"], source["ShadeRoughness"], 0],
        "IrisTint": [*source["CausticTint"], source["CausticLight"]],
        "Caustic": [source["CausticShade"], source["CausticStrength"], 1],
        "EyeShape": [1, 0, 0, 1],
    }


def iris_material(content, surface, head=None, portrait=True):
    stage = json.loads((content / "Characters/Feisi/Materials/Iris.mat").read_bytes())
    params = pupil_inputs(surface["parameters"])
    params["DitherNoise"] = stage["parameters"]["DitherNoise"]
    if head:
        params.update(head, FaceShadowAnchors="Characters/Alf/Textures/Face_ShadowAnchors.dds")
    if not portrait or not head:
        return dict(surface, shader=SHADER, parameters=params)
    params = {key: value for key, value in stage["parameters"].items()
              if key.startswith(("Spot", "Local", "Reflection")) or key in
              ("EnvironmentBRDF", "FogHeight", "SkyTint", "DitherNoise", "CastBias", "FaceShadowTransition")}
    # The pupil is part of the face layer and samples the same two groups
    # of shadow anchors, transformed by the animated head.
    apply_material_lighting(params, "Face")
    params.update(head, SDFDirectionLocator=SDF_DIRECTION_LOCATOR,
                  FaceShadowAnchors="Characters/Alf/Textures/Face_ShadowAnchors.dds")
    params.update(pupil_inputs(surface["parameters"]))
    return dict(surface, shader=SHADER, parameters=params, renderState=stage["renderState"])


def program_source(directory, program, digest):
    record, = [r for r in json.loads((directory / "Programs.json").read_bytes())
               if r["id"] == "PCD3D_SM6/" + program]
    code = (directory / record["hlsl"]).read_bytes()
    if (record["sha256"] != digest or not record["checked"]
            or hashlib.sha256(code).hexdigest() != record["hlslSHA256"]):
        raise ValueError(f"Unverified SM6 eye pixel program {program}")
    return code.decode()


def validate(directory):
    from AlfUniforms import uniforms

    table = uniforms(SLOT, PROGRAM)
    cb = table["cb"]
    source = json.loads((CONTENT / f"Characters/Alf/Client/Materials/{SLOT}.mat").read_bytes())["parameters"]
    params = pupil_inputs(source)
    assets = [Path(params[k]).stem for k in ("BaseColorMap", "DirectionMask", "RadialMask")]
    if assets + ["Good64x64TilingNoiseHighFreq"] != [t["asset"] for t in table["textures"]]:
        raise ValueError("Iris t12–t15 bindings differ from the material shader map")
    # The shared program specializes the opaque pupil with an unmodified
    # base map, no manual SDF override and zero procedural emissive blend.
    checks = {0: params["Parallax"], 1: [1, 1, 1, 0], 2: [0, 0.7, 0.21, 0], 3: [0] * 4,
              4: [0, 0, 0, 0.9], 5: [0, 0, 0.1, 0], 6: params["IrisBase"], 7: params["IrisTint"],
              8: [*params["Caustic"], 0], 9: [1] * 4, 10: [1, 0.4, 0, 1],
              11: params["EyeShape"][:2], 12: [0, 0, 0, 1], 13: [1]}
    for row, expected in checks.items():
        if not all(isclose(value, cb[row][i], abs_tol=1e-6) for i, value in enumerate(expected)):
            raise ValueError(f"Iris material b3[{row}] differs from the portrait implementation")
    return program_source(directory, PROGRAM, DIGEST)


def generate(directory):
    source = validate(directory)
    text = (PORTRAIT / "Iris.hlsl").read_text(encoding="utf-8")
    face = (PORTRAIT / "Face.hlsl").read_text(encoding="utf-8")

    def replace(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError(f"Changed shared iris shader near {old[:48]!r}")
        text = text.replace(old, new)

    # Use the same portrait representation of the shared DXIL, including
    # coverage, depth and the deferred eye mask. Rebase its local includes.
    replace('#include "PortraitParameters.hlsli" // @parameters', '''#include "Lighting/BoneTransform.hlsli"
float4 HeadRotation = float4(0, 0, 0, 1); // @primitiveData
float4 HeadPosition = float4(0, 0, 0, 0); // @primitiveData
Texture2D BaseColorMap; // @group("Iris") @srgb''')
    replace('Texture2D RadialMask; // @group("Iris") @default(gray)',
            'Texture2D RadialMask; // @group("Iris") @srgb @default(gray)')
    replace('#include "PortraitLighting.hlsli"', '#include "PortraitKeyLight.hlsli"')
    replace('GetPortraitView(Input)', 'GetSurfaceViewDirection(Input.worldPosition)')
    text = text.replace('#include "Portrait', '#include "../../../../Shaders/Surfaces/Portrait/Portrait')
    replace('float4 FaceLightRotation = float4(0.0, 0.0, 0.0, 1.0);',
            '''float3 SDFDirectionLocator = float3(0, 0, 0); // @group("Iris")
float3 Parallax = float3(2.5, 1.66666663, 0.1);
float3 Caustic = float3(1, 0.5, 1);''')
    replace('float4(0.453125, 0.248631999, 0.312887013, 1.5)', 'float4(0.59375, 0.188862, 0.108235, 2)')
    replace('float4(1.0, 0.349999994, 0.449999988, 0.0)', 'float4(2, 0.35, 0.45, 0)')
    replace('mul(Rotation, HeadForwardLocal));', 'mul(Rotation, RotateByBone(HeadForwardLocal, HeadRotation)));')
    replace('mul(Rotation, HeadUpLocal));', 'mul(Rotation, RotateByBone(HeadUpLocal, HeadRotation)));')
    replace('2.5 * length(Input.uv - 0.5)) * (5.0 / 3.0)', 'Parallax.x * length(Input.uv - 0.5)) * Parallax.y')
    replace('Input.uv - 0.1 * Scale', 'Input.uv - Parallax.z * Scale')
    # Reuse the face's joint-relative basis, offset and local shadow binding.
    old = text[text.index('    float4 Center ='):text.index('    float4 KeyEnergy =')]
    pose = face[face.index('    float3 Offset = BoneOffset('):face.index('    float4 KeyEnergy =')]
    replace(old, pose)
    old = text[text.index('    // The material light override'):text.index('    float4 LightDirection =')]
    locator = face[face.index('    if (any(SDFDirectionLocator'):face.index('    float4 LightDirection =')]
    replace(old, '    float3 Adjusted = KeyDirection.xyz;\n' + locator)
    replace('Model.localToWorld, HeadForwardLocal)), Light, Index);',
            'Model.localToWorld, Forward)), Light, Index, HeadRotation, Offset);')
    # Bind the decompiled caustic depth response to this pass's visibility
    # and reciprocal-depth convention. Keep both limits from b3[8].
    response = source[source.index('    float _2185 ='):source.index('    float _2220;')]
    for old, new in (("_51_m0[7u].w", "IrisTint.w"), ("_51_m0[8u]", "Caustic"),
                     ("_1939", "_542"), ("_1745", "_47"), ("_2196", "_752")):
        response = response.replace(old, new)
    if "_m0[" in response:
        raise ValueError("Unbound material input in iris caustic response")
    replace('    float _741 = (IrisTint.w + (-1.0f)) * _542;\n', '')
    replace(next(line for line in text.splitlines() if 'float _752 =' in line), response.rstrip())
    return f"// Generated by PortAlfIris.py from PC SM6 {PROGRAM}.\n" + text


def generate_cornea(directory):
    """Specialize CAA8315B for Alf's transparent eye overlay and its local head pose."""
    from AlfUniforms import uniforms

    source = program_source(directory, CORNEA, CORNEA_DIGEST)
    for variant in ("C", "U"):
        slot = f"MI_AlfDefault_{variant}_Cornea01_A"
        table = uniforms(slot, CORNEA)
        cb = table["cb"]
        params = json.loads((CONTENT / f"Characters/Alf/Client/Materials/{slot}.mat").read_bytes())["parameters"]
        names = ("BaseColorMap", "CorneaMap", "FaceShadow", "EyeHighlights")
        if [Path(params[n]).stem for n in names] != [t["asset"] for t in table["textures"][:4]]:
            raise ValueError(f"Unexpected cornea textures for {slot}")
        # These maps share a unit UV scale, zero mask override, a full base
        # blend and an opaque coverage test. Opacity itself comes from b5[10].z.
        expected = {2: [params["ParallaxStrength"], *params["ReflectionTint"]],
                    7: [params["ReflectionStrength"], params["ReflectionShade"], 0],
                    8: [*params["CausticTint"], 1], 9: [1, 0.4, params["CausticStrength"], 1],
                    10: [1, 1, params["Opacity"], 1], 11: [1, 0]}
        if cb[1][3] != 1 or any(not isclose(value, cb[row][i], abs_tol=1e-6)
                                for row, values in expected.items() for i, value in enumerate(values)):
            raise ValueError(f"Unexpected cornea uniform for {slot}")

    client = PORTRAIT.parent / "Client"
    legacy = (client / "Iris.hlsl").read_text(encoding="utf-8")
    header = legacy[:legacy.index('#include "FaceShadow.hlsli"')]
    header = header.replace('EyeHighlights; // @default', 'EyeHighlights; // @srgb @default')
    face = (client / "FaceShadow.hlsli").read_text(encoding="utf-8")
    lighting = legacy[legacy.index('    float3 direct = 0;'):legacy.index('    if (Cornea >')]

    def extract(first, last, bindings):
        block = source[source.index("    " + first):source.index("    " + last)]
        for key, value in bindings.items():
            block = re.sub(re.escape(key) + r"(?!\w)", value, block)
        if "_m0[" in block:
            raise ValueError(f"Unbound uniform in cornea block {first}")
        return block

    pigment = extract("float4 _703 =", "float _724 =", {
        "_43": "BaseColorMap", "_83": "anisotropicClamp", "TEXCOORD": "input.uv",
    })
    # Matcap coordinates use the reference basis (Y and Z swapped). Forming
    # the cross product after conversion preserves its handedness.
    cap = extract("float _1883 =", "float _1932 =", {
        "_895": "F.x", "_896": "F.y", "_897": "F.z", "_873": "U.x", "_874": "U.y", "_875": "U.z",
        "_672": "V.x", "_673": "V.y", "_674": "V.z", "_78_m0[1u].w": "1.0f",
        "_78_m0[2u].x": "ParallaxStrength", "TEXCOORD": "input.uv", "_83": "anisotropicClamp",
        "_44.Sample": "CorneaMap.SampleBias",
    }).replace(")));\n", ")), MaterialMipBias());\n")
    if cap.count("MaterialMipBias()") != 1:
        raise ValueError("Changed cornea matcap coordinates")
    intensity = extract("float _2967 =", "float _297", {
        "_2958": "visibility", "_1423": "0.0f", "_78_m0[7u].x": "ReflectionStrength",
        "_78_m0[7u].y": "ReflectionShade",
    })
    reflection = extract("float _3070 =", "float _3091 =", {
        "_3067": "illumination.x", "_3068": "illumination.y", "_3069": "illumination.z",
        "_78_m0[2u].y": "ReflectionTint.x", "_78_m0[2u].z": "ReflectionTint.y",
        "_78_m0[2u].w": "ReflectionTint.z",
    })
    emission = extract("float _3314 =", "float _3339 =", {
        "_2958": "visibility", "_829": "depthCm", "_78_m0[9u].x": "1.0f",
        "_78_m0[9u].y": "0.4f", "_78_m0[9u].z": "CausticStrength",
        "_78_m0[9u].w": "1.0f", "_78_m0[10u].x": "1.0f",
    })
    return (f"// Generated by PortAlfIris.py from PC SM6 {CORNEA}.\n" + header + face +
            '\n#include "../../../../Shaders/Surfaces/Portrait/PortraitKeyLight.hlsli"\n' + '''
float4 DepthNormalsPSMain(VertexOutput input, out float4 surfaceMask : SV_Target1) : SV_Target0
{
    ApplySurfaceTint(BaseColorMap.SampleLevel(anisotropicClamp, input.uv, -1));
    surfaceMask = PortraitSurfaceMask(0);
    return DefaultDepthNormals(input);
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float3 view = GetSurfaceViewDirection(input.worldPosition);
    float3 normal = normalize(input.normal);
    FaceShadowData face = ReadFaceShadow(input);
    float3x3 basis = (float3x3)GetViewUniforms().worldToReference;
    float3 F = mul(basis, face.forward);
    float3 U = mul(basis, face.up);
    float3 V = mul(basis, view);
''' + pigment + cap + '''
    float4 surface = float4(_716, _717, _718, _703.a);
    // The stage supplies lights and visibility in place of UE scene buffers.
''' + lighting + intensity + reflection + '''
    float depthCm = 100 * SurfaceViewDepth(input.position.z);
''' + emission + '''
    float mask = EyeHighlights.SampleBias(anisotropicClamp, input.uv, MaterialMipBias()).r;
    color += glintLight * (mask * _3329) * CausticTint * surface.rgb;
    float3 reflected = float3(_3082, _3083, _3084);
    float opacity = Opacity * _1915.a;
    return SurfaceOutput(reflected + (color - reflected) * _709, saturate((1 - opacity) * _709 + opacity));
}
''')


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path, nargs="?", default=ROOT / "Build/CharacterTools/AlfShaders")
    parser.add_argument("--verify", action="store_true")
    args = parser.parse_args()
    for path, shader in ((CONTENT / SHADER, generate(args.directory)),
                         (CONTENT / CORNEA_SHADER, generate_cornea(args.directory))):
        if args.verify:
            if path.read_text(encoding="utf-8") != shader:
                raise ValueError(f"Different shader: {path}")
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(shader, encoding="utf-8", newline="\n")
