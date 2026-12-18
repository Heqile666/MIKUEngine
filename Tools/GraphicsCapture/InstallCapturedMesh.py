"""Install runtime mesh assets only. Scene entities, overrides and render settings stay in .map."""
import argparse
from itertools import groupby
import json
from pathlib import Path
import shutil
import re
from urllib.parse import quote, unquote

import numpy as np

from ConversionFiles import content_root, inside, offline_path, read_json, read_recipe, source_basis
from MeshVaryings import append_vertex_inputs
from SurfaceStates import captured_surface_state


def captured_material(content, folder, material, report, state):
    # Reports refer to the mesh directory. Material dependencies are Content keys.
    def parameter(value):
        if not isinstance(value, str) or value in ('white', 'white_cube', 'white_volume', 'zero_buffer'):
            return value
        return inside(content, folder / unquote(value)).relative_to(content).as_posix()

    result = {
        'version': 1,
        'shader': inside(folder, report['shader']).relative_to(content).as_posix(),
        'parameters': {key: parameter(value) for key, value in report['parameters'].items()},
    }
    pbr = material.get('pbrMetallicRoughness', {})
    if 'baseColorFactor' in pbr:
        result['baseColorFactor'] = pbr['baseColorFactor']
    for field in ('alphaMode', 'alphaCutoff', 'doubleSided'):
        if field in material:
            result[field] = material[field]
    if state:
        result['renderState'] = state
    return result


def reverse_triangles(mesh, binary, primitive):
    accessor = mesh['accessors'][primitive['indices']]
    view = mesh['bufferViews'][accessor['bufferView']]
    offset = view.get('byteOffset', 0) + accessor.get('byteOffset', 0)
    dtype = {5123: '<u2', 5125: '<u4'}[accessor['componentType']]
    triangles = np.frombuffer(binary, dtype=dtype, count=accessor['count'], offset=offset).reshape(-1, 3)
    triangles[:, [1, 2]] = triangles[:, [2, 1]]


def assign_mesh_nodes(mesh, primitives, matrices):
    # glTF transforms apply to a whole mesh. Split consecutive runs only, so
    # traversal keeps the original material slot and translucent draw order.
    template, node = mesh['meshes'][0], mesh['nodes'][0]
    mesh['meshes'], mesh['nodes'] = [], []
    for matrix, group in groupby(zip(matrices, primitives, strict=True), key=lambda pair: pair[0]):
        index = len(mesh['meshes'])
        mesh['meshes'].append(dict(template, primitives=[p for _, p in group]))
        mesh['nodes'].append(dict(node, mesh=index, matrix=matrix))
    if len(mesh['nodes']) > 1:
        mesh['scenes'][mesh.get('scene', 0)]['nodes'] = list(range(len(mesh['nodes'])))


