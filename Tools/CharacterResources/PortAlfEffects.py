"""Port Alf's colloid and two glass pixel programs from checked SM6 dumps.

Run PortAlfEffects.py PATH_TO_CHARACTER_RESOURCES [--verify].
Only generation requires preshader tables. Import uses AlfEffectBindings.json.
"""
import argparse
from functools import lru_cache
import hashlib
import json
import math
from pathlib import Path
import re
import struct

from AlfUniforms import MANIFEST, SOURCE, uniforms
from ShaderArchive import ShaderArchive


ROOT = Path(__file__).resolve().parents[2]
CONTENT = ROOT / "Projects/HatsuneMiku/Content"
OUTPUT = CONTENT / "Characters/Alf/Shaders/Generated"
DUMPS = ROOT / "Build/CharacterTools/AlfShaders"
MATERIALS = Path(__file__).with_name("AlfEffectBindings.json")
DUCT = "5CF810D295AEBFD0F6307FEFAA70AE1C14AC639F"
GLASS = "11BEE0AB2A8B92BDB3263F867EAE701A7D06B2F9"
WEAPON = "1CAF182EF99E390A2BF276552F852C0614B0F730"
PROGRAMS = {
    DUCT: ("Duct01_A", "Duct01_A01", "Duct01_A02"),
    GLASS: ("Glass01_A",),
    WEAPON: ("Glass01_A01", "Glass01_A02", "Glass01_A06", "Reactor01_B"),
}
SLOTS = {"MI_AlfDefault_C_" + s: k for k, slots in PROGRAMS.items() for s in slots}
REGISTERS = {DUCT: (3, 48), GLASS: (7, 107), WEAPON: (7, 106)}


@lru_cache(maxsize=1)
def bindings():
    return json.loads(MATERIALS.read_bytes())


def bind_effect(slot, instance):
    name = "MI_AlfDefault_" + slot.removeprefix("MI_AlfDefault_")
    record = bindings()[name]
    if record["program"] != SLOTS[name]:
        raise ValueError(f"Wrong effect program for {name}")
    instance["parameters"].update(record["parameters"])
    instance["shader"] = "Characters/Alf/Shaders/Generated/" + record["entry"]
    return instance


# Coordinates in the compiled material cbuffer, grouped into Miku controls.
# Keep the imported texture names and rebind colors from the live permutation.
LIQUID_FIELDS = {
    "VerticalRange": "0w 0z", "EdgeTint": "1x 1y 1z", "NoiseUV": "3x 3y 3z 3w",
    "ParallaxStrength": "4x", "NoiseSpeed": "4z", "DistortionUV": "5x 5y 5z 5w",
    "DistortionMotion": "6z 6w", "DistortionStrength": "7x", "RefractionDepth": "7y 7z",
    "DetailsRange": "8x", "DetailsThickness": "8y", "DepthDesaturation": "8w 8z",
    "EdgeOverride": "9x", "EdgeColor1": "9y 9z 9w", "EdgeColor2": "10x 10y 10z",
    "TintRange": "11x 10w", "GlitterUV": "11y 11z 12x 12y", "GlitterMotion": "12z 12w",
    "GlitterShape": "13x 13y 13z", "GlitterTint": "14x 14y 14z", "GlitterHue": "14w",
    "GlitterHighlight": "15x", "GlitterCameraSpeed": "15y", "GlitterStrength": "15w",
    "NormalMotion": "16x 16y 16z 16w", "NormalStrength": "17x",
    "ShadeScaleSplit": "17y 17z 18x 18y", "SpecularTint": "19x 19y 19z", "Roughness": "19w",
    "FlareUV": "20x 20y 20z 20w", "FlareSpeed": "21x", "FlareSeed": "21y",
    "FlareSize": "21z", "FlareMask": "21w", "FlareSmooth": "22x", "FlareStrength": "22y",
    "TubeMask": "22z 22w 23x", "BloomScale": "23y",
}
GLASS_FIELDS = {
    "NormalStrength": ("0z", "0z"), "ThicknessRange": ("10z 10y", "6w 6z"),
    "EdgeShape": ("11x 11y 11z 11w", "7y 7z 7w 8x"), "EdgeOpacity": ("12x", "8y"),
    "Opacity": ("12y", "8z"), "ReflectionRepair": ("12z 12w", "8w 9x"),
    "MatcapMips": ("13x 13y", "9y 9z"), "RefractionLight": ("13z", "9w"),
    "ReflectionScale": ("13w", "10x"), "SpecularTint": ("14y 14z 14w", "11x 11y 11z"),
    "ReflectionStrength": ("15x", "11w"), "TransmissionTint": ("16x 16y 16z", "12y 12z 12w"),
    "RefractionStrength": ("16w", "13x"), "FresnelPower": ("17x", "13y"),
    "EdgeRadiance": ("18x 18y 18z", "14x 14y 14z"),
}


