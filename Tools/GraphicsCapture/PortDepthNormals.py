"""Compare exported depth/normal inputs with the surface layout without touching assets."""
import argparse
import json
from pathlib import Path

from ConversionFiles import inside, offline_path, read_json, read_recipe, work_directory
from PortSurfaceShader import emit
from SurfaceStates import captured_prepass_state


def port(export, project, recipe_file, tools, output):
    export = offline_path(project, export)
    output = work_directory(offline_path(project, output))
    recipe = read_recipe(project, recipe_file)
    if recipe.get('normalEncoding') != 'octahedralXZ':
        raise ValueError('Expected an octahedral XZ normal output')
    records = []
    for draw in recipe['draws']:
        profile = draw.get('surface') or recipe['surfaceRecipe']['materials'][str(draw['surfaceEvent'])]
        program = profile['program']
        event = draw['normalEvent']
        options = {**recipe, 'outputTarget': draw.get('outputTarget', recipe['outputTarget'])}
        report = emit(export, event, project, program, inside(output, program), tools, options)
        attributes = profile.get('customAttributes', [])
        if not set(report['customAttributes']).issubset(attributes):
            raise ValueError('Normal pass uses unavailable surface attributes for ' + program)
        slots = [attributes.index(attribute) for attribute in report['customAttributes']]
        bindings = read_json(export / f'Bindings/EID_{event}/bindings.json')
        records.append({'program': program, 'normalEvent': event, 'surfaceSlots': slots,
                        'prepass': captured_prepass_state(bindings, options['outputTarget'])})
    output.mkdir(parents=True, exist_ok=True)
    (output / 'NormalPasses.json').write_text(json.dumps(records, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('export', type=Path)
    parser.add_argument('project', type=Path)
    parser.add_argument('--recipe', required=True, type=Path)
    parser.add_argument('--tools', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    port(args.export.resolve(), args.project.resolve(), args.recipe.resolve(), args.tools.resolve(), args.output.resolve())
