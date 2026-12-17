"""Connect a capture-study shader's light records to the engine's live light interface.

The source light table is used only to create editable scene components. It is
removed from HLSL along with the captured cluster lists, not uploaded as a frozen
lighting buffer. The adapter stays in project assets; the engine knows no capture IDs.
"""
import argparse
import json
import math
from pathlib import Path
import re
import struct

import numpy as np

from SpecializeShader import read_json


LIGHT_TABLE = re.compile(r"static const float4 (\w+)_m6\[2048\] = \{(.*?)\n\};", re.S)


def float_words(source):
    words = [int(value, 16) for value in re.findall(r"asfloat\(0x([0-9a-fA-F]{8})u\)", source)]
    return np.array(struct.unpack("<{}f".format(len(words)), struct.pack("<{}I".format(len(words)), *words)))


def replace_access(source, name, function):
    pattern = re.compile(r"\b" + re.escape(name) + r"\s*\[")
    output, cursor = [], 0
    while True:
        match = pattern.search(source, cursor)
        if not match:
            output.append(source[cursor:])
            return "".join(output)
        end, depth = match.end(), 1
        while depth:
            if end == len(source):
                raise ValueError("Unclosed array index: " + name)
            depth += (source[end] == "[") - (source[end] == "]")
            end += 1
        output.extend([source[cursor:match.start()], function, "(", source[match.end():end-1], ")"])
        cursor = end


def connect_shader(source):
    table = LIGHT_TABLE.search(source)
    if not table:
        return source, False
    prefix = table[1]
    source = source[:table.start()] + source[table.end():]
    has_lights = re.search(r"\b" + prefix + r"_m6\s*\[", source) is not None
    source = replace_access(source, prefix + "_m6", "SourceLightRecord")
    for field, value in {0: "-SourcePhysicalMainLightDirection()", 1: "SourcePhysicalMainLightColor()",
                         2: "SourcePhysicalMainLightRadiance()", 3: "SourcePhysicalMainLightDiffuseRadiance()"}.items():
        source = re.sub(r"static const float4 " + prefix + "_m{} = .*?;".format(field),
                        "#define {}_m{} ({})".format(prefix, field, value), source)
    # The original loop intersects spatial and depth cluster masks. For this small
    # scene, evaluate the live local lights; their range/cone attenuation rejects
    # irrelevant lights without retaining a view-dependent captured cluster list.
    mask = re.compile(r"uint (\w+) = .*?\? \(\w+\.Load<uint>\(.*?\+ (\w+)\) \* 4 \+ 0\) & \w+\.Load<uint>\(.*?\)\) : 0u;")
    source, replacements = mask.subn(lambda match: "uint {} = SourceLightMask(uint({}));".format(match[1], match[2]), source)
    if has_lights and not replacements:
        raise ValueError("Could not identify the captured cluster lookup")
    source = re.sub(r"for \(int (\w+) = 0; \1 <= 7;", r"for (int \1 = 0; \1 < int(SourceLightWordCount());", source)
    return source, has_lights


def connect_main_light(source):
    # View shader blocks keep the artist's main-light override in members 87/93.
    for prefix in re.findall(r"static const float4 (\w+)_m93 = .*?;", source):
        if re.search(r"static const float4 " + prefix + r"_m87 =", source):
            source = re.sub(r"static const float4 " + prefix + r"_m87 = .*?;",
                            "#define {}_m87 SourceMainLightRadiance()".format(prefix), source)
            source = re.sub(r"static const float4 " + prefix + r"_m93 = .*?;",
                            "#define {}_m93 SourceMainLightDirection()".format(prefix), source)
    return source


def remove_unused_buffers(source, wrapper):
    removed = []
    for alias, name in re.findall(r"#define (\w+) (DataBinding\w+)\s*\n", source):
        if len(re.findall(r"\b" + re.escape(alias) + r"\b", source)) != 1:
            continue
        source = re.sub(r"#define " + re.escape(alias) + " " + re.escape(name) + r"\s*\n", "", source)
        wrapper = re.sub(r"ByteAddressBuffer " + re.escape(name) + r";\s*\n", "", wrapper)
        removed.append(name)
    return source, wrapper, removed