def fields(key):
    if key == DUCT:
        return LIQUID_FIELDS
    names = {name: pair[key == WEAPON] for name, pair in GLASS_FIELDS.items()}
    if key == GLASS:
        names["DripScale"] = "7x 7y"
    return names


def read_lane(cb, token):
    v = cb[int(token[:-1])]["xyzw".index(token[-1])]
    if v is None:
        raise ValueError(f"Uninitialized material lane {token}")
    return v


def parameters(key, cb):
    result = {}
    for name, lanes in fields(key).items():
        v = [read_lane(cb, lane) for lane in lanes.split()]
        result[name] = v[0] if len(v) == 1 else v
    if key == DUCT:
        lo, hi = cb[0][1], cb[0][0]
        result.update(FresnelRange=[(hi + lo) / 2, (hi - lo) / 2],
                      DitherNoise="Textures/Lighting/Shared_DitherNoise.dds")
    else:
        if cb[0][2] != cb[0][3]:
            raise ValueError("Glass normal intensity now depends on angle")
        result["WeaponGlass"] = int(key == WEAPON)
    return result


def number(value):
    s = format(value, ".9g")
    return s if "." in s or "e" in s else s + ".0"


def material_tokens(key, tables):
    reg = REGISTERS[key][1]
    replacements = {}
    for name, lanes in fields(key).items():
        seq = lanes.split()
        for c, lane in zip("xyzw", seq):
            replacements[lane] = name if len(seq) == 1 else f"{name}.{c}"
    if key == DUCT:
        replacements.update({
            "0x": "(FresnelRange.x + FresnelRange.y)", "0y": "(FresnelRange.x - FresnelRange.y)",
            "2x": "draw.baseColorFactor.x", "2y": "draw.baseColorFactor.y", "2z": "draw.baseColorFactor.z",
            "4y": "(NoiseSpeed * 0.5)", "6x": "(NoiseSpeed * -0.25)", "6y": "(NoiseSpeed * -0.5)",
            "7w": "(DetailsRange * 1.5)",
        })
    else:
        replacements["0w"] = "NormalStrength"
        replacements["17y" if key == GLASS else "13z"] = "(FresnelPower * 3.5)"

    def value(match):
        lane = match[1] + match[2]
        if lane in replacements:
            return replacements[lane]
        values = {read_lane(cb, lane) for cb in tables}
        if len(values) != 1:
            raise ValueError(f"Unbound instance-dependent field {lane}")
        return "(" + number(values.pop()) + "f)"

    return lambda text: re.sub(rf"_{reg}_m0\[(\d+)u\]\.([xyzw])", value, text)


def vector(start, name):
    return {start+i: name+"."+c for i, c in enumerate("xyz")}


