"""Capture extraction adapter; semantic choices belong to a hash-bound selection file."""
import math
from pathlib import Path
import shutil
import struct

from CaptureResources import (buffer_binding, describe_bindings, format_info, pipeline_info,
                              resource_id, save_shader, sha256, variable_info, walk_actions, write_json)


def checked_buffer(controller, resource, offset, length):
    data = bytes(controller.GetBufferData(resource, offset, length))
    if len(data) != length:
        raise ValueError("Short GPU buffer read: {} at {} (wanted {}, got {})".format(
            resource, offset, length, len(data)))
    return data


def canonical_file(output, folder, name, data, count, components, encoding):
    path = folder / (name + ".bin")
    path.write_bytes(data)
    return {"status": "available", "encoding": encoding, "count": count,
            "components": components, "path": path.relative_to(output).as_posix(), "sha256": sha256(path)}


def postvs_layout(state, reflection, rd):
    # Same alignment rules as RenderDoc util/test/rdtest/analyse.py::get_postvs_attrs.
    signature = [value for value in reflection.outputSignature
                 if value.stream == 0 and value.systemValue != rd.ShaderBuiltin.OutputIndices]
    signature.sort(key=lambda value: 0 if value.systemValue == rd.ShaderBuiltin.Position else 1)
    aligned = state.HasAlignedPostVSData(rd.MeshDataStage.VSOut)
    offset = 0
    result = []
    for value in signature:
        width = max(4, rd.VarTypeByteSize(value.varType))
        alignment = width * (4 if value.compCount > 2 else value.compCount)
        if aligned:
            offset = (offset + alignment - 1) // alignment * alignment
        result.append({"name": value.varName or value.semanticIdxName, "offset": offset,
                       "components": value.compCount, "componentBytes": width,
                       "type": str(value.varType), "system": str(value.systemValue)})
        offset += width * value.compCount
    return result


def save_inputs(controller, rd, state, action, folder):
    index_binding = state.GetIBuffer()
    if action.flags & rd.ActionFlags.Indexed:
        count = action.numIndices
        width = index_binding.byteStride
        if width not in (1, 2, 4):
            raise ValueError("Unsupported index width " + str(width))
        offset = index_binding.byteOffset + action.indexOffset * width
        data = checked_buffer(controller, index_binding.resourceId, offset, count * width)
        (folder / "input_indices.bin").write_bytes(data)
        code = {1: "B", 2: "H", 4: "I"}[width]
        indices = struct.unpack("<{}{}".format(count, code), data)
        first, last = min(indices) + action.baseVertex, max(indices) + action.baseVertex
    else:
        first, last = action.vertexOffset, action.vertexOffset + action.numIndices - 1
        offset = None
    if first < 0:
        raise ValueError("Negative effective vertex index")
    report = {"indexBinding": buffer_binding(index_binding), "indexReadOffset": offset,
              "baseVertex": action.baseVertex, "indexOffset": action.indexOffset,
              "firstVertex": first, "lastVertex": last, "streams": []}
    attributes = state.GetVertexInputs()
    buffers = state.GetVBuffers()
    for slot in sorted(set(value.vertexBuffer for value in attributes if value.used)):
        binding = buffers[slot]
        stream_attributes = [value for value in attributes if value.used and value.vertexBuffer == slot]
        if binding.resourceId == rd.ResourceId.Null():
            continue
        end_attribute = max(value.byteOffset + value.format.ElementSize() for value in stream_attributes)
        # Constant-rate streams have a zero stride; they occupy one element.
        read_offset = binding.byteOffset + first * binding.byteStride
        read_size = (last - first) * binding.byteStride + end_attribute
        data = checked_buffer(controller, binding.resourceId, read_offset, read_size)
        filename = "input_slot_{}.bin".format(slot)
        (folder / filename).write_bytes(data)
        report["streams"].append({"slot": slot, "binding": buffer_binding(binding),
                                  "readByteOffset": read_offset, "readByteSize": read_size,
                                  "path": filename})
    return report