def install(export, project, recipe_file, reports=(), transform_file=None):
    export = offline_path(project, export)
    recipe = read_recipe(project, recipe_file)
    manifest = read_json(export / 'manifest.json')
    if recipe.get('sourceSpace', {}).get('sourceCaptureSha256') != manifest['captureSha256']:
        raise ValueError('Mesh and transform must come from the same capture')
    matrix = np.array(source_basis(project, recipe, transform_file))
    if matrix.shape != (4, 4) or not np.isfinite(matrix).all():
        raise ValueError('Expected a finite 4x4 mesh transform')
    content = content_root(project)
    folder = inside(content, recipe['assetDirectory'])
    name = recipe['assetName']
    destination = inside(folder, name + '.gltf')
    programs = {}
    for path in reports:
        report = read_json(offline_path(project, path))
        if report['captureSha256'] != manifest['captureSha256'] or report['event'] in programs:
            raise ValueError('Expected one surface program per draw from the same capture')
        # Reflection reports describe source slots. Only authored surface mappings can be installed.
        shader = inside(folder, report.get('shader', ''))
        if (report.get('analysisOnly') or shader.suffix.lower() != '.hlsl'
                or 'generated' in (part.lower() for part in shader.relative_to(folder).parts)
                or any(re.match(r'(?:DepthNormals_)?(?:Data|Texture)Binding\d+_\d+', key)
                       for key in report.get('parameters', {}))):
            raise ValueError('Expected an authored shader and named material parameters')
        if not shader.is_file() or not re.search(r'(?m)^\s*//\s*@domain\s+Surface\b', shader.read_text(encoding='utf-8-sig')):
            raise ValueError('Missing Surface shader: ' + str(shader))
        programs[report['event']] = report
    # Geometry-only updates keep authored material defaults, including normal-pass resources.
    existing = {}
    if not programs:
        if not destination.is_file():
            raise ValueError('Initial mesh installation requires authored material mappings via --reports')
        existing = {m['name']: m for m in read_json(destination)['materials']}

    mesh = read_json(export / 'Meshes/Character.gltf')
    binary = bytearray((export / 'Meshes/Character.bin').read_bytes())
    mesh['asset']['generator'] = 'MIKUEngine'
    mesh.pop('extras', None)
    mesh['buffers'][0]['uri'] = name + '.bin'
    mesh['nodes'][0]['name'] = recipe.get('displayName', name)
    mesh['meshes'][0]['name'] = name
    mesh['images'], mesh['textures'] = [], []
    textures = {t['resource']: t for t in manifest['textures']}
    images = {}
    material_files = {}
    included = set(recipe.get('includeEvents', [d['event'] for d in manifest['selection']['draws']]))
    primitives, materials, matrices = [], [], []
    for index, choice in enumerate(manifest['selection']['draws']):
        event = choice['event']
        if event not in included:
            continue
        primitive = mesh['meshes'][0]['primitives'][index]
        if primitive.pop('extras')['event'] != event:
            raise ValueError('Mesh draw order does not match the selection')
        profile = recipe.get('materials', {}).get(str(event), {})
        slot = profile.get('displayName', choice['name'])
        report = programs.get(event)
        if programs and not report:
            raise ValueError('Missing shader report for ' + slot)
        if report:
            attributes = report['customAttributes']
            if attributes != profile.get('customAttributes', attributes):
                raise ValueError('Varying layout has changed for ' + slot)
        else:
            if slot not in existing:
                raise ValueError('Rebuilding this mesh requires --reports for ' + slot)
            # Named post-VS sources need no index table. Numeric references are checked
            # against the explicit profile by append_vertex_inputs before any write.
            attributes = profile.get('customAttributes', [])
        inputs = {}
        for group in recipe.get('vertexInputs', []):
            if event in group['events']:
                inputs.update(group['attributes'])
        if 'TEXCOORD_0' not in primitive['attributes'] and report and report.get('vertexUV'):
            inputs.setdefault('TEXCOORD_0', {'source': report['vertexUV']})
        if 'secondaryUV' in profile:
            inputs['TEXCOORD_1'] = {'source': profile['secondaryUV']}
        basis = matrix
        reverse = recipe.get('reverseWinding', False)
        if 'POSITION' in inputs:
            # Coplanar passes need the same float3 and transform before projection.
            basis = np.asarray(recipe['sourceSpace']['basis'], dtype=float)
            if basis.shape != (4, 4) or not np.isfinite(basis).all() or np.linalg.det(basis[:3, :3]) == 0:
                raise ValueError('Invalid reference position transform')
            # The glTF loader already reverses winding on mirrored nodes.
            if (np.linalg.det(basis[:3, :3]) < 0) != (np.linalg.det(matrix[:3, :3]) < 0):
                reverse = not reverse
        matrices.append(basis.flatten(order='F').tolist())
        append_vertex_inputs(export, event, attributes, mesh, binary, index, inputs, basis, recipe['sourceSpace'])
        binding = read_json(export / ('Bindings/EID_{}/bindings.json'.format(event)))
        if (binding.get('rasterizer', {}).get('cullMode') == 1) != reverse:
            reverse_triangles(mesh, binary, primitive)

        material = mesh['materials'][primitive['material']] if report else existing[slot]
        pbr = material.get('pbrMetallicRoughness', {})
        # The glTF preview remains available to other readers. Runtime texture
        # bindings come exclusively from the authored shader parameters.
        if choice.get('baseColorResource') and 'TEXCOORD_0' in primitive['attributes']:
            source = textures[choice['baseColorResource']]
            if source['frameResource']:
                raise ValueError('Cannot use a rendered attachment as base color: ' + source['resource'])
            image = inside(export, source['preview'])
            if image.suffix.lower() != '.png' or not image.is_file():
                raise ValueError('Missing PNG for ' + slot)
            images[image.name] = image
            material['pbrMetallicRoughness'] = pbr
            pbr['baseColorTexture'] = {'index': len(mesh['textures'])}
            mesh['textures'].append({'source': len(mesh['images']), 'sampler': 0})
            mesh['images'].append({'uri': 'Textures/' + quote(image.name)})
        else:
            pbr.pop('baseColorTexture', None)
        if report:
            material['name'] = slot
            stem = ''.join(part[:1].upper() + part[1:] for part in re.findall(r'[^\W_]+', name if slot == 'Sprite' else slot))
            target = inside(folder, f'Materials/{stem}.mat')
            if not stem or target in material_files:
                raise ValueError('Expected unique material file names for ' + slot)
            material['extras'] = {'mikuMaterial': quote(target.relative_to(folder).as_posix())}
            state = None
            if recipe.get('copyRenderState'):
                state = captured_surface_state(binding, event in recipe.get('depthPrepassEvents', []),
                    sort_priority=recipe.get('translucencySortPriorities', {}).get(str(event), 0))
            material_files[target] = captured_material(content, folder, material, report, state)
        primitive['material'] = len(materials)
        materials.append(material)
        primitives.append(primitive)

    if not primitives or len(primitives) != len(included):
        raise ValueError('Missing selected mesh draws')
    assign_mesh_nodes(mesh, primitives, matrices)
    mesh['materials'] = materials
    mesh['buffers'][0]['byteLength'] = len(binary)
    if not images:
        for key in ('images', 'textures', 'samplers'):
            mesh.pop(key, None)

    folder.mkdir(parents=True, exist_ok=True)
    for target, data in material_files.items():
        target.parent.mkdir(exist_ok=True)
        target.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n', encoding='utf-8', newline='\n')
    for filename, image in images.items():
        target = inside(folder, 'Textures/' + filename)
        target.parent.mkdir(exist_ok=True)
        shutil.copy2(image, target)
    inside(folder, name + '.bin').write_bytes(binary)
    destination.write_text(json.dumps(mesh, ensure_ascii=False, indent=2) + '\n', encoding='utf-8', newline='\n')
    notice = folder / 'SOURCE-NOTICE.md'
    if not notice.exists() and not (folder / 'MODEL-NOTICE.md').exists():
        if (export / notice.name).is_file():
            shutil.copy2(export / notice.name, notice)
        else:
            notice.write_text('Local capture study asset. Original game assets retain their original rights.\n'
                              'Capture SHA256: ' + manifest['captureSha256'] + '\n', encoding='utf-8')
    print(destination.relative_to(content).as_posix())


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('export', type=Path)
    parser.add_argument('project', type=Path)
    parser.add_argument('--recipe', required=True, type=Path)
    parser.add_argument('--reports', nargs='+', type=Path, default=[],
                        help='Read authored material mappings. Omit for a geometry-only update.')
    parser.add_argument('--matrix', type=Path, help='Override the default offline source-to-project transform')
    args = parser.parse_args()
    install(args.export, args.project.resolve(), args.recipe, args.reports, args.matrix)