def translate(text, material, tokens):
    text = material(text)
    for token, name in tokens.items():
        if isinstance(token, str):
            text = text.replace(token, name)
    text = re.sub(r"\b_(\d+)\b", lambda m: tokens.get(int(m[1]), m[0]), text)
    text = re.sub(r"\b\d+\.\d+(?:e[+-]\d+)?f", lambda m: number(float(m[0][:-1])) + "f", text)
    if any(word in text for word in ("_m0[", "TEXCOORD", ".Load(", "PRIMITIVE_ID", "gl_")):
        raise ValueError(f"Unbound shader input in {text[:120]}")
    return text


def header(entry, defaults, programs):
    # Reuse the editor annotations of existing controls, without importing
    # the generic shading body or depending on Client includes at runtime.
    root = CONTENT / "Shaders/Surfaces"
    api = (root / "Client" / entry).read_text(encoding="utf-8").split("#include", 1)[0]
    api += "// Generated by Tools/CharacterResources/PortAlfEffects.py\n"
    for key in programs:
        api += f"// PCD3D_SM6 Pixel {key}, material b{REGISTERS[key][0]}\n"
    for name, value in defaults.items():
        if re.search(rf"\b{name}\b", api):
            continue
        if isinstance(value, str):
            api += f"Texture2D {name}; // @default(gray)\n"
            continue
        if isinstance(value, list):
            t = "float" + str(len(value))
            initial = t + "(" + ", ".join(map(number, value)) + ")"
        else:
            t, initial = "float", number(value)
        api += f'{t} {name} = {initial}; // @group("Alf")\n'
    api += (root / "Client/PortraitLightingParameters.hlsli").read_text(encoding="utf-8")
    api += '#include "../../../../Shaders/Surfaces/Portrait/PortraitKeyLight.hlsli"\n'
    return api


FRAME = """
    ViewUniforms View = GetViewUniforms();
    float3x3 Basis = (float3x3)View.worldToReference;
    DrawTransform Model = GetDrawTransform(Input);
    float3x3 Rotation = mul(Basis, (float3x3)Model.localToWorld);
    float3 N = mul(Basis, Input.normal);
    float3 T = mul(Basis, Input.tangent.xyz);
    float3 B = cross(N, T) * (Input.tangent.w * sign(determinant(Basis)));
    float3 V = mul(Basis, GetSurfaceViewDirection(Input.worldPosition));
    SceneLight Key = GetPortraitKeyLight();
    float3 L = mul(Basis, Key.direction);
    float3 Energy = Key.color * Key.intensity * Key.diffuseScale;
    float Visibility = View.hasShadows ? lerp(1, SampleSceneShadow(Input.worldPosition, Input.normal,
                                                View.shadowLightIndex), ShadowInfluence) : 1;
    float3 Ambient = ShadeTint * AmbientStrength;
"""