def connect_program(source, wrapper, rig):
    """Adapt a newly imported program; keep project coordinates out of engine code."""
    converted, has_lights = connect_shader(source)
    converted = connect_main_light(converted)
    if converted == source:
        return source, wrapper, [], False
    converted, wrapper, removed = remove_unused_buffers(converted, wrapper)
    include = next((line for line in wrapper.splitlines() if 'SourceBridge/SceneInputs.hlsli' in line), None)
    if not include:
        raise ValueError('Missing live scene bridge')
    transform = np.array(rig['sourceWorldFromProject'])
    if transform.shape != (4, 4) or not np.isfinite(transform).all():
        raise ValueError('Expected a finite project-to-source light transform')
    matrix = '#define SOURCE_LIGHT_FROM_WORLD float4x4(' + ', '.join('{:.12g}'.format(value) for value in transform.flat) + ')\n'
    for role, macro, default in [('character', 'SOURCE_CHARACTER_LIGHT_SLOT', 0), ('physical', 'SOURCE_PHYSICAL_LIGHT_SLOT', 1)]:
        slot = rig.get('directionalLightSlots', {}).get(role, default)
        if not isinstance(slot, int) or isinstance(slot, bool) or slot < 0:
            raise ValueError('Expected a nonnegative directional light slot')
        matrix += '#define ' + macro + ' ' + str(slot) + 'u\n'
    light_include = include.replace('SceneInputs.hlsli', 'SceneLights.hlsli')
    wrapper = matrix + wrapper.replace(include, include + '\n' + light_include)
    return converted, wrapper, removed, has_lights


def extract_lights(source, basis):
    table = LIGHT_TABLE.search(source)
    if not table:
        raise ValueError("Source shader has no light table")
    records = float_words(table[2]).reshape((-1, 8, 4))
    world_position = re.search(r"float3 \w+ = \w+ \+ (\w+_m11)\.xyz;", source)
    origin_literal = re.search(r"static const float4 " + world_position[1] + r" = (.*?);", source)
    origin = float_words(origin_literal[1])[:3]
    actors = []
    models = ["default", "fill", "toon", "rim", "flat"]
    for index, record in enumerate(records):
        kind = record[0, 3]
        if kind not in (0.0, 1.0) or not 0 < record[1, 3] < 1e6:
            break
        position = (basis @ np.append(record[1, :3] - origin, 1))[:3]
        intensity = max(record[0, :3])
        component = {"color": list(record[0, :3] / intensity) if intensity else [0, 0, 0],
                     "intensity": float(intensity), "range": float(1 / record[1, 3]),
                     "sourceRadius": float(record[7, 0]),
                     "inverseSquaredFalloff": bool(record[6, 3] < 0),
                     "falloffExponent": float(max(record[6, 3], 0))}
        model = struct.unpack('<I', struct.pack('<f', record[3, 3]))[0]
        if model >= len(models):
            raise ValueError("Unsupported source light response")
        component["castsShadow"] = False
        component["diffuseScale"] = float(record[3, 2])
        component["specularScale"] = float(record[3, 1])
        component["parameters"] = {"model": model, "threshold": float(record[4, 0]),
            "albedoBlend": float(record[4, 1]), "materialMask": int(bool(record[4, 2])),
            "normalInfluence": float(record[4, 3])}
        spot = kind == 0
        rotation = [0, 0, 0]
        if spot or record[2, 2] > 0:
            x, y = record[2, :2]
            a = .5 + .5 * y - abs(x)
            b = y - a
            direction = np.array([a, b, max(1 - abs(a) - abs(b), .00048828125) * (1 if x >= 0 else -1)])
            direction = basis[:3, :3] @ direction
            direction /= np.linalg.norm(direction)
        if spot:
            component["direction"] = list(direction)
            component["angleDegrees"] = math.degrees(math.acos(float(np.clip(record[2, 2], -1, 1))))
            inner = record[2, 2] + 1 / record[2, 3]
            component["innerAngleDegrees"] = math.degrees(math.acos(float(np.clip(inner, -1, 1))))
        elif record[2, 2] > 0:
            component["sourceLength"] = float(record[2, 2])
            # A capsule point light's local +Z is its source axis, not an emission cone.
            # Preserve it in the ordinary entity transform used by World::UpdateScene.
            rotation = [math.degrees(math.asin(float(np.clip(-direction[1], -1, 1)))),
                        math.degrees(math.atan2(float(direction[0]), float(direction[2]))), 0]
        actors.append({"name": "{} {:02d}".format("Portrait spot" if spot else "Portrait point", index + 1), "visible": True,
            "components": {"transform": {"position": list(position), "rotationDegrees": rotation, "scale": [1, 1, 1]},
                           "spotLight" if spot else "pointLight": component}})
    world_from_project = np.linalg.inv(basis)
    world_from_project[:3, 3] += origin
    return actors, world_from_project


