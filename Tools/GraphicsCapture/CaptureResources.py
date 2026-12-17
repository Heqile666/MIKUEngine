"""Offline RenderDoc inventory/export. Run with the Python version matching renderdoc.pyd."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import struct
import sys

from ConversionFiles import work_directory


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2), encoding="utf-8")


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def resource_id(value):
    return str(value)


def buffer_binding(value):
    return {"resource": resource_id(value.resourceId), "byteOffset": value.byteOffset,
            "byteStride": value.byteStride, "byteSize": value.byteSize}


def format_info(value):
    return {"name": value.Name(), "type": str(value.type), "componentType": str(value.compType),
            "components": value.compCount, "componentBytes": value.compByteWidth,
            "special": value.Special(), "srgb": value.SRGBCorrected(), "bgra": value.BGRAOrder()}


def descriptor_info(value):
    descriptor = value.descriptor
    access = value.access
    return {"resource": resource_id(descriptor.resource), "type": str(descriptor.type),
            "stage": str(access.stage), "reflectionIndex": access.index,
            "arrayElement": access.arrayElement, "unused": access.staticallyUnused,
            "store": resource_id(access.descriptorStore), "storeByteOffset": access.byteOffset,
            "byteOffset": descriptor.byteOffset, "byteSize": descriptor.byteSize,
            "format": format_info(descriptor.format), "firstMip": descriptor.firstMip,
            "numMips": descriptor.numMips, "firstSlice": descriptor.firstSlice,
            "numSlices": descriptor.numSlices}


def describe_bindings(values, definitions):
    result = []
    for value in values:
        entry = descriptor_info(value)
        if value.access.index < len(definitions):
            definition = definitions[value.access.index]
            entry.update({"name": definition.name, "binding": definition.fixedBindNumber,
                          "set": definition.fixedBindSetOrSpace})
        result.append(entry)
    return result


def scalar_fields(value, depth=0):
    result = {}
    for name in dir(value):
        if name.startswith("_") or name in ("this", "thisown"):
            continue
        field = getattr(value, name)
        if callable(field):
            continue
        if isinstance(field, (str, bool, int, float)):
            result[name] = field
        elif isinstance(field, (tuple, list)):
            result[name] = list(field)
        elif hasattr(field, "this") and depth < 3:
            result[name] = scalar_fields(field, depth + 1)
        else:
            result[name] = str(field)
    return result


def walk_actions(actions, structured, parents=()):
    for action in actions:
        name = action.GetName(structured)
        yield action, list(parents), name
        for child in walk_actions(action.children, structured, parents + (name,)):
            yield child


def pipeline_info(controller, rd, compute=False):
    state = controller.GetPipelineState()
    result = {"topology": str(state.GetPrimitiveTopology()),
              "indexBuffer": buffer_binding(state.GetIBuffer()),
              "vertexBuffers": [buffer_binding(value) for value in state.GetVBuffers()],
              "attributes": [], "stages": {},
              "outputs": [resource_id(value.resource) for value in state.GetOutputTargets()],
              "depth": resource_id(state.GetDepthTarget().resource)}
    for value in state.GetVertexInputs():
        result["attributes"].append({"name": value.name, "slot": value.vertexBuffer,
                                     "byteOffset": value.byteOffset, "used": value.used,
                                     "perInstance": value.perInstance,
                                     "format": format_info(value.format)})
    stages = (rd.ShaderStage.Compute,) if compute else (rd.ShaderStage.Vertex, rd.ShaderStage.Pixel)
    for stage in stages:
        shader = state.GetShader(stage)
        if shader == rd.ResourceId.Null():
            continue
        reflection = state.GetShaderReflection(stage)
        if reflection is None:
            continue
        result["stages"][str(stage)] = {
            "shader": resource_id(shader), "entry": state.GetShaderEntryPoint(stage),
            "readOnly": describe_bindings(state.GetReadOnlyResources(stage, True), reflection.readOnlyResources),
            "readWrite": describe_bindings(state.GetReadWriteResources(stage, True), reflection.readWriteResources),
            "constants": describe_bindings(state.GetConstantBlocks(stage, True), reflection.constantBlocks),
            "samplers": [{"reflectionIndex": value.access.index,
                          "arrayElement": value.access.arrayElement,
                          "binding": reflection.samplers[value.access.index].fixedBindNumber,
                          "set": reflection.samplers[value.access.index].fixedBindSetOrSpace,
                          "state": scalar_fields(value.sampler), "filter": scalar_fields(value.sampler.filter)}
                         for value in state.GetSamplers(stage, True)],
            "inputs": [{"name": value.varName, "semantic": value.semanticIdxName,
                        "register": value.regIndex, "components": value.compCount,
                        "system": str(value.systemValue)} for value in reflection.inputSignature],
            "resources": [{"name": value.name, "binding": value.fixedBindNumber,
                           "set": value.fixedBindSetOrSpace, "texture": value.isTexture,
                           "type": str(value.descriptorType)} for value in reflection.readOnlyResources]}
    return result


def inventory(controller, rd, capture_path, output):
    report = {"schemaVersion": 1, "capture": str(capture_path), "sha256": sha256(capture_path),
              "frame": controller.GetFrameInfo().frameNumber,
              "api": str(controller.GetAPIProperties().pipelineType),
              "textures": [], "buffers": [], "actions": []}
    names = {resource_id(value.resourceId): value.name for value in controller.GetResources()}
    for value in controller.GetTextures():
        report["textures"].append({"resource": resource_id(value.resourceId),
            "name": names.get(resource_id(value.resourceId), ""), "width": value.width,
            "height": value.height, "depth": value.depth, "mips": value.mips,
            "arraysize": value.arraysize, "format": format_info(value.format),
            "byteSize": value.byteSize})
    for value in controller.GetBuffers():
        report["buffers"].append({"resource": resource_id(value.resourceId),
            "name": names.get(resource_id(value.resourceId), ""), "length": value.length})
    structured = controller.GetStructuredFile()
    actions = list(walk_actions(controller.GetRootActions(), structured))
    selected = [(action, parents, name) for action, parents, name in actions
                if action.flags & (rd.ActionFlags.Drawcall | rd.ActionFlags.Dispatch)]
    for index, (action, parents, name) in enumerate(selected):
        controller.SetFrameEvent(action.eventId, True)
        entry = {"event": action.eventId, "name": name, "parents": parents,
                 "flags": str(action.flags), "numIndices": action.numIndices,
                 "numInstances": action.numInstances, "baseVertex": action.baseVertex,
                 "indexOffset": action.indexOffset, "vertexOffset": action.vertexOffset,
                 "instanceOffset": action.instanceOffset}
        entry.update(pipeline_info(controller, rd, bool(action.flags & rd.ActionFlags.Dispatch)))
        report["actions"].append(entry)
        if index % 25 == 0:
            print("Inspected {}/{} actions (EID {})".format(index + 1, len(selected), action.eventId), flush=True)
    write_json(output / "inventory.json", report)
    print("Inventory saved: {} actions, {} textures".format(len(selected), len(report["textures"])), flush=True)


def variable_info(value):
    result = {"name": value.name, "rows": value.rows, "columns": value.columns,
              "type": str(value.type), "rowMajor": value.RowMajor()}
    if value.members:
        result["members"] = [variable_info(member) for member in value.members]
    elif str(value.type).endswith(("Float", "Half")):
        result["value"] = list(value.value.f32v)[:value.rows * value.columns]
    elif str(value.type).endswith("Double"):
        result["value"] = list(value.value.f64v)[:value.rows * value.columns]
    elif str(value.type).endswith("SInt"):
        result["value"] = list(value.value.s32v)[:value.rows * value.columns]
    else:
        result["value"] = list(value.value.u32v)[:value.rows * value.columns]
    return result


def save_shader(controller, rd, state, stage, output):
    reflection = state.GetShaderReflection(stage)
    if reflection is None:
        return None
    shader = state.GetShader(stage)
    shader_name = "shader_{}_{}".format(str(shader).split("::")[-1], str(stage).split(".")[-1].lower())
    folder = output / "Shaders"
    folder.mkdir(parents=True, exist_ok=True)
    pipeline = state.GetComputePipelineObject() if stage == rd.ShaderStage.Compute else state.GetGraphicsPipelineObject()
    extension = ".spv" if reflection.encoding == rd.ShaderEncoding.SPIRV else ".bin"
    binary_path = folder / (shader_name + extension)
    if not binary_path.exists():
        binary_path.write_bytes(bytes(reflection.rawBytes))
        disassembly = controller.DisassembleShader(pipeline, reflection, "")
        (folder / (shader_name + ".asm.txt")).write_text(disassembly, encoding="utf-8")
        signature = lambda values: [{"name": value.varName, "semantic": value.semanticIdxName,
            "register": value.regIndex, "components": value.compCount,
            "type": str(value.varType), "system": str(value.systemValue)} for value in values]
        write_json(folder / (shader_name + ".json"), {"resource": str(shader), "stage": str(stage),
            "encoding": str(reflection.encoding), "entry": reflection.entryPoint,
            "inputSignature": signature(reflection.inputSignature),
            "outputSignature": signature(reflection.outputSignature),
            "constantBlocks": [{"name": value.name, "binding": value.fixedBindNumber,
                                "set": value.fixedBindSetOrSpace, "byteSize": value.byteSize,
                                "bufferBacked": value.bufferBacked} for value in reflection.constantBlocks]})
    return binary_path.relative_to(output).as_posix()


def probe(controller, rd, capture_path, output, events):
    for event in events:
        print("Exporting diagnostic data for EID {}".format(event), flush=True)
        controller.SetFrameEvent(event, True)
        state = controller.GetPipelineState()
        folder = output / "Probe" / ("EID_{}".format(event))
        folder.mkdir(parents=True, exist_ok=True)
        report = pipeline_info(controller, rd)
        for stage in (rd.ShaderStage.Vertex, rd.ShaderStage.Pixel):
            save_shader(controller, rd, state, stage, output)
            for binding in state.GetConstantBlocks(stage, True):
                descriptor = binding.descriptor
                index = binding.access.index
                name = "{}_cb{}".format(str(stage).split(".")[-1].lower(), index)
                raw = controller.GetBufferData(descriptor.resource, descriptor.byteOffset, descriptor.byteSize)
                (folder / (name + ".bin")).write_bytes(bytes(raw))
                variables = controller.GetCBufferVariableContents(state.GetGraphicsPipelineObject(),
                    state.GetShader(stage), stage, state.GetShaderEntryPoint(stage), index,
                    descriptor.resource, descriptor.byteOffset, descriptor.byteSize)
                write_json(folder / (name + ".json"), [variable_info(value) for value in variables])
        mesh = controller.GetPostVSData(0, 0, rd.MeshDataStage.VSOut)
        report["postVS"] = {key: str(getattr(mesh, key)) for key in (
            "vertexResourceId", "indexResourceId", "topology", "status")}
        for key in ("vertexByteStride", "vertexByteOffset", "vertexByteSize", "indexByteStride",
                    "indexByteOffset", "indexByteSize", "numIndices", "baseVertex", "unproject", "nearPlane", "farPlane", "flipY"):
            report["postVS"][key] = getattr(mesh, key)
        if mesh.vertexResourceId != rd.ResourceId.Null():
            raw = bytes(controller.GetBufferData(mesh.vertexResourceId, mesh.vertexByteOffset, mesh.vertexByteSize))
            (folder / "postvs_vertices.bin").write_bytes(raw)
            report["postVS"]["samples"] = [list(struct.unpack_from("<{}f".format(mesh.vertexByteStride // 4), raw, offset))
                for offset in range(0, min(len(raw), mesh.vertexByteStride * 5), mesh.vertexByteStride)]
        if mesh.indexResourceId != rd.ResourceId.Null():
            raw = bytes(controller.GetBufferData(mesh.indexResourceId, mesh.indexByteOffset, mesh.numIndices * mesh.indexByteStride))
            (folder / "postvs_indices.bin").write_bytes(raw)
        write_json(folder / "pipeline.json", report)


def verify_capture(controller, rd, capture_path, output):
    actions = list(walk_actions(controller.GetRootActions(), controller.GetStructuredFile()))
    presents = [action for action, parents, name in actions if action.flags & rd.ActionFlags.Present]
    if not presents:
        raise ValueError("Capture contains no presentation event")
    action = presents[-1]
    controller.SetFrameEvent(action.eventId, True)
    settings = rd.TextureSave()
    settings.resourceId = action.copyDestination
    settings.destType = rd.FileType.PNG
    settings.mip = 0
    settings.slice.sliceIndex = 0
    image_path = output / (capture_path.stem + ".replayed.png")
    result = controller.SaveTexture(settings, str(image_path))
    if not result.OK():
        raise ValueError("Replay image export failed: " + str(result))
    texture = next(value for value in controller.GetTextures() if value.resourceId == action.copyDestination)
    report = {"capture": str(capture_path), "sha256": sha256(capture_path),
              "replaySucceeded": True, "frame": controller.GetFrameInfo().frameNumber,
              "api": str(controller.GetAPIProperties().pipelineType), "finalEvent": action.eventId,
              "presentedImage": str(action.copyDestination), "width": texture.width, "height": texture.height,
              "image": image_path.name,
              "drawCalls": sum(bool(value.flags & rd.ActionFlags.Drawcall) for value, parents, name in actions),
              "dispatches": sum(bool(value.flags & rd.ActionFlags.Dispatch) for value, parents, name in actions)}
    write_json(output / (capture_path.stem + ".verification.json"), report)
    print(json.dumps(report), flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("inspect", "probe", "export", "verify", "buffers"))
    parser.add_argument("capture", type=Path)
    parser.add_argument("--tool-root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--events", help="Comma-separated draw event IDs for probe")
    parser.add_argument("--selection", type=Path, help="Hash-bound draw selection JSON for export")
    args = parser.parse_args()
    capture_path = args.capture.resolve()
    root = args.tool_root.resolve()
    output = work_directory(args.output)
    if not capture_path.is_file():
        parser.error("Capture not found: " + str(capture_path))
    if not (root / "pymodules" / "renderdoc.pyd").is_file():
        parser.error("RenderDoc Python binding not found under " + str(root))
    output.mkdir(parents=True, exist_ok=True)
    profile = output / ".replay-profile"
    profile.mkdir(exist_ok=True)
    os.environ["RENDERDOC_CONFIG_DIR"] = str(profile)
    os.environ["PYTHONIOENCODING"] = "utf-8"
    ctypes.windll.kernel32.SetDllDirectoryW(str(root))
    sys.path.insert(0, str(root / "pymodules"))
    import renderdoc as rd
    environment = rd.GlobalEnvironment()
    environment.enumerateGPUs = False
    rd.InitialiseReplay(environment, [])
    capture = rd.OpenCaptureFile()
    controller = None
    try:
        result = capture.OpenFile(str(capture_path), "", None)
        if not result.OK():
            raise RuntimeError("Cannot open capture: " + str(result))
        result, controller = capture.OpenCapture(rd.ReplayOptions(), None)
        if not result.OK():
            raise RuntimeError("Cannot create replay device: " + str(result))
        if args.command == "inspect":
            inventory(controller, rd, capture_path, output)
        elif args.command == "verify":
            verify_capture(controller, rd, capture_path, output)
        elif args.command == "probe":
            if not args.events:
                parser.error("--events is required for probe")
            probe(controller, rd, capture_path, output, [int(value) for value in args.events.split(",")])
        elif args.command == "buffers":
            from ExportResources import complete_buffer_dependencies
            complete_buffer_dependencies(controller, rd, capture_path, output)
        else:
            if args.selection is None:
                parser.error("--selection is required for export")
            from ExportResources import export_resources
            export_resources(controller, rd, capture_path, output, args.selection.resolve())
    finally:
        if controller is not None:
            controller.Shutdown()
        capture.Shutdown()
        rd.ShutdownReplay()


if __name__ == "__main__":
    main()