def colloid(lines, tables):
    # UE pre-exposure and per-primitive scene tint are unity here. The project
    # grades the assembled scene after SurfaceOutput. BloomScale is a separate
    # pass control and is not a multiplier in this SM6 color program.
    tokens = {
        **vector(175, "B"), **vector(350, "AxisX"), **vector(368, "AxisY"),
        **vector(387, "V"), **vector(1063, "Ambient"), **vector(1302, "Energy"),
        **vector(1328, "L"), 1334: "1.0f", 1343: "Visibility", 1069: "0.0f",
        402: "(FrontFace ? 1.0f : -1.0f)", 24: "BaseColorMap", 25: "NormalMap",
        26: "DetailNormal", 51: "linearWrap", "TEXCOORD11_centroid": "N",
        "TEXCOORD10_centroid": "T", "TEXCOORD": "Input.uv",
        "_33_m0[110u]": "float3(0, 0, 0)", "_33_m0[111u]": "Camera",
        "_33_m0[155u].z": "View.worldTimeSeconds", "_33_m0[454u].y": "0.0f",
        "asfloat(_17.Load(0u).x)": "1.0f", "_33_m0[147u].x": "1.0f",
        "_33_m0[_2844]": "float3(1, 1, 1)", "SV_Target.": "Target.",
    }
    material = material_tokens(DUCT, tables)
    text = header("Colloid.hlsl", parameters(DUCT, tables[0]), (DUCT,))
    text += """
#include "../../../../Shaders/Surfaces/Portrait/PortraitDither.hlsli"

float3 AlfDuct(VertexOutput Input, bool FrontFace, out float3 SurfaceNormal)
{""" + FRAME + """
    float3 Camera = mul(Basis, View.cameraPosition.xyz) * 100;
    float3 AxisX = normalize(mul(Rotation, float3(1, 0, 0)));
    float3 AxisY = normalize(mul(Rotation, float3(0, 0, 1)));
    float3 Target;
"""
    # Keep the full material block including four noise lookups, animated
    # cell distortion, both normal scrolls, three glitter grids and flare.
    body = "\n".join(lines[564:567] + lines[576:854])
    body = body.replace(" / (1.0f - _48_m0[22u].w)", " / max(1e-8f, 1.0f - _48_m0[22u].w)")
    text += translate(body, material, tokens)
    text += """
    clip(PortraitDitherCoverage(Input, _2796));
    SurfaceNormal = normalize(mul((float3x3)View.referenceToWorld, float3(_2394, _2397, _2400)))
                  * (FrontFace ? 1 : -1);
"""
    text += translate("\n".join(lines[859:862]), material, tokens)
    return text + """
    return Target;
}

float4 DepthNormalsPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace,
                          out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    SurfaceMask = PortraitSurfaceMask(0);
    float3 N;
    AlfDuct(Input, FrontFace, N);
    return float4(N * 0.5 + 0.5, 1);
}

float4 PSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace) : SV_Target0
{
    float3 N;
    return SurfaceOutput(AlfDuct(Input, FrontFace, N), 1);
}
"""


def mesh_bounds(client, weapon):
    # The reference primitive's animated bounds are not stored by Miku.
    # Derive a bind-pose sphere from all sections of the same skeletal mesh.
    name = "Reactor" if weapon else "Body"
    path, = (client / "Meshes").rglob(f"SK_AlfDefault_C_{name}01.glb")
    with path.open("rb") as stream:
        stream.seek(12)
        size, kind = struct.unpack("<II", stream.read(8))
        if kind != 0x4E4F534A:
            raise ValueError(path)
        gltf = json.loads(stream.read(size))
    positions = [gltf["accessors"][p["attributes"]["POSITION"]]
                 for mesh in gltf["meshes"] for p in mesh["primitives"]]
    lo = [min(p["min"][i] for p in positions) for i in range(3)]
    hi = [max(p["max"][i] for p in positions) for i in range(3)]
    return [(a+b)/2 for a, b in zip(lo, hi)] + [math.dist(lo, hi) / 2], [lo[0]*100, hi[0]*100]


