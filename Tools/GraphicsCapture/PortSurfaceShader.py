"""Translate a selected captured pixel shader onto the existing mesh/bindless interface.

Constants and calculations are retained. Intermediate frame images are represented
by live scene inputs; the importer refuses to package them as character textures.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess

import numpy as np
from SpecializeShader import read_json, specialize
from ConnectSceneLights import connect_program
from ConnectSceneView import connect_program as connect_view
from OptimizeShaderConstants import fold


def reflected_locations(reflection):
    signature = reflection.split('; Input signature:', 1)[1].split('; Output signature:', 1)[0]
    return {int(index) for index, used in re.findall(
        r'^; TEXCOORD[ \t]+(\d+)[ \t]+\w+[ \t]+\d+[ \t]+\w+[ \t]+\w+[ \t]*([^\r\n]*)', signature, re.M) if used.strip()}


def emit(export, event, project, program_name, matrix, output, tools, recipe):
    bindings = read_json(export / ("Bindings/EID_{}/bindings.json".format(event)))
    manifest = read_json(export / "manifest.json")
    textures = {entry["resource"]: entry for entry in manifest["textures"]}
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
    active_locations = None
    if 'outputTarget' in recipe:
        active_locations = reflected_locations(reflection)
    table = reflection.split("; Resource Bindings:", 1)[1].split("; ViewId state:", 1)[0]
    active = set(re.findall(r"^; (\w+)\s+(?:sampler|texture)\s+", table, re.M))
    source = source_file.read_text(encoding="utf-8")
    content = project.parent / read_json(project)["contentDirectory"]
    folder = content / recipe["shaderDirectory"]
    folder.mkdir(parents=True, exist_ok=True)
    asset_folder = content / recipe["assetDirectory"]
    pipeline = bindings["pipeline"]["stages"]["ShaderStage.Pixel"]
    resources = pipeline["readOnly"] + pipeline["readWrite"]
    parameters, declarations, aliases, receipt = {}, [], [], []
    scene_inputs = recipe.get("sceneInputs", {})
    scene_semantics = {"SceneDepth": 0, "ScreenShadingMask": 1, "SceneNormal": 2, "ShadowDepth": 3,
                       "SceneColor": 4, "Bloom": 5, "ShadowCasterMask": 6, "Lighting": 7, "EmptyShadowDepth": 8}
    resource_pattern = r"((?:Texture\w+<float4>|ByteAddressBuffer))\s+(\w+)\s*:\s*register\(t(\d+),\s*space(\d+)\);"

    def resource(match):
        kind, name, register, space = match.groups()
        if name not in active:
            return match[0]
        descriptor = next(entry for entry in resources if entry["binding"] == int(register) and entry["set"] == int(space))
        identity = descriptor["resource"]
        if identity in scene_inputs:
            label = scene_inputs[identity]
            semantic = scene_semantics[label]
            aliases.append("#define {} SourceSceneTexture({}u)".format(name, semantic))
            receipt.append({"binding": int(register), "space": int(space), "source": identity, "sceneInput": label})
            return ""
        parameter = ("Data" if kind == "ByteAddressBuffer" else "Texture") + "Binding" + space + "_" + register
        data_folder = asset_folder / ("Buffers" if kind == "ByteAddressBuffer" else "Textures")
        data_folder.mkdir(parents=True, exist_ok=True)
        if kind == "ByteAddressBuffer":
            dependency = next(entry for entry in bindings["bufferDependencies"]
                              if entry["resource"] == identity and entry["stage"] == "ShaderStage.Pixel")
            raw = (export / dependency["path"]).read_bytes()
            start = descriptor["byteOffset"] - dependency["readByteOffset"]
            count = min(descriptor["byteSize"], len(raw) - start)
            raw = raw[start:start + count]
            if not raw or len(raw) % 4:
                raise ValueError("Invalid word-aligned shader buffer view: " + identity)
            filename = "buffer_" + hashlib.sha256(raw).hexdigest()[:16] + ".buffer"
            (data_folder / filename).write_bytes(raw)
        else:
            texture = textures[identity]
            if (texture["frameResource"] and max(texture["width"], texture["height"], texture["depth"]) > 1
                    and texture["arraySize"] != 6 and identity not in recipe.get("staticResources", {})):
                raise ValueError("Unmapped live frame texture: " + identity)
            filename = "texture_" + identity.split("::")[-1] + ".dds"
            shutil.copy2(export / texture["dds"], data_folder / filename)
        declarations.append(kind + " " + parameter + ";")
        parameters[parameter] = data_folder.name + "/" + filename
        aliases.append("#define {} {}".format(name, parameter))
        receipt.append({"binding": int(register), "space": int(space), "source": identity, "parameter": parameter, "asset": parameters[parameter]})
        return ""

    source = re.sub(resource_pattern, resource, source)
    sampler_states = iter(sorted(pipeline["samplers"], key=lambda item: item["reflectionIndex"]))
    sampler_receipts = []

    def sampler(match):
        kind, name, register, space = match.groups()
        descriptor = next((item for item in pipeline["samplers"]
                           if item.get("binding") == int(register) and item.get("set") == int(space)), None)
        state = (descriptor if descriptor is not None else next(sampler_states))["state"]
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
        aliases.append("#define {} {}".format(name, preset))
        sampler_receipts.append({"binding": int(register), "space": int(space), "preset": preset})
        return ""

    source = re.sub(r"(SamplerState|SamplerComparisonState)\s+(\w+)\s*:\s*register\(s(\d+),\s*space(\d+)\);", sampler, source)
    main = re.search(r"SPIRV_Cross_Output main\(SPIRV_Cross_Input stage_input\)", source)
    body = source[main.end():]
    initialization = body[body.index("{") + 1:body.index("    frag_main();")]
    source = source[:main.start()]
    early_depth = "[earlydepthstencil]" in source[-100:]
    if early_depth:
        source = source.rsplit("[earlydepthstencil]", 1)[0]
    inputs = re.search(r"struct SPIRV_Cross_Input\s*\{(.*?)\};", source, re.S)[1]
    choice = next((choice for choice in manifest["selection"]["draws"] if choice["event"] == event), None)
    position_location = int(choice["attributes"]["POSITION"].replace("_output", "")) if choice and choice["attributes"]["POSITION"].startswith("_output") else -1
    custom = []
    vertex_uv = None
    inverse = np.linalg.inv(np.array(matrix))
    values = ", ".join("{:.12g}".format(value) for value in inverse.flatten())
    for width, name, location in re.findall(r"float([1-4]?)\s+(\w+)\s*:\s*TEXCOORD(\d+)", inputs):
        components = int(width or 1)
        if active_locations is not None and int(location) not in active_locations:
            value = '0'
        elif int(location) == 0 and components == 2:
            value = "input.uv" if choice else "float2(input.uv.x, 1.0 - input.uv.y)"
            if choice:
                vertex_uv = "_output0"
        elif int(location) == position_location and components == 3:
            value = "mul(sourceFromWorld, float4(input.worldPosition, 1.0)).xyz"
        else:
            channel = len(custom)
            custom.append("_output" + location)
            value = "input.custom{}{}".format(channel, "." + "xyzw"[:components] if components < 4 else "")
        initialization = initialization.replace("stage_input." + name + ";", value + ";")
    if len(custom) > 8:
        raise ValueError("Mesh shader exceeds the supported optional attribute channels")
    initialization = initialization.replace("stage_input.gl_FragCoord;", "input.position;")
    initialization = initialization.replace("stage_input.gl_FrontFacing;", "frontFace;")
    viewport_scale = recipe.get("viewportScale", 1.0)
    if not isinstance(viewport_scale, (float, int)) or not 0 < viewport_scale <= 1:
        raise ValueError("Expected a viewport scale in (0, 1]")
    initialization = initialization.replace("gl_FragCoord = input.position;", "gl_FragCoord = input.position;\n    gl_FragCoord.y = GetViewUniforms().viewportSize.y * {:.12g} - gl_FragCoord.y;".format(viewport_scale))
    if color_width == '3':
        color = 'float4(' + color + ', 1.0)'
    bridge = "\n".join(aliases) + "\n"
    source = bridge + source + "\nfloat4 EvaluateSourceSurface(VertexOutput input, bool frontFace)\n{\n    const float4x4 sourceFromWorld = float4x4(" + values + ");\n" + initialization + "    frag_main();\n    return " + color + ";\n}\n"
    generated = folder / "Generated"
    generated.mkdir(exist_ok=True)
    scene_bridge = os.path.relpath(content / recipe["sceneBridge"], folder).replace(os.sep, "/")
    program = "\n".join(declarations) + '\n#include "' + scene_bridge + '"\n#include "Generated/' + program_name + '.hlsli"\n\nfloat4 PSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0\n{\n    return EvaluateSourceSurface(input, frontFace);\n}\n'
    if "normalFromWorld" in recipe:
        normal_matrix = np.array(recipe["normalFromWorld"])
        if normal_matrix.shape != (3, 3) or not np.isfinite(normal_matrix).all():
            raise ValueError("Expected a finite source normal transform")
        program = "#define SOURCE_NORMAL_FROM_WORLD float3x3(" + ", ".join("{:.12g}".format(value) for value in normal_matrix.flat) + ")\n" + program
    if early_depth:
        program = program.replace("float4 PSMain(", "[earlydepthstencil]\nfloat4 PSMain(")
    live_lights = False
    if recipe.get('lightingRig'):
        rig_file = (project.parent / recipe['lightingRig']).resolve()
        if not rig_file.is_relative_to(project.parent.resolve()):
            raise ValueError('Lighting rig must stay inside the project')
        rig = read_json(rig_file)
        if rig['sourceCaptureSha256'] != manifest['captureSha256']:
            raise ValueError('Lighting rig belongs to another capture')
        source, program, removed, live_lights = connect_program(source, program, rig)
        source, program = connect_view(source, program, rig)
        for name in removed:
            parameters.pop(name, None)
        receipt = [binding for binding in receipt if binding.get('parameter') not in removed]
    domain = recipe.get("domain", "Surface")
    header = ["// @domain " + domain]
    if domain == "ScreenPass":
        header.append("// @pass " + recipe["pass"])
    if recipe.get("lightParameters"):
        header.append("// @lightParameters " + recipe["lightParameters"])
    # Expose the channels after view substitution. A captured varying can be
    # replaced entirely by a live camera transform and need no vertex stream.
    for index in sorted(set(re.findall(r"\binput\.custom(\d+)\b", source)), key=int):
        header.extend(['// @vertexAttribute("CUSTOM' + index + '")', 'float4 custom' + index + ';'])
    program = "\n".join(header) + "\n" + program
    source = fold(source)
    (generated / (program_name + ".hlsli")).write_text(source, encoding="utf-8")
    (folder / (program_name + ".hlsl")).write_text(program, encoding="utf-8")
    shader_path = os.path.relpath(folder / (program_name + ".hlsl"), asset_folder).replace(os.sep, "/")
    report = {"event": event, "shader": shader_path, "customAttributes": custom,
              "parameters": parameters, "bindings": receipt, "samplers": sampler_receipts,
              "vertexUV": vertex_uv, "captureSha256": manifest["captureSha256"], "liveLocalLights": live_lights}
    (output / (program_name + ".port.json")).write_text(json.dumps(report, indent=2), encoding="utf-8")
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path)
    parser.add_argument("event", type=int)
    parser.add_argument("project", type=Path)
    parser.add_argument("program")
    parser.add_argument("--matrix", required=True, type=Path, help="Import record containing the source-to-world basis")
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--tools", required=True, type=Path)
    parser.add_argument("--recipe", required=True, type=Path)
    args = parser.parse_args()
    emit(args.export.resolve(), args.event, args.project.resolve(), args.program, read_json(args.matrix)["basis"],
         args.output.resolve(), args.tools.resolve(), read_json(args.recipe))
