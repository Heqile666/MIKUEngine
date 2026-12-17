"""Build glTF/GLB from exported canonical data using the pinned Bread converter (Python 3.12+)."""
import argparse
import copy
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import struct
from urllib.parse import quote, unquote

from ConversionFiles import work_directory


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def write_json(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2), encoding="utf-8")


def file_hash(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load_converter(source_root):
    module_path = source_root / "replaylab/mcp_host/src/resource_export.py"
    if not module_path.is_file():
        raise ValueError("Pinned Bread resource converter not found: " + str(module_path))
    definition = importlib.util.spec_from_file_location("bread_resource_export", module_path)
    module = importlib.util.module_from_spec(definition)
    definition.loader.exec_module(module)
    return module.ResourceExportManager, module_path


def aligned_append(target, payload, fill=b"\x00"):
    target.extend(fill * ((-len(target)) % 4))
    offset = len(target)
    target.extend(payload)
    return offset


def write_glb(path, document, binary, base_folder):
    document = copy.deepcopy(document)
    binary = bytearray(binary)
    for image in document.get("images", []):
        source = (base_folder / unquote(image.pop("uri"))).resolve()
        payload = source.read_bytes()
        offset = aligned_append(binary, payload)
        image["bufferView"] = len(document["bufferViews"])
        image["mimeType"] = "image/png"
        document["bufferViews"].append({"buffer": 0, "byteOffset": offset, "byteLength": len(payload)})
    document["buffers"] = [{"byteLength": len(binary)}]
    encoded = bytearray(json.dumps(document, ensure_ascii=False, separators=(",", ":")).encode("utf-8"))
    encoded.extend(b" " * ((-len(encoded)) % 4))
    binary.extend(b"\x00" * ((-len(binary)) % 4))
    length = 12 + 8 + len(encoded) + 8 + len(binary)
    path.write_bytes(struct.pack("<III", 0x46546C67, 2, length)
                     + struct.pack("<I4s", len(encoded), b"JSON") + encoded
                     + struct.pack("<I4s", len(binary), b"BIN\x00") + binary)


def build_package(root, source_root):
    root = work_directory(root)
    manifest = read_json(root / "manifest.json")
    selection = manifest["selection"]
    converter_type, converter_path = load_converter(source_root)
    converter = converter_type(root / ".converter")
    meshes = root / "Meshes"
    combined = {"asset": {"version": "2.0", "generator": "MIKUEngine capture adapter / RenderDocBread"},
                "scene": 0, "scenes": [{"nodes": [0]}],
                "nodes": [{"name": selection["assetName"], "mesh": 0}],
                "meshes": [{"name": selection["assetName"], "primitives": []}],
                "bufferViews": [], "accessors": [], "materials": [], "images": [],
                "textures": [], "samplers": [{"magFilter": 9729, "minFilter": 9729,
                                               "wrapS": 10497, "wrapT": 10497}],
                "extras": {"captureSha256": manifest["captureSha256"], "frame": manifest["frame"],
                           "pose": "captured static pose", "limitations": manifest["limitations"]}}
    combined_binary = bytearray()
    receipts = []
    texture_map = {value["resource"]: value for value in manifest["textures"]}
    for choice in selection["draws"]:
        folder = meshes / ("EID_{}".format(choice["event"]))
        bundle_path = folder / "bundle.json"
        bundle = read_json(bundle_path)
        binding = read_json(root / "Bindings" / folder.name / "bindings.json")
        blend = binding["colorBlend"][0]["enabled"]
        spec = {"assetName": choice["name"], "coordinateSystem": selection["coordinateSystem"],
                "uvPolicy": selection["uvPolicy"], "attributeMappings": [],
                "material": {"name": choice["name"], "metallicFactor": 0, "roughnessFactor": 1,
                             "doubleSided": binding["rasterizer"]["cullMode"] == 0,
                             "alphaMode": "BLEND" if blend else "OPAQUE"}}
        # This adapter is the only consumer of Bread's private conversion entry point.
        # The source submodule and runtime are pinned together by SetupRenderDocBread.ps1.
        receipt = converter._write_gltf(folder, root, bundle, file_hash(bundle_path), spec)
        document = read_json(folder / "asset.gltf")
        document["images"], document["textures"] = [], []
        document["samplers"] = copy.deepcopy(combined["samplers"])
        if choice.get("baseColorResource"):
            base_color = texture_map[choice["baseColorResource"]]
            if base_color["frameResource"]:
                raise ValueError("Cannot use a rendered attachment as base color: " + choice["baseColorResource"])
            preview = root / base_color["preview"]
            if preview.suffix.lower() != ".png":
                raise ValueError("glTF base color preview must be an LDR PNG")
            document["images"] = [{"uri": quote(os.path.relpath(preview, folder).replace(os.sep, "/"), safe="/")}]
            document["textures"] = [{"source": 0, "sampler": 0}]
            document["materials"][0]["pbrMetallicRoughness"]["baseColorTexture"] = {"index": 0}
        document["materials"][0]["extras"] = {"captureEvent": choice["event"],
            "baseColorResource": choice.get("baseColorResource"), "previewOnly": True,
            "note": "glTF PBR preview approximates the custom captured toon shader"}
        write_json(folder / "asset.gltf", document)
        binary = (folder / "asset.bin").read_bytes()
        byte_base = aligned_append(combined_binary, binary)
        view_base = len(combined["bufferViews"])
        accessor_base = len(combined["accessors"])
        material_index = len(combined["materials"])
        for view in document["bufferViews"]:
            view = copy.deepcopy(view)
            view["byteOffset"] = view.get("byteOffset", 0) + byte_base
            combined["bufferViews"].append(view)
        for accessor in document["accessors"]:
            accessor = copy.deepcopy(accessor)
            accessor["bufferView"] += view_base
            combined["accessors"].append(accessor)
        material = copy.deepcopy(document["materials"][0])
        if choice.get("baseColorResource"):
            image_index = len(combined["images"])
            texture_index = len(combined["textures"])
            combined["images"].append({"uri": quote(os.path.relpath(preview, meshes).replace(os.sep, "/"), safe="/")})
            combined["textures"].append({"source": image_index, "sampler": 0})
            material["pbrMetallicRoughness"]["baseColorTexture"]["index"] = texture_index
        combined["materials"].append(material)
        primitive = copy.deepcopy(document["meshes"][0]["primitives"][0])
        primitive["attributes"] = {name: index + accessor_base for name, index in primitive["attributes"].items()}
        primitive["indices"] += accessor_base
        primitive["material"] = material_index
        primitive["extras"] = {"event": choice["event"], "name": choice["name"]}
        combined["meshes"][0]["primitives"].append(primitive)
        receipt.update({"event": choice["event"], "name": choice["name"],
                        "baseColorResource": choice.get("baseColorResource"),
                        "triangleCount": bundle["mesh"]["triangleCount"],
                        "bounds": bundle["mesh"]["bounds"]["POSITION"]})
        receipts.append(receipt)
    combined["buffers"] = [{"uri": "Character.bin", "byteLength": len(combined_binary)}]
    (meshes / "Character.bin").write_bytes(combined_binary)
    write_json(meshes / "Character.gltf", combined)
    write_glb(meshes / "Character.glb", combined, combined_binary, meshes)
    receipt = {"schemaVersion": 1, "converter": str(converter_path), "converterSha256": file_hash(converter_path),
               "meshes": receipts, "meshCount": len(receipts),
               "vertices": sum(value["vertexCount"] for value in receipts),
               "triangles": sum(value["triangleCount"] for value in receipts),
               "combinedGltf": "Meshes/Character.gltf", "combinedGlb": "Meshes/Character.glb"}
    write_json(root / "MeshPackage.json", receipt)
    print(json.dumps({key: receipt[key] for key in ("meshCount", "vertices", "triangles", "combinedGlb")}))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path)
    parser.add_argument("--bread-source", type=Path, required=True)
    args = parser.parse_args()
    build_package(args.export.resolve(), args.bread_source.resolve())


if __name__ == "__main__":
    main()
