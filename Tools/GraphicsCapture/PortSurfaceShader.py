"""Inspect a captured pixel shader. Keep DXC intermediates temporary and emit a report only."""
import argparse
import json
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory

from ConversionFiles import offline_path, read_json, read_recipe, work_directory
from SpecializeShader import specialize


def reflected_locations(reflection):
    signature = reflection.split('; Input signature:', 1)[1].split('; Output signature:', 1)[0]
    return {int(index) for index, used in re.findall(
        r'^; TEXCOORD[ \t]+(\d+)[ \t]+\w+[ \t]+\d+[ \t]+\w+[ \t]+\w+[ \t]*([^\r\n]*)', signature, re.M) if used.strip()}


def emit(export, event, project, program_name, output, tools, recipe):
    export = offline_path(project, export)
    output = work_directory(offline_path(project, output))
    if not re.fullmatch(r'[A-Za-z0-9_]+', program_name):
        raise ValueError('Expected a shader name without a directory or extension')
    manifest = read_json(export / 'manifest.json')
    space = recipe.get('sourceSpace')
    if space and space['sourceCaptureSha256'] != manifest['captureSha256']:
        raise ValueError('Coordinate transform belongs to another capture')
    output.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=output) as scratch:
        source, reflection = reflect(export, event, program_name, Path(scratch), tools, recipe)
    bindings = read_json(export / f'Bindings/EID_{event}/bindings.json')
    report = describe(event, manifest, bindings, source, reflection, recipe)
    (output / (program_name + '.port.json')).write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    return report


def reflect(export, event, program_name, output, tools, recipe):
    source_file = output / (program_name + ".hlsl")
    specialize(export, event, source_file, tools / "spirv-cross.exe")
    source = source_file.read_text(encoding="utf-8")
    output_type = re.search(r"struct SPIRV_Cross_Output\s*\{(.*?)\};", source, re.S)[1]
    target = recipe.get('outputTarget', 0)
    output_match = re.search(r"float([1-4]?)\s+(\w+)\s*:\s*SV_Target" + str(target) + r'\b', output_type)
    if not output_match:
        raise ValueError('The selected draw has no color output at target ' + str(target))
    color_width, color = output_match.groups()
    for name, location in re.findall(r"\buint\s+(\w+)\s*:\s*TEXCOORD(\d+)", source):
        if location in recipe.get("flatInputs", {}):
            value = recipe["flatInputs"][location]
            if not isinstance(value, int) or value < 0 or value > 0xffffffff:
                raise ValueError("Expected an unsigned flat input")
            source = source.replace(name + " = stage_input." + name + ";", name + " = " + str(value) + "u;")
    source_file.write_text(source, encoding="utf-8")
    binary = source_file.with_suffix(".dxil")
    compile_file, compile_entry = source_file, 'main'
    if 'outputTarget' in recipe:
        # Reflect the selected output, so unrelated MRT outputs do not retain resources
        # or varyings that this pass never reads (e.g. velocity in a normal-only pass).
        selected = 'main(input).' + color
        if color_width == '3':
            selected = 'float4(' + selected + ', 1)'
        compile_file, compile_entry = source_file.with_suffix('.selected.hlsl'), 'SelectedOutput'
        compile_file.write_text(source + '\nfloat4 SelectedOutput(SPIRV_Cross_Input input) : SV_Target0\n'
                               '{ return ' + selected + '; }\n', encoding='utf-8')
    subprocess.run([str(tools / "dxc.exe"), "-T", "ps_6_6", "-E", compile_entry, "-HV", "2021", "-O3",
                    str(compile_file), "-Fo", str(binary)], check=True, capture_output=True)
    reflection = subprocess.check_output([str(tools / "dxc.exe"), "-dumpbin", str(binary)], text=True)
    return source, reflection


