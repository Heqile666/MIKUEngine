"""Attach an exported normal pass to the same surface HLSL and parameter layout."""
import argparse
import json
from pathlib import Path
import re
import shutil

BEGIN = '// BEGIN GENERATED DEPTH NORMALS'
END = '// END GENERATED DEPTH NORMALS'


def read_json(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def private_source(source, names):
    functions = set(re.findall(r'^\w+\s+(\w+)\([^;\n]*\)\s*\n?\{', source, re.M))
    identifiers = set(re.findall(r'\b_\d\w*\b', source)) | functions | {
        'gl_FragCoord', 'gl_FrontFacing', 'SPIRV_Cross_Input', 'SPIRV_Cross_Output'}
    mapping = {name: 'DepthNormals_' + name for name in identifiers}
    mapping.update(names)
    return re.sub(r'\b[A-Za-z_]\w*\b', lambda token: mapping.get(token[0], token[0]), source)


def remap_attributes(source, normal_attributes, surface_attributes):
    def channel(match):
        varying = normal_attributes[int(match[1])]
        if varying not in surface_attributes:
            raise ValueError('Normal pass requires an unavailable surface varying: ' + varying)
        return 'input.custom' + str(surface_attributes.index(varying))
    return re.sub(r'\binput\.custom(\d+)\b', channel, source)


def attach(project, mesh_key, slot, normal_file, normal_wrapper, report, surface_attributes, assets, backup):
    content = project.parent / read_json(project).get('contentDirectory', 'Content')
    mesh = (content / mesh_key).resolve()
    if not mesh.is_relative_to(content.resolve()):
        raise ValueError('Mesh must stay inside project Content')
    document = read_json(mesh)
    material = next(material for material in document['materials'] if material['name'] == slot)
    extras = material['extras']
    shader = (mesh.parent / extras['mikuShader']).resolve()
    if not shader.is_relative_to(content.resolve()):
        raise ValueError('Surface shader must stay inside project Content')
    wrapper = shader.read_text(encoding='utf-8-sig')
    wrapper = re.sub(re.escape(BEGIN) + r'.*?' + re.escape(END) + r'\s*', '', wrapper, flags=re.S).rstrip() + '\n'
    if 'DepthNormalsPSMain(' in wrapper:
        raise ValueError('The surface already has a normal pass; regenerate its base source before attaching')
    parameters = extras['mikuSurface']['parameters']
    for name in list(parameters):
        if name.startswith('DepthNormals_'):
            del parameters[name]
    aliases, declarations = {}, []
    normal_program = normal_wrapper.read_text(encoding='utf-8-sig')
    for name, asset in report['parameters'].items():
        equivalent = next((key for key, value in parameters.items() if value == asset), None)
        if equivalent:
            aliases[name] = equivalent
            continue
        target = 'DepthNormals_' + name
        declaration = re.search(r'(Texture\w+<float4>|ByteAddressBuffer) ' + re.escape(name) + ';', normal_program)
        if not declaration:
            raise ValueError('Missing normal resource declaration: ' + name)
        declarations.append(declaration[1] + ' ' + target + ';')
        aliases[name] = target
        parameters[target] = asset
    source = remap_attributes(normal_file.read_text(encoding='utf-8'), report['customAttributes'], surface_attributes)
    for index in sorted(set(re.findall(r'\binput\.custom(\d+)\b', source)), key=int):
        if not re.search(r'\bfloat4 custom' + index + r';', wrapper):
            declarations.extend(['// @vertexAttribute("CUSTOM' + index + '")', 'float4 custom' + index + ';'])
    source = private_source(source, aliases)
    normal_include = shader.parent / 'Generated' / (shader.stem + 'DepthNormals.hlsli')
    entry = '''
float4 DepthNormalsPSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0
{
    float4 captured = DepthNormals_EvaluateSourceSurface(input, frontFace);
    float2 oct = captured.xy * 2.0 - 1.0;
    float3 source = float3(oct.x, 1.0 - dot(abs(oct), 1.0), oct.y);
    if (source.y < 0.0)
    { source.xz = (1.0 - abs(source.zx)) * float2(source.x >= 0 ? 1 : -1, source.z >= 0 ? 1 : -1); }
    float3 reference = mul((float3x3)PROJECT_FROM_SOURCE_REFERENCE, normalize(source));
    float3 world = normalize(mul((float3x3)GetDrawTransform(input).normalToWorld, reference));
    // Keep the source's two-bit surface category without losing the normal's coverage marker.
    return float4(world * 0.5 + 0.5, 1.0 + round(saturate(captured.w) * 3.0));
}
'''
    updated = wrapper + '\n' + BEGIN + '\n' + '\n'.join(declarations) + '\n#include "Generated/' + normal_include.name + '"\n' + entry + END + '\n'
    # Back up before publishing either the program or its matching resource defaults.
    for file in (shader, mesh, normal_include):
        if not file.exists():
            continue
        saved = backup / file.relative_to(content)
        saved.parent.mkdir(parents=True, exist_ok=True)
        if not saved.exists():
            saved.write_bytes(file.read_bytes())
    for asset in report['parameters'].values():
        target = mesh.parent / asset
        if not target.resolve().is_relative_to(content.resolve()):
            raise ValueError('Normal resource must stay inside project Content')
        if not target.exists():
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(assets / asset, target)
    normal_include.write_text(source, encoding='utf-8')
    shader.write_text(updated, encoding='utf-8')
    mesh.write_text(json.dumps(document, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return {'shader': shader.relative_to(content).as_posix(), 'parameters': parameters,
            'normalEvent': report['event'], 'normalSource': normal_include.relative_to(content).as_posix()}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('project', type=Path)
    parser.add_argument('--mesh', required=True)
    parser.add_argument('--slot', required=True)
    parser.add_argument('--normal-source', required=True, type=Path)
    parser.add_argument('--normal-wrapper', required=True, type=Path)
    parser.add_argument('--normal-report', required=True, type=Path)
    parser.add_argument('--surface-attributes', required=True, nargs='+')
    parser.add_argument('--normal-assets', required=True, type=Path)
    parser.add_argument('--backup', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    result = attach(args.project.resolve(), args.mesh, args.slot, args.normal_source, args.normal_wrapper,
                    read_json(args.normal_report), args.surface_attributes, args.normal_assets, args.backup)
    args.output.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