def save_constants(controller, rd, state, stage, output, folder):
    result = []
    pipeline = state.GetGraphicsPipelineObject()
    for binding in state.GetConstantBlocks(stage, True):
        descriptor = binding.descriptor
        index = binding.access.index
        name = "{}_cb{}".format(str(stage).split(".")[-1].lower(), index)
        entry = describe_bindings([binding], state.GetShaderReflection(stage).constantBlocks)[0]
        if descriptor.resource != rd.ResourceId.Null() and descriptor.byteSize:
            path = folder / (name + ".bin")
            path.write_bytes(checked_buffer(controller, descriptor.resource, descriptor.byteOffset, descriptor.byteSize))
            entry["rawPath"] = path.relative_to(output).as_posix()
        variables = controller.GetCBufferVariableContents(pipeline, state.GetShader(stage), stage,
            state.GetShaderEntryPoint(stage), index, descriptor.resource, descriptor.byteOffset, descriptor.byteSize)
        path = folder / (name + ".json")
        write_json(path, [variable_info(value) for value in variables])
        entry["decodedPath"] = path.relative_to(output).as_posix()
        result.append(entry)
    return result


def save_buffer_dependencies(controller, rd, state, output):
    """Keep storage/structured inputs, deduplicating identical snapshots by content."""
    descriptions = {str(value.resourceId): value for value in controller.GetBuffers()}
    folder = output / "Buffers"
    folder.mkdir(exist_ok=True)
    snapshots = {}
    result = []
    import hashlib
    for stage in (rd.ShaderStage.Vertex, rd.ShaderStage.Pixel):
        for kind, bindings in (("readOnly", state.GetReadOnlyResources(stage, True)),
                               ("readWrite", state.GetReadWriteResources(stage, True))):
            for binding in bindings:
                descriptor = binding.descriptor
                identity = str(descriptor.resource)
                if identity not in descriptions:
                    continue
                offset = descriptor.byteOffset
                available = descriptions[identity].length - offset
                length = min(descriptor.byteSize, available) if descriptor.byteSize else available
                if length <= 0:
                    raise ValueError("Empty shader buffer binding: " + identity)
                key = (identity, offset, length)
                if key not in snapshots:
                    data = checked_buffer(controller, descriptor.resource, offset, length)
                    checksum = hashlib.sha256(data).hexdigest()
                    path = folder / ("buffer_{}_{}.bin".format(identity.split("::")[-1], checksum[:16]))
                    if not path.exists():
                        path.write_bytes(data)
                    snapshots[key] = {"resource": identity, "readByteOffset": offset, "readByteSize": length,
                                      "path": path.relative_to(output).as_posix(), "sha256": checksum}
                entry = dict(snapshots[key])
                entry.update({"stage": str(stage), "kind": kind, "reflectionIndex": binding.access.index,
                              "arrayElement": binding.access.arrayElement})
                result.append(entry)
    return result