def glass_function(key, lines, tables):
    weapon = key == WEAPON
    material = material_tokens(key, tables)
    b0 = "_71_m0" if weapon else "_72_m0"
    rain = "_101_m0" if weapon else "_102_m0"
    tokens = {
        **vector(362 if weapon else 363, "B"), **vector(763 if weapon else 762, "V"),
        **vector(2031 if weapon else 2658, "L"), **vector(3650 if weapon else 4274, "Direct"),
        **dict(zip((3742, 3744, 3746) if weapon else (4364, 4366, 4368), ("Ambient.x", "Ambient.y", "Ambient.z"))),
        **dict(zip((1386, 1397, 1409) if weapon else (2014, 2025, 2037), ("ModelUp.x", "ModelUp.y", "ModelUp.z"))),
        61: "NormalMap", 111 if weapon else 112: "linearWrap",
        115 if weapon else 117: "linearWrap", 62 if weapon else 63: "WetMask",
        63 if weapon else 64: "MaterialMap", 64 if weapon else 65: "MatcapMap",
        "TEXCOORD11_centroid": "N", "TEXCOORD10_centroid": "T", "TEXCOORD_9": "Position",
        "TEXCOORD[0u]": "UVAndPosition", "TEXCOORD[1u]": "PositionAndNormal", "TEXCOORD": "UVPair",
        b0+"[155u].z": "View.worldTimeSeconds", b0+"[17u]": "Up", b0+"[18u]": "Forward",
        rain+"[8u].w": "Wetness", rain+"[19u].x": "1.0f",
    }
    for i, c in enumerate("xyz"):
        tokens[b0+f"[{12+i}u].y"] = "Up." + c
        tokens[b0+f"[{12+i}u].z"] = "Forward." + c
    if not weapon:
        tokens.update({62: "Drips", 116: "linearWrap"})
    tag = "Weapon" if weapon else "Body"
    text = f"""
float4 Alf{tag}Glass(VertexOutput Input)
{{""" + FRAME + """
    float4 UVPair = float4(Input.uv, Input.uv1);
    float3 Position = mul(Basis, Input.worldPosition - View.cameraPosition.xyz) * 100;
    float3 Up = mul(Basis, View.worldToView[1].xyz);
    float3 Forward = mul(Basis, -View.worldToView[2].xyz);
    float3 ModelUp = normalize(mul(Rotation, float3(0, 1, 0)));
    float3 Center = mul(Model.localToWorld, float4(GlassBounds.xyz, 1)).xyz;
    float Radius = GlassBounds.w * length(mul(Rotation, float3(0, 1, 0)));
    float Height = mul(Basis, Input.worldPosition - Center).z / max(Radius, 1e-8);
"""
    if weapon:
        text += """
    float3 Delta = Input.worldPosition - mul(Model.localToWorld, float4(0, 0, 0, 1)).xyz;
    float3 Local = mul(Delta, (float3x3)Model.normalToWorld).zxy * 100;
    float4 UVAndPosition = float4(Input.uv, Local.xy);
    float4 PositionAndNormal = float4(Local.z, mul(Input.normal, (float3x3)Model.localToWorld).zxy);
"""
    begin, obj, edge, end = (321, 710, 716, 735) if weapon else (323, 1242, 1248, 1267)
    rows = lines[begin:obj] + lines[edge:end]
    if weapon:
        rows[369-begin] = "        float2 _888 = LocalWidth.yx;"
        rows[372-begin] = "        precise float _903 = LocalWidth.y - _889;"
    text += translate("\n".join(rows), material, tokens) + "\n"
    # The original repair term uses world height relative to object center
    # divided by sphere radius. Substitute the view-independent ratio only.
    start, repair, end = (1590, 1619, 1626) if weapon else (2122, 2154, 2161)
    weight = "_106_m0[8u].w" if weapon else "_107_m0[12u].z"
    adjust = lines[repair]
    a = adjust.index("max(") + 4
    b = adjust.index(", -1.0f)", a)
    adjust = adjust[:a] + "Height / " + weight + adjust[b:]
    rows = lines[start:repair] + [adjust] + lines[repair+1:end]
    rows += lines[1867:1871] + lines[1882:1890] if weapon else lines[2402:2406] + lines[2417:2425]
    text += translate("\n".join(rows), material, tokens) + "\n"
    normal = "_1334, _1335, _1336" if weapon else "_1960, _1961, _1962"
    text += f"""    float3 Direct = Energy * Visibility * saturate(dot(float3({normal}), L)) * 0.31830996f;
    float3 Color;
"""
    # Extract emissive/refraction from UE's composition. Miku supplies scene
    # lighting and handles pre-exposure, fog and translucency on its own.
    first = 3990 if weapon else 4525
    for c, line in zip("xyz", lines[first:first+3]):
        a = line.index(" + max(") + 3
        b = line.index(", 0.0f)", a) + len(", 0.0f)")
        text += f"    Color.{c} = " + translate(line[a:b], material, tokens) + ";\n"
    # Opacity Masked Value is exactly 1 in each of the five instances.
    # The temporal discard branch therefore always passes.
    mask, translucent, alpha = ("14w", "15y", "_1485") if weapon else ("18w", "19y", "_2113")
    if any(read_lane(t, mask) != 1 or read_lane(t, translucent) != 1 for t in tables):
        raise ValueError("Glass opacity requires temporal discard")
    return text + f"    return SurfaceOutput(Color, {alpha});\n}}\n"


