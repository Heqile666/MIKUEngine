"""Rebuild material normal entries from captured prepasses and their surface layouts."""
import argparse
import json
from pathlib import Path
import shutil

from AttachDepthNormals import attach, read_json
from PortSurfaceShader import emit
from SurfaceStates import captured_prepass_state


def port(export, project, recipe_file, matrix_file, tools, output, backup):
    recipe = read_json(recipe_file)
    if recipe.get('normalEncoding') != 'octahedralXZ':
        raise ValueError('This adapter expects an octahedral XZ normal output')
    surface_recipe = (project.parent / recipe['surfaceRecipe']).resolve()
    if not surface_recipe.is_relative_to(project.parent):
        raise ValueError('Surface recipe must stay inside the project')
    surfaces = read_json(surface_recipe)
    content = project.parent / read_json(project).get('contentDirectory', 'Content')
    stage = output / 'Staging'
    stage.mkdir(parents=True, exist_ok=True)
    stage_project = stage / 'Normals.project'
    stage_project.write_text('{"version":1,"contentDirectory":"Content"}\n', encoding='utf-8')
    if recipe.get('lightingRig'):
        rig = (project.parent / recipe['lightingRig']).resolve()
        if not rig.is_relative_to(project.parent):
            raise ValueError('Lighting rig must stay inside the project')
        target = stage / recipe['lightingRig']
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(rig, target)
    matrix = read_json(matrix_file)['basis']
    records = []
    for draw in recipe['draws']:
        profile = draw['surface'] if 'surface' in draw else surfaces['materials'][str(draw['surfaceEvent'])]
        program = Path(profile['shader']).stem
        intermediate = output / program
        intermediate.mkdir(parents=True, exist_ok=True)
        options = {**recipe, 'outputTarget': draw.get('outputTarget', recipe['outputTarget'])}
        report = emit(export, draw['normalEvent'], stage_project, program, matrix, intermediate, tools, options)
        folder = stage / 'Content' / recipe['shaderDirectory']
        mesh_key = draw.get('mesh', recipe['mesh'])
        record = attach(project, mesh_key, profile['displayName'], folder / 'Generated' / (program + '.hlsli'),
                        folder / (program + '.hlsl'), report, profile.get('customAttributes', []),
                        stage / 'Content' / recipe['assetDirectory'], backup)
        # Preserve added normal texture defaults when PrepareCharacterScene regenerates the glTF.
        profile['parameters'] = record['parameters']
        bindings = read_json(export / ('Bindings/EID_' + str(draw['normalEvent']) + '/bindings.json'))
        prepass = captured_prepass_state(bindings, recipe['outputTarget'])
        mesh_file = content / mesh_key
        mesh = read_json(mesh_file)
        material = next(item for item in mesh['materials'] if item['name'] == profile['displayName'])
        material['extras'].setdefault('mikuRenderState', {})['prepass'] = prepass
        mesh_file.write_text(json.dumps(mesh, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        if 'surface' not in draw:
            profile['prepass'] = prepass
        record['prepass'] = prepass
        records.append(record)
        print(json.dumps(record, ensure_ascii=False), flush=True)
    saved = backup / 'SurfaceRecipe.json'
    saved.parent.mkdir(parents=True, exist_ok=True)
    if not saved.exists():
        shutil.copy2(surface_recipe, saved)
    surface_recipe.write_text(json.dumps(surfaces, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    (output / 'NormalPasses.json').write_text(json.dumps(records, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('export', type=Path)
    parser.add_argument('project', type=Path)
    parser.add_argument('--recipe', required=True, type=Path)
    parser.add_argument('--matrix', required=True, type=Path)
    parser.add_argument('--tools', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--backup', required=True, type=Path)
    args = parser.parse_args()
    port(args.export.resolve(), args.project.resolve(), args.recipe.resolve(), args.matrix.resolve(),
         args.tools.resolve(), args.output.resolve(), args.backup.resolve())