def save_posed_mesh(controller, rd, state, action, choice, output, folder):
    if action.numInstances != 1:
        raise ValueError("Choose an explicit instance before exporting an instanced mesh")
    mesh = controller.GetPostVSData(0, 0, rd.MeshDataStage.VSOut)
    if mesh.status or mesh.vertexResourceId == rd.ResourceId.Null():
        raise ValueError("Post-VS data unavailable: " + mesh.status)
    if mesh.indexResourceId == rd.ResourceId.Null():
        indices = list(range(mesh.numIndices))
    else:
        width = mesh.indexByteStride
        raw = checked_buffer(controller, mesh.indexResourceId, mesh.indexByteOffset, mesh.numIndices * width)
        (folder / "postvs_indices.bin").write_bytes(raw)
        indices = [value + mesh.baseVertex for value in struct.unpack(
            "<{}{}".format(mesh.numIndices, {1: "B", 2: "H", 4: "I"}[width]), raw)]
    if not indices or min(indices) < 0:
        raise ValueError("Post-VS indices are empty or negative")
    original_vertices = sorted(set(indices))
    remap = {original: compact for compact, original in enumerate(original_vertices)}
    index_data = struct.pack("<{}I".format(len(indices)), *[remap[value] for value in indices])
    raw = checked_buffer(controller, mesh.vertexResourceId, mesh.vertexByteOffset,
                         (max(original_vertices) + 1) * mesh.vertexByteStride)
    (folder / "postvs_vertices.bin").write_bytes(raw)
    layout = postvs_layout(state, state.GetShaderReflection(rd.ShaderStage.Vertex), rd)
    attributes = []
    bounds = {}
    for semantic, source_name in choice["attributes"].items():
        source = next((value for value in layout if value["name"] == source_name), None)
        if source is None:
            raise ValueError("Shader does not output " + source_name)
        if source["type"] != "VarType.Float" or source["componentBytes"] != 4:
            raise ValueError("Selected varying is not float32: " + source_name)
        components = source["components"]
        values = [struct.unpack_from("<{}f".format(components), raw,
                  vertex * mesh.vertexByteStride + source["offset"]) for vertex in original_vertices]
        if semantic == "POSITION" and "positionFromClip" in choice:
            matrix = choice["positionFromClip"]
            if components != 4 or len(matrix) != 4 or any(len(row) != 4 for row in matrix):
                raise ValueError("Clip reconstruction requires float4 positions and a 4x4 matrix")
            positions = []
            for value in values:
                world = [sum(row[column] * value[column] for column in range(4)) for row in matrix]
                if abs(world[3]) < 1e-12:
                    raise ValueError("Clip reconstruction produced a point at infinity")
                positions.append(tuple(component / world[3] for component in world[:3]))
            values, components = positions, 3
        if any(not math.isfinite(component) for value in values for component in value):
            raise ValueError("Non-finite varying in " + source_name)
        data = b"".join(struct.pack("<{}f".format(components), *value) for value in values)
        canonical = canonical_file(output, folder, semantic, data, len(values), components, "float32le")
        attributes.append({"name": source_name, "semantic": semantic, "used": True,
                           "perInstance": False, "canonical": canonical,
                           "source": "post-vs-clip-unprojection" if semantic == "POSITION" and "positionFromClip" in choice else "post-vs-varying"})
        bounds[semantic] = {"min": [min(value[index] for value in values) for index in range(components)],
                            "max": [max(value[index] for value in values) for index in range(components)]}
    result = {"source": "post-vs-varyings", "topology": str(mesh.topology).split(".")[-1],
              "indexed": True, "attributes": attributes, "vertexCount": len(original_vertices),
              "triangleCount": len(indices) // 3,
              "indices": {"canonical": canonical_file(output, folder, "indices", index_data,
                          len(indices), 1, "uint32le")}, "postVSLayout": layout,
              "postVSStride": mesh.vertexByteStride, "bounds": bounds,
              "sourceVertexIndices": original_vertices}
    return result


def save_texture(controller, rd, texture, event, output, category):
    is_frame_resource = bool(texture.creationFlags & (
        rd.TextureCategory.ColorTarget | rd.TextureCategory.DepthTarget |
        rd.TextureCategory.ShaderReadWrite | rd.TextureCategory.SwapBuffer))
    if is_frame_resource:
        category = "Frame"
    folder = output / "Textures" / category
    folder.mkdir(parents=True, exist_ok=True)
    stem = "texture_" + str(texture.resourceId).split("::")[-1]
    settings = rd.TextureSave()
    settings.resourceId = texture.resourceId
    settings.destType = rd.FileType.DDS
    settings.mip = -1
    settings.slice.sliceIndex = -1
    dds_path = folder / (stem + ".dds")
    result = controller.SaveTexture(settings, str(dds_path))
    if not result.OK():
        raise ValueError("DDS export failed for {}: {}".format(texture.resourceId, result))
    settings.mip = 0
    settings.slice.sliceIndex = 0
    # DDS retains exact depth/HDR data. Large frame attachments only need an LDR
    # viewing copy; an additional full-size float EXR would duplicate that data.
    is_hdr = not is_frame_resource and texture.format.compType != rd.CompType.Depth and (
        texture.format.compType == rd.CompType.Float or texture.format.type == rd.ResourceFormatType.BC6)
    extension = ".exr" if is_hdr else ".png"
    settings.destType = rd.FileType.EXR if is_hdr else rd.FileType.PNG
    preview_path = folder / (stem + extension)
    result = controller.SaveTexture(settings, str(preview_path))
    if not result.OK():
        raise ValueError("Preview export failed for {}: {}".format(texture.resourceId, result))
    subresource = rd.Subresource()
    raw = bytes(controller.GetTextureData(texture.resourceId, subresource))
    dds = dds_path.read_bytes()
    header_size = 148 if dds[84:88] == b"DX10" else 128
    exact = dds[header_size:header_size + len(raw)] == raw
    entry = {"resource": str(texture.resourceId), "width": texture.width, "height": texture.height,
            "depth": texture.depth, "arraySize": texture.arraysize, "mips": texture.mips,
            "format": format_info(texture.format), "savedAtEvent": event,
            "frameResource": is_frame_resource, "ddsFirstMipByteExact": exact,
            "dds": dds_path.relative_to(output).as_posix(),
            "preview": preview_path.relative_to(output).as_posix(),
            "previewSubresource": {"mip": 0, "slice": 0}}
    import hashlib
    entry["sourceMip0Sha256"] = hashlib.sha256(raw).hexdigest()
    if not exact:
        raw_path = folder / (stem + ".mip0.bin")
        raw_path.write_bytes(raw)
        entry["sourceMip0Raw"] = raw_path.relative_to(output).as_posix()
    return entry


