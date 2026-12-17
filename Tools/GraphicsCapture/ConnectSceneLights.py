"""Inspect the capture lighting rig offline. The editor owns the actual map and shaders."""
import argparse
import json
import math
from pathlib import Path
import re
import struct

import numpy as np

from ConversionFiles import read_json, work_directory


LIGHT_TABLE = re.compile(r"static const float4 (\w+)_m6\[2048\] = \{(.*?)\n\};", re.S)


def float_words(source):
    words = [int(value, 16) for value in re.findall(r"asfloat\(0x([0-9a-fA-F]{8})u\)", source)]
    return np.array(struct.unpack("<{}f".format(len(words)), struct.pack("<{}I".format(len(words)), *words)))


def extract_lights(source, basis):
    table = LIGHT_TABLE.search(source)
    if not table:
        raise ValueError("Source shader has no light table")
    records = float_words(table[2]).reshape((-1, 8, 4))
    world_position = re.search(r"float3 \w+ = \w+ \+ (\w+_m11)\.xyz;", source)
    origin_literal = re.search(r"static const float4 " + world_position[1] + r" = (.*?);", source)
    origin = float_words(origin_literal[1])[:3]
    entities = []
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
        component["diffuseScale"] = float(record[3, 2])
        component["specularScale"] = float(record[3, 1])
        component["parameters"] = {"model": model, "threshold": float(record[4, 0]), "albedoBlend": float(record[4, 1]),
            "materialMask": int(bool(record[4, 2])), "normalInfluence": float(record[4, 3])}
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
            # Preserve it in the ordinary entity transform used by World::SyncScene.
            rotation = [math.degrees(math.asin(float(np.clip(-direction[1], -1, 1)))),
                        math.degrees(math.atan2(float(direction[0]), float(direction[2]))), 0]
        entities.append({"name": "{} {:02d}".format("Portrait spot" if spot else "Portrait point", index + 1), "visible": True,
            "transform": {"position": list(position), "rotationDegrees": rotation, "scale": [1, 1, 1]},
            "spotLight" if spot else "pointLight": component})
    world_from_project = np.linalg.inv(basis)
    world_from_project[:3, 3] += origin
    return entities, world_from_project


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
        'transform': {'position': [0, 0, 0], 'rotationDegrees': [0, 0, 0], 'scale': [1, 1, 1]},
        'directionalLight': {'direction': sun_direction.tolist(), 'color': color.tolist(), 'intensity': float(intensity),
                             'castsShadow': False, 'diffuseScale': float(physical[3][3] / intensity)}}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--record', required=True, type=Path)
    parser.add_argument('--source', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    output = work_directory(args.output)
    source = args.source.read_text(encoding='utf-8')
    basis = np.array(read_json(args.record)['basis'])
    lights, transform = extract_lights(source, basis)
    key, sun = extract_directional_lights(source, basis)
    direction = basis[:3, :3] @ np.array(key['direction'])
    key['direction'] = (direction / np.linalg.norm(direction)).tolist()
    report = {'worldFromProject': transform.tolist(), 'key': key, 'sun': sun, 'localLights': lights}
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


if __name__ == '__main__':
    main()
