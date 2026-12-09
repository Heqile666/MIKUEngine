"""Install a packaged captured mesh using asset-level surface programs and a recorded transform."""
import argparse
from pathlib import Path
import shutil
import numpy as np

from MeshVaryings import append_custom_attributes, append_vertex_uv
from PrepareCharacterScene import read_json, write_json
from SurfaceStates import captured_surface_state


def install(export, project, recipe_file, reports, transform_file):
    recipe = read_json(recipe_file)
    content = project.parent / read_json(project).get('contentDirectory', 'Content')
    folder = (content / recipe['assetDirectory']).resolve()
    if not folder.is_relative_to(content.resolve()):
        raise ValueError('Asset directory must stay inside project Content')
    folder.mkdir(parents=True, exist_ok=True)
    manifest = read_json(export / 'manifest.json')
    programs = {entry['event']: entry for entry in (read_json(path) for path in reports)}
    mesh = read_json(export / 'Meshes/Character.gltf')
    binary = bytearray((export / 'Meshes/Character.bin').read_bytes())
    name = recipe['assetName']
    included = set(recipe.get('includeEvents', [choice['event'] for choice in manifest['selection']['draws']]))
    mesh['buffers'][0]['uri'] = name + '.bin'
    for image in mesh.get('images', []):
        source = (export / 'Meshes' / image['uri']).resolve()
        destination = folder / 'Textures' / source.name
        destination.parent.mkdir(exist_ok=True)
        shutil.copy2(source, destination)
        image['uri'] = 'Textures/' + destination.name
    for index, choice in enumerate(manifest['selection']['draws']):
        if choice['event'] not in included:
            continue
        report = programs[choice['event']]
        if report['captureSha256'] != manifest['captureSha256']:
            raise ValueError('Surface program and mesh must come from the same capture')
        append_custom_attributes(export, choice['event'], report['customAttributes'], mesh, binary, index)
        if report.get('vertexUV'):
            append_vertex_uv(export, choice['event'], report['vertexUV'], mesh, binary, index)
        binding = read_json(export / ('Bindings/EID_{}/bindings.json'.format(choice['event'])))
        # glTF culls back faces. A source front-cull draw exposes the opposite side of each triangle.
        if (binding.get('rasterizer', {}).get('cullMode') == 1) != recipe.get('reverseWinding', False):
            primitive = mesh['meshes'][0]['primitives'][index]
            accessor = mesh['accessors'][primitive['indices']]
            view = mesh['bufferViews'][accessor['bufferView']]
            offset = view.get('byteOffset', 0) + accessor.get('byteOffset', 0)
            dtype = {5123: '<u2', 5125: '<u4'}[accessor['componentType']]
            triangles = np.frombuffer(binary, dtype=dtype, count=accessor['count'], offset=offset).copy().reshape(-1, 3)
            triangles[:, [1, 2]] = triangles[:, [2, 1]]
            binary[offset:offset + triangles.nbytes] = triangles.tobytes()
        material = mesh['materials'][mesh['meshes'][0]['primitives'][index]['material']]
        if 'TEXCOORD_0' not in mesh['meshes'][0]['primitives'][index]['attributes']:
            material.get('pbrMetallicRoughness', {}).pop('baseColorTexture', None)
        material['extras'] = {'mikuShader': report['shader'], 'mikuSurface': {'parameters': report['parameters']}}
        state = recipe.get('surfaceStates', {}).get(str(choice['event']))
        if recipe.get('copyRenderState'):
            reference = recipe.get('prepassStencilReferences', {}).get(str(choice['event']))
            state = captured_surface_state(binding, choice['event'] in recipe.get('depthPrepassEvents', []), reference,
                recipe.get('translucencySortPriorities', {}).get(str(choice['event']), 0))
        if state is not None:
            prepass = recipe.get('prepassStates', {}).get(str(choice['event']))
            if prepass is not None:
                state['prepass'] = prepass
            material['extras']['mikuRenderState'] = state
    primitives = [primitive for primitive in mesh['meshes'][0]['primitives'] if primitive['extras']['event'] in included]
    material_indices = list(dict.fromkeys(primitive['material'] for primitive in primitives))
    mesh['materials'] = [mesh['materials'][index] for index in material_indices]
    for primitive in primitives:
        primitive['material'] = material_indices.index(primitive['material'])
    mesh['meshes'][0]['primitives'] = primitives
    matrix = np.array(read_json(transform_file)['basis'])
    mesh['nodes'][0]['matrix'] = matrix.flatten(order='F').tolist()
    mesh['buffers'][0]['byteLength'] = len(binary)
    (folder / (name + '.bin')).write_bytes(binary)
    write_json(folder / (name + '.gltf'), mesh)
    notice = export / 'SOURCE-NOTICE.md'
    if notice.exists():
        shutil.copy2(notice, folder / 'SOURCE-NOTICE.md')
    else:
        (folder / 'SOURCE-NOTICE.md').write_text(
            'Local capture study asset. Original game assets retain their original rights.\n'
            'Capture SHA256: ' + manifest['captureSha256'] + '\n', encoding='utf-8')
    print((folder / (name + '.gltf')).relative_to(content).as_posix())


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('export', type=Path)
    parser.add_argument('project', type=Path)
    parser.add_argument('--recipe', required=True, type=Path)
    parser.add_argument('--reports', required=True, nargs='+', type=Path)
    parser.add_argument('--matrix', required=True, type=Path)
    args = parser.parse_args()
    install(args.export.resolve(), args.project.resolve(), args.recipe.resolve(), args.reports, args.matrix.resolve())