def export_resources(controller, rd, capture_path, output, selection_path):
    import json
    selection = json.loads(selection_path.read_text(encoding="utf-8-sig"))
    capture_hash = sha256(capture_path)
    if selection["captureSha256"].lower() != capture_hash:
        raise ValueError("Selection belongs to a different capture; refusing to mix frame data")
    draws = {choice["event"]: choice for choice in selection["draws"]}
    events = sorted(set(draws) | set(selection.get("supportEvents", [])))
    actions = {action.eventId: action for action, parents, name in walk_actions(
        controller.GetRootActions(), controller.GetStructuredFile())}
    missing = [event for event in events if event not in actions]
    if missing:
        raise ValueError("Unknown events: " + str(missing))
    textures = {str(value.resourceId): value for value in controller.GetTextures()}
    texture_sources = {}
    report = {"schemaVersion": 1, "status": "exporting", "assetName": selection["assetName"],
              "capture": str(capture_path), "captureSha256": capture_hash,
              "frame": controller.GetFrameInfo().frameNumber, "api": str(controller.GetAPIProperties().pipelineType),
              "selection": selection, "draws": [], "textures": [], "errors": [],
              "limitations": selection.get("limitations", [])}
    for number, event in enumerate(events):
        print("Exporting event {} ({}/{})".format(event, number + 1, len(events)), flush=True)
        controller.SetFrameEvent(event, True)
        state = controller.GetPipelineState()
        action = actions[event]
        if not action.flags & rd.ActionFlags.Drawcall:
            raise ValueError("Selected event is not a draw: " + str(event))
        folder = output / "Bindings" / ("EID_{}".format(event))
        folder.mkdir(parents=True, exist_ok=True)
        entry = {"event": event, "numIndices": action.numIndices, "numInstances": action.numInstances,
                 "role": "mesh" if event in draws else "support", "pipeline": pipeline_info(controller, rd),
                 "indexOffset": action.indexOffset, "baseVertex": action.baseVertex,
                 "vertexOffset": action.vertexOffset, "instanceOffset": action.instanceOffset,
                 "shaders": [], "constants": {}, "inputBuffers": save_inputs(controller, rd, state, action, folder)}
        vk = controller.GetVulkanPipelineState() if state.IsCaptureVK() else None
        if vk is not None:
            from CaptureResources import scalar_fields
            entry["rasterizer"] = scalar_fields(vk.rasterizer)
            entry["depthStencil"] = scalar_fields(vk.depthStencil)
            entry["colorBlend"] = [scalar_fields(value) for value in vk.colorBlend.blends]
            push_constants = bytes(vk.pushconsts)
            if push_constants:
                (folder / "push_constants.bin").write_bytes(push_constants)
                entry["pushConstants"] = (folder / "push_constants.bin").relative_to(output).as_posix()
        for stage in (rd.ShaderStage.Vertex, rd.ShaderStage.Pixel):
            if state.GetShaderReflection(stage) is None:
                continue
            entry["shaders"].append(save_shader(controller, rd, state, stage, output))
            entry["constants"][str(stage)] = save_constants(controller, rd, state, stage, output, folder)
            for binding in entry["pipeline"]["stages"][str(stage)]["readOnly"]:
                identity = binding["resource"]
                if identity not in textures:
                    continue
                use = {"event": event, "stage": str(stage), "name": binding.get("name"),
                       "set": binding.get("set"), "binding": binding.get("binding"),
                       "arrayElement": binding["arrayElement"], "viewFormat": binding["format"],
                       "firstMip": binding["firstMip"], "firstSlice": binding["firstSlice"]}
                if identity not in texture_sources:
                    category = "Character" if binding.get("set") == 1 else "Shared"
                    texture_sources[identity] = {"event": event, "category": category, "uses": []}
                elif binding.get("set") == 1:
                    texture_sources[identity]["category"] = "Character"
                texture_sources[identity]["uses"].append(use)
        entry["bufferDependencies"] = save_buffer_dependencies(controller, rd, state, output)
        if event in draws:
            choice = draws[event]
            mesh_folder = output / "Meshes" / ("EID_{}".format(event))
            mesh_folder.mkdir(parents=True, exist_ok=True)
            bundle = {"event": event, "name": choice["name"], "mesh": save_posed_mesh(
                controller, rd, state, action, choice, output, mesh_folder)}
            write_json(mesh_folder / "bundle.json", bundle)
            entry["meshBundle"] = (mesh_folder / "bundle.json").relative_to(output).as_posix()
        write_json(folder / "bindings.json", entry)
        report["draws"].append({"event": event, "role": entry["role"],
                                "bindings": (folder / "bindings.json").relative_to(output).as_posix(),
                                "meshBundle": entry.get("meshBundle")})
    ordered = sorted(texture_sources.items(), key=lambda pair: (pair[1]["event"], pair[0]))
    for number, (identity, source) in enumerate(ordered):
        print("Exporting texture {} ({}/{})".format(identity, number + 1, len(ordered)), flush=True)
        controller.SetFrameEvent(source["event"], True)
        entry = save_texture(controller, rd, textures[identity], source["event"], output, source["category"])
        entry["uses"] = source["uses"]
        report["textures"].append(entry)
        write_json(output / "manifest.json", report)
    references = output / "Reference"
    references.mkdir(exist_ok=True)
    for suffix in (".png", ".replayed.png", ".replay.json"):
        source = capture_path.with_suffix(suffix)
        if source.is_file():
            shutil.copy2(str(source), str(references / source.name))
    write_json(output / "selection.json", selection)
    report["status"] = "complete"
    write_json(output / "manifest.json", report)
    print("Export complete: {} mesh draws, {} supporting draws, {} textures".format(
        len(draws), len(events) - len(draws), len(report["textures"])), flush=True)


def complete_buffer_dependencies(controller, rd, capture_path, output):
    """Repair only buffer evidence without rewriting an existing mesh/texture package."""
    import json
    manifest_path = output / "manifest.json"
    report = json.loads(manifest_path.read_text(encoding="utf-8-sig"))
    if report["captureSha256"] != sha256(capture_path):
        raise ValueError("Existing package belongs to a different capture")
    actions = {action.eventId: action for action, parents, name in walk_actions(
        controller.GetRootActions(), controller.GetStructuredFile())}
    for draw in report["draws"]:
        event = draw["event"]
        print("Completing shader buffer dependencies at EID {}".format(event), flush=True)
        controller.SetFrameEvent(event, True)
        state = controller.GetPipelineState()
        path = output / draw["bindings"]
        entry = json.loads(path.read_text(encoding="utf-8"))
        action = actions[event]
        entry.update({"indexOffset": action.indexOffset, "baseVertex": action.baseVertex,
                      "vertexOffset": action.vertexOffset, "instanceOffset": action.instanceOffset})
        entry["bufferDependencies"] = save_buffer_dependencies(controller, rd, state, output)
        write_json(path, entry)
    report["bufferDependenciesComplete"] = True
    write_json(manifest_path, report)