def describe(event, manifest, bindings, source, reflection, recipe):
    active_locations = reflected_locations(reflection) if 'outputTarget' in recipe else None
    table = reflection.split('; Resource Bindings:', 1)[1].split('; ViewId state:', 1)[0]
    active = set(re.findall(r'^; (\w+)\s+(?:sampler|texture)\s+', table, re.M))
    pipeline = bindings['pipeline']['stages']['ShaderStage.Pixel']
    resources = pipeline['readOnly'] + pipeline['readWrite']
    textures = {item['resource']: item for item in manifest['textures']}
    scene_inputs = recipe.get('sceneInputs', {})
    receipt = []
    pattern = r'(Texture\w+<float4>|ByteAddressBuffer)\s+(\w+)\s*:\s*register\(t(\d+),\s*space(\d+)\);'
    for kind, name, register, space in re.findall(pattern, source):
        if name not in active:
            continue
        descriptor = next(item for item in resources if item['binding'] == int(register) and item['set'] == int(space))
        identity = descriptor['resource']
        item = {'binding': int(register), 'space': int(space), 'source': identity, 'type': kind}
        if identity in scene_inputs:
            item['sceneInput'] = scene_inputs[identity]
        elif kind == 'ByteAddressBuffer':
            item.update(byteOffset=descriptor['byteOffset'], byteSize=descriptor['byteSize'])
        else:
            texture = textures[identity]
            if texture['frameResource']:
                raise ValueError('Unmapped live frame texture: ' + identity)
            item['dds'] = texture['dds']
        receipt.append(item)

    sampler_receipts = []
    pattern = r'(SamplerState|SamplerComparisonState)\s+(\w+)\s*:\s*register\(s(\d+),\s*space(\d+)\);'
    for kind, name, register, space in re.findall(pattern, source):
        if name not in active:
            continue
        descriptor = next((item for item in pipeline['samplers']
                           if item.get('binding') == int(register) and item.get('set') == int(space)), None)
        if descriptor is None:
            raise ValueError(f'Missing sampler s{register} in space {space}')
        state = descriptor['state']
        if kind == "SamplerComparisonState":
            preset = "shadowGreaterClamp" if state["compareFunction"] == 4 else "shadowLessClamp"
        else:
            wrap = state["addressU"] == 0
            point = state["filter"]["minify"] == 1 and state["filter"]["magnify"] == 1
            if point:
                preset = "pointWrap" if wrap else "pointClamp"
            elif state["filter"]["mip"] == 1:
                preset = "linearMipPointWrap" if wrap else "linearMipPointClamp"
            else:
                preset = "linearWrap" if wrap else "linearClamp"
        sampler_receipts.append({'binding': int(register), 'space': int(space), 'preset': preset})

    inputs = re.search(r'struct SPIRV_Cross_Input\s*\{(.*?)\};', source, re.S)[1]
    choice = next((draw for draw in manifest['selection']['draws'] if draw['event'] == event), None)
    position = choice.get('attributes', {}).get('POSITION') if choice else None
    custom = []
    vertex_uv = None
    for width, location in re.findall(r'float([1-4]?)\s+\w+\s*:\s*TEXCOORD(\d+)', inputs):
        if active_locations is not None and int(location) not in active_locations:
            continue
        attribute = '_output' + location
        if location == '0' and width == '2':
            if choice:
                vertex_uv = attribute
        elif attribute != position or width != '3':
            custom.append(attribute)
    return {'analysisOnly': True, 'event': event, 'captureSha256': manifest['captureSha256'],
            'bindings': receipt, 'samplers': sampler_receipts, 'customAttributes': custom,
            'vertexUV': vertex_uv, 'outputTarget': recipe.get('outputTarget', 0)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path)
    parser.add_argument("event", type=int)
    parser.add_argument("project", type=Path)
    parser.add_argument("program")
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--tools", required=True, type=Path)
    parser.add_argument("--recipe", required=True, type=Path)
    args = parser.parse_args()
    project = args.project.resolve()
    recipe = read_recipe(project, args.recipe)
    emit(args.export.resolve(), args.event, project, args.program, args.output.resolve(), args.tools.resolve(), recipe)
    print(args.output / (args.program + '.port.json'))