def extract_directional_lights(source, basis):
    table = LIGHT_TABLE.search(source)
    if not table:
        raise ValueError('Source shader has no directional light table')
    def vector(name):
        literal = re.search(r'static const float4 ' + re.escape(name) + r' = (.*?);', source)
        value = float_words(literal[1]) if literal else np.array([])
        if value.shape != (4,) or not np.isfinite(value).all():
            raise ValueError('Missing finite directional field: ' + name)
        return value
    view = next((name for name in re.findall(r'static const float4 (\w+)_m93 =', source)
                 if re.search(r'static const float4 ' + name + r'_m87 =', source)), None)
    if not view:
        raise ValueError('Source shader has no character light override')
    physical = [vector(table[1] + '_m' + str(index)) for index in range(4)]
    color, intensity = physical[2][:3], physical[2][3]
    if intensity <= 0 or not np.allclose(physical[1][:3], color * intensity, rtol=1e-6, atol=1e-7) or \
            not np.allclose(physical[3][:3], color) or not np.isclose(physical[1][3], intensity):
        raise ValueError('Unsupported directional color/exposure layout')
    artist = vector(view + '_m87')
    artist_direction = -vector(view + '_m93')[:3]
    sun_direction = basis[:3, :3] @ physical[0][:3]
    magnitude = np.linalg.norm(sun_direction)
    if magnitude <= 1e-6 or np.linalg.norm(artist_direction) <= 1e-6:
        raise ValueError('Directional light vectors must be nonzero')
    sun_direction /= magnitude
    return {'direction': artist_direction.tolist(), 'color': artist[:3].tolist(), 'intensity': float(artist[3])}, {
        'name': 'Environment sun', 'visible': True,
        'components': {
            'transform': {'position': [0, 0, 0], 'rotationDegrees': [0, 0, 0], 'scale': [1, 1, 1]},
            'directionalLight': {'direction': sun_direction.tolist(), 'color': color.tolist(), 'intensity': float(intensity),
                                 'castsShadow': False, 'diffuseScale': float(physical[3][3] / intensity)}}}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("project", type=Path)
    parser.add_argument("--map", required=True, type=Path)
    parser.add_argument("--record", required=True, type=Path)
    parser.add_argument("--source", required=True, type=Path)
    parser.add_argument("--backup", required=True, type=Path)
    args = parser.parse_args()
    content = args.project.resolve().parent / read_json(args.project)["contentDirectory"]
    map_file = (content / args.map).resolve()
    if not map_file.is_relative_to(content) or map_file.suffix.lower() != ".map":
        raise ValueError("Expected a .map file in project Content")
    document = read_json(map_file)
    if document.get("version") != 4:
        raise ValueError("Expected a version 4 map")
    actors = document["persistentLevel"]["actors"]
    # Keep camera indices and parent links stable by replacing the illustrative fill in place.
    fill = next(index for index, actor in enumerate(actors) if actor["name"] == "Soft fill")
    key = next(actor["components"]["directionalLight"] for actor in actors if "directionalLight" in actor["components"])
    source = args.source.read_text(encoding='utf-8')
    basis = np.array(read_json(args.record)["basis"])
    lights, transform = extract_lights(source, basis)
    artist, physical = extract_directional_lights(source, basis)
    args.backup.mkdir(parents=True, exist_ok=True)
    converted, changes = [], []
    matrix = "#define SOURCE_LIGHT_FROM_WORLD float4x4(" + ", ".join("{:.12g}".format(value) for value in transform.flat) + ")\n"
    for wrapper in sorted(content.rglob('*.hlsl')):
        text = wrapper.read_text(encoding='utf-8-sig')
        generated = wrapper.parent / 'Generated' / (wrapper.stem + '.hlsli')
        if not generated.exists():
            continue
        old = generated.read_text(encoding='utf-8')
        updated, has_lights = connect_shader(old)
        updated = connect_main_light(updated)
        if updated == old:
            continue
        updated, text, removed = remove_unused_buffers(updated, text)
        include = next((line for line in text.splitlines() if 'SourceBridge/SceneInputs.hlsli' in line), None)
        if not include:
            raise ValueError("Missing live scene bridge for " + str(wrapper))
        light_include = include.replace('SceneInputs.hlsli', 'SceneLights.hlsli')
        text = text.replace(include, matrix + include + '\n' + light_include)
        changes.append((wrapper, text, generated, updated))
        converted.append({"shader": wrapper.relative_to(content).as_posix(), "localLights": has_lights, "removedParameters": removed})
    # Validate every source before making any project changes.
    for wrapper, text, generated, updated in changes:
        for file in (wrapper, generated):
            backup = args.backup / file.relative_to(content)
            backup.parent.mkdir(parents=True, exist_ok=True)
            backup.write_bytes(file.read_bytes())
        generated.write_text(updated, encoding='utf-8')
        wrapper.write_text(text, encoding='utf-8')
    removed_by_shader = {item['shader']: item['removedParameters'] for item in converted}
    for model in content.rglob('*.gltf'):
        mesh = read_json(model)
        changed = False
        for material in mesh.get('materials', []):
            extras = material.get('extras', {})
            key = (model.parent / extras.get('mikuShader', '')).resolve().relative_to(content).as_posix()
            parameters = extras.get('mikuSurface', {}).get('parameters', {})
            for name in removed_by_shader.get(key, []):
                if name in parameters:
                    del parameters[name]
                    changed = True
        if changed:
            backup = args.backup / model.relative_to(content)
            backup.parent.mkdir(parents=True, exist_ok=True)
            backup.write_bytes(model.read_bytes())
            model.write_text(json.dumps(mesh, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    (args.backup / map_file.name).write_bytes(map_file.read_bytes())
    actors[fill] = lights[0]
    actors.extend(lights[1:])
    direction = basis[:3, :3] @ np.array(artist['direction'])
    direction /= np.linalg.norm(direction)
    key.update({**artist, 'direction': direction.tolist()})
    actors.append(physical)
    if 'shadowProjection' in key:
        key['shadowProjection']['referenceDirection'] = direction.tolist()
    for actor in actors:
        components = actor['components']
        settings = components.get('postProcessVolume', {}).get('settings', {})
        environment = components.get('worldEnvironment', {})
        for name in removed_by_shader.get(settings.get('postProcessShader'), []):
            settings.get('postProcessParameters', {}).pop(name, None)
        for pass_name in ('shadingMask', 'sceneLighting'):
            program = environment.get(pass_name, {})
            for name in removed_by_shader.get(program.get('shader'), []):
                program.get('parameters', {}).pop(name, None)
    map_file.write_text(json.dumps(document, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    report = {"shaders": converted, "localLights": lights, "sourceWorldFromProject": transform.tolist(),
              "mainLight": artist, "physicalLight": physical, "directionalLightSlots": {"character": 0, "physical": 1}}
    (args.backup / 'report.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    print('Connected {} shaders; imported {} editable local lights'.format(len(converted), len(lights)))


if __name__ == '__main__':
    main()