def generate(directory, role, source):
    archive = ShaderArchive(role)
    records = {item["id"]: item for item in json.loads((directory / "Programs.json").read_bytes())}
    manifest = role / "Client/Shaders/manifest.json"
    result, glass = {}, []
    for key, slots in PROGRAMS.items():
        entry = "Colloid.hlsl" if key == DUCT else "Glass.hlsl"
        pass_id = "44A438589FBDD0B2" if key == DUCT else "3C79A2188506DC5B"
        shader_id = "PCD3D_SM6/" + key
        rec = records[shader_id]
        data = (directory / rec["hlsl"]).read_bytes()
        if (not rec["checked"] or rec["stage"] != "Pixel"
                or archive._digests[shader_id].hex() != rec["sha256"]
                or hashlib.sha256(data).hexdigest() != rec["hlslSHA256"]):
            raise ValueError(f"Unverified pixel program {key}")
        text = data.decode()
        reg, index = REGISTERS[key]
        if f"_{index} : register(b{reg}, space0)" not in text:
            raise ValueError(f"Unexpected material cbuffer in {key}")
        tables = []
        for slot in slots:
            name = "MI_AlfDefault_C_" + slot
            if key not in archive.pass_programs(name, "PCD3D_SM6", pass_id):
                raise ValueError(f"Wrong shader pass for {name}")
            buffer = uniforms(name, key, source, manifest)
            cb = buffer["cb"]
            tables.append(cb)
            params = parameters(key, cb)
            if key != DUCT:
                params["GlassBounds"], params["LocalWidth"] = mesh_bounds(role / "Client", key == WEAPON)
                wet, = (t["asset"] for t in buffer["textures"] if t["parameter"] == "Wet Mask")
                # Weapon glass inherits its mask from the master material, outside the role folder.
                folder = "Textures" if key == WEAPON else "Client/Textures"
                params["WetMask"] = f"Characters/Alf/{folder}/{wet}.png"
                if not (CONTENT / params["WetMask"]).is_file():
                    raise ValueError(f"Missing glass texture for {name}: {wet}")
            result[name] = dict(entry=entry, program=key, shaderMap=buffer["hash"], parameters=params)
        if key == DUCT:
            yield OUTPUT / entry, colloid(text.splitlines(), tables)
        else:
            if key == GLASS:
                glass.append(header(entry, params, (GLASS, WEAPON)))
            glass.append(glass_function(key, text.splitlines(), tables))
    glass.append("""
float4 PSMain(VertexOutput Input) : SV_Target0
{
    if (WeaponGlass > 0.5) { return AlfWeaponGlass(Input); }
    return AlfBodyGlass(Input);
}
""")
    yield OUTPUT / "Glass.hlsl", "".join(glass)
    yield MATERIALS, json.dumps(result, indent=2, allow_nan=False) + "\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("resources", type=Path, nargs="?", default=MANIFEST.parents[3])
    parser.add_argument("--directory", type=Path, default=DUMPS)
    parser.add_argument("--source", type=Path, default=SOURCE)
    parser.add_argument("--verify", action="store_true")
    args = parser.parse_args()
    for path, code in list(generate(args.directory, args.resources / "Alf", args.source)):
        if args.verify:
            if path.read_text(encoding="utf-8") != code:
                raise SystemExit(f"Stale {path}")
        else:
            path.parent.mkdir(exist_ok=True, parents=True)
            path.write_text(code, encoding="utf-8", newline="\n")
    print(f"{len(SLOTS)} Alf effects, {len(PROGRAMS)} SM6 programs, 2 surface shaders")
