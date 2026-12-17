"""Validate an offline export and write a local HTML/CSV resource catalog (Python 3.12+)."""
import argparse
import csv
import hashlib
import html
import json
from pathlib import Path
import struct

from ConversionFiles import work_directory


def load_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def dump_json(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2), encoding="utf-8")


def digest(path):
    checksum = hashlib.sha256()
    with path.open("rb") as stream:
        for data in iter(lambda: stream.read(1024 * 1024), b""):
            checksum.update(data)
    return checksum.hexdigest()


def checked_path(root, relative):
    path = (root / relative).resolve()
    if not path.is_relative_to(root) or not path.is_file():
        raise ValueError("Missing or external export file: " + str(relative))
    return path


def verify_geometry(root, manifest):
    import numpy as np
    reports = []
    for choice in manifest["selection"]["draws"]:
        folder = root / "Meshes" / ("EID_{}".format(choice["event"]))
        bundle = load_json(folder / "bundle.json")["mesh"]
        attributes = {}
        for attribute in bundle["attributes"]:
            canonical = attribute["canonical"]
            path = checked_path(root, canonical["path"])
            if digest(path) != canonical["sha256"]:
                raise ValueError("Canonical attribute changed: " + str(path))
            values = np.fromfile(path, dtype="<f4").reshape(canonical["count"], canonical["components"])
            if not np.all(np.isfinite(values)):
                raise ValueError("Non-finite mesh attribute")
            attributes[attribute["semantic"]] = values
        canonical = bundle["indices"]["canonical"]
        path = checked_path(root, canonical["path"])
        if digest(path) != canonical["sha256"]:
            raise ValueError("Canonical indices changed")
        indices = np.fromfile(path, dtype="<u4")
        if len(indices) % 3 or indices.max() >= bundle["vertexCount"]:
            raise ValueError("Invalid triangle indices")
        normals = attributes["NORMAL"]
        normal_error = float(np.max(np.abs(np.linalg.norm(normals, axis=1) - 1)))
        report = {"event": choice["event"], "vertices": bundle["vertexCount"],
                  "triangles": len(indices) // 3, "normalLengthMaxError": normal_error}
        proof = manifest["selection"].get("projectionValidation")
        if proof:
            bindings = load_json(root / "Bindings" / folder.name / "bindings.json")
            constants = bindings["constants"][proof["stage"]]
            matrix_file = next(value["decodedPath"] for value in constants
                               if value["reflectionIndex"] == proof["matrixConstantIndex"])
            frame_file = next(value["decodedPath"] for value in constants
                              if value["reflectionIndex"] == proof["jitterConstantIndex"])
            matrix = np.array(next(value["value"] for value in load_json(root / matrix_file)
                                   if value["name"] == proof["matrixVariable"])).reshape(4, 4)
            jitter = np.array(next(value["value"] for value in load_json(root / frame_file)
                                   if value["name"] == proof["jitterVariable"]))[2:4] * [2, -2]
            raw = np.fromfile(folder / "postvs_vertices.bin", dtype="<f4").reshape(-1, bundle["postVSStride"] // 4)
            raw = raw[np.array(bundle["sourceVertexIndices"])]
            layout = bundle["postVSLayout"]
            position_offset = next(value["offset"] for value in layout
                                   if value["name"] == choice["attributes"]["POSITION"]) // 4
            clip_offset = next(value["offset"] for value in layout if value["name"] == proof["clipVarying"]) // 4
            position = raw[:, position_offset:position_offset + 3]
            clip = np.c_[position, np.ones(len(position))] @ matrix
            clip[:, :2] -= clip[:, 3, None] * jitter
            if proof["flipClipY"]:
                clip[:, 1] *= -1
            error = float(np.max(np.abs(clip - raw[:, clip_offset:clip_offset + 4])))
            report["projectionMaxAbsoluteError"] = error
            if not np.isfinite(error) or error > proof["tolerance"]:
                raise ValueError("Selected world-position varying failed projection validation at EID " + str(choice["event"]))
        reports.append(report)
    return reports


def make_contact_sheet(root, textures):
    from PIL import Image, ImageDraw, ImageFont
    columns, cell_width, cell_height = 6, 190, 212
    sheet = Image.new("RGB", (columns * cell_width, ((len(textures) + columns - 1) // columns) * cell_height), "#16191f")
    draw = ImageDraw.Draw(sheet)
    font = ImageFont.load_default(size=14)
    for index, texture in enumerate(textures):
        x, y = index % columns * cell_width, index // columns * cell_height
        preview = checked_path(root, texture["preview"])
        if preview.suffix.lower() == ".png":
            with Image.open(preview) as source:
                image = source.convert("RGBA")
                image.thumbnail((176, 168))
                backdrop = Image.new("RGBA", image.size, "#373c45")
                backdrop.alpha_composite(image)
                sheet.paste(backdrop.convert("RGB"), (x + (cell_width - image.width) // 2, y + 4))
        draw.text((x + 7, y + 176), texture["resource"].replace("ResourceId::", "ID "), fill="#e7edf5", font=font)
        draw.text((x + 7, y + 194), "{}x{}  {}".format(texture["width"], texture["height"], texture["format"]["name"]),
                  fill="#a6b0bf", font=font)
    target = root / "Reference" / "TextureContactSheet.jpg"
    sheet.save(target, quality=90)


def catalog(root):
    root = work_directory(root)
    manifest = load_json(root / "manifest.json")
    if manifest.get("status") != "complete":
        raise ValueError("Export has not completed")
    mesh_receipt = load_json(root / "MeshPackage.json")
    textures = sorted(manifest["textures"], key=lambda value: (value["dds"].split("/")[1], int(value["resource"].split("::")[-1])))
    shader_files = sorted((root / "Shaders").glob("*.spv"))
    for path in shader_files:
        if struct.unpack("<I", path.read_bytes()[:4])[0] != 0x07230203:
            raise ValueError("Invalid SPIR-V module: " + str(path))
    for texture in textures:
        path = checked_path(root, texture["dds"])
        header = path.read_bytes()[:148]
        if header[:4] != b"DDS " or struct.unpack_from("<II", header, 12) != (texture["height"], texture["width"]):
            raise ValueError("Invalid DDS dimensions: " + str(path))
        checked_path(root, texture["preview"])
        if not texture["ddsFirstMipByteExact"]:
            raw = checked_path(root, texture["sourceMip0Raw"])
            if digest(raw) != texture["sourceMip0Sha256"]:
                raise ValueError("Original texture fallback changed")
    geometry = verify_geometry(root, manifest)
    buffer_paths = set()
    texture_ids = {value["resource"] for value in manifest["textures"]}
    for draw in manifest["draws"]:
        bindings = load_json(checked_path(root, draw["bindings"]))
        dependencies = bindings.get("bufferDependencies", [])
        for stage, state in bindings["pipeline"]["stages"].items():
            for kind in ("readOnly", "readWrite"):
                for resource in state[kind]:
                    identity = resource["resource"]
                    if identity == "ResourceId::0" or identity in texture_ids:
                        continue
                    if not any(value["stage"] == stage and value["kind"] == kind
                               and value["reflectionIndex"] == resource["reflectionIndex"]
                               and value["arrayElement"] == resource["arrayElement"] for value in dependencies):
                        raise ValueError("Missing shader resource evidence at EID {}: {}".format(draw["event"], identity))
        for dependency in dependencies:
            path = checked_path(root, dependency["path"])
            if path not in buffer_paths:
                if digest(path) != dependency["sha256"] or path.stat().st_size != dependency["readByteSize"]:
                    raise ValueError("Shader buffer snapshot changed: " + str(path))
                buffer_paths.add(path)
    report = {"schemaVersion": 1, "meshCount": mesh_receipt["meshCount"],
              "vertices": mesh_receipt["vertices"], "triangles": mesh_receipt["triangles"],
              "textureCount": len(textures), "shaderCount": len(shader_files),
              "drawCount": len(manifest["draws"]), "bufferSnapshotCount": len(buffer_paths),
              "ddsMip0ByteExactCount": sum(value["ddsFirstMipByteExact"] for value in textures),
              "rawTextureFallbackCount": sum(not value["ddsFirstMipByteExact"] for value in textures),
              "geometry": geometry, "status": "passed"}
    dump_json(root / "ExportVerification.json", report)
    with (root / "Textures.csv").open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(("ResourceId", "Group", "Width", "Height", "Format", "SRGB", "Mips", "DDS", "Preview", "Events"))
        for texture in textures:
            writer.writerow((texture["resource"], texture["dds"].split("/")[1], texture["width"], texture["height"],
                texture["format"]["name"], texture["format"]["srgb"], texture["mips"], texture["dds"], texture["preview"],
                ";".join(str(value) for value in sorted(set(use["event"] for use in texture["uses"])))))
    with (root / "Bindings.csv").open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(("Event", "Stage", "Kind", "Set", "Binding", "ArrayElement", "Name", "ResourceId", "Offset", "Size"))
        for draw in manifest["draws"]:
            binding = load_json(checked_path(root, draw["bindings"]))
            for stage, state in binding["pipeline"]["stages"].items():
                for kind in ("readOnly", "readWrite", "constants"):
                    for value in state[kind]:
                        writer.writerow((draw["event"], stage, kind, value.get("set"), value.get("binding"),
                            value["arrayElement"], value.get("name"), value["resource"], value["byteOffset"], value["byteSize"]))
    make_contact_sheet(root, textures)
    cards = []
    for texture in textures:
        preview = html.escape(texture["preview"], quote=True)
        image = '<img loading="lazy" src="{}">'.format(preview) if preview.endswith(".png") else '<div class="hdr">HDR / EXR</div>'
        cards.append('<article>{}<b>{}</b><small>{} × {} · {} · {} mip</small><a href="{}">DDS 原始数据</a> · <a href="{}">查看预览</a></article>'.format(
            image, html.escape(texture["resource"]), texture["width"], texture["height"], html.escape(texture["format"]["name"]),
            texture["mips"], html.escape(texture["dds"], quote=True), preview))
    rows = ''.join('<tr><td>{}</td><td>{:,}</td><td>{:,}</td><td><a href="Meshes/EID_{}/asset.gltf">glTF</a> · '
                   '<a href="Bindings/EID_{}/bindings.json">绑定记录</a></td></tr>'.format(
        value["event"], value["vertexCount"], value["triangleCount"], value["event"], value["event"]) for value in mesh_receipt["meshes"])
    page = '''<!doctype html><html lang="zh-CN"><meta charset="utf-8"><title>角色截帧资源</title>
<style>body{margin:0;background:#14171c;color:#e4eaf3;font:15px/1.6 "Segoe UI","Microsoft YaHei",sans-serif}main{max-width:1320px;margin:40px auto;padding:0 24px}h1{font-size:30px;margin-bottom:8px}h2{margin-top:40px}p,small{color:#aeb8c7}a{color:#78bcf5}nav a{display:inline-block;margin:8px 12px 8px 0;padding:8px 14px;background:#263447;border-radius:6px}figure{margin:20px 0}figure img{max-width:100%;max-height:480px;border-radius:8px}table{width:100%;border-collapse:collapse}td,th{text-align:left;padding:9px;border-bottom:1px solid #303740}.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(180px,1fr));gap:12px}article{background:#20252d;border:1px solid #333b48;padding:10px;border-radius:7px;overflow:hidden}article img,.hdr{width:100%;height:155px;object-fit:contain;background:#313740}article b,article small{display:block;margin-top:7px}article a{font-size:12px}.hdr{display:grid;place-items:center;color:#a5b4ca}</style>
<main><h1>ASSET_NAME · 截帧资源</h1><p>Frame FRAME · MESH_COUNT 个网格部分 · VERTEX_COUNT 个顶点 · TRIANGLE_COUNT 个三角形 · TEXTURE_COUNT 张纹理 · SHADER_COUNT 个 Shader 编译模块</p>
<nav><a href="Meshes/Character.glb">完整角色 GLB</a><a href="Meshes/Character.gltf">完整角色 glTF</a><a href="Textures.csv">贴图清单</a><a href="Bindings.csv">绑定清单</a><a href="README.md">目录说明</a><a href="ExportVerification.json">校验结果</a></nav>
<p>这是当前帧的静态姿势。原始骨骼层级、骨骼名称和动画没有从截帧中恢复。glTF 使用基础颜色预览；原游戏的卡通 Shader 及其资源绑定单独保存在 Shaders 和 Bindings 中。</p>
<figure><img src="REFERENCE_IMAGE"><figcaption>原始 GPU 回放参考图</figcaption></figure>
<h2>角色网格</h2><table><tr><th>绘制事件</th><th>顶点</th><th>三角形</th><th>资源</th></tr>MESH_ROWS</table>
<h2>纹理</h2><p>DDS 保存完整 mip 与切片；PNG/EXR 是 mip 0、slice 0 的查看副本。Frame 目录是这一帧的阴影、深度等依赖。</p><div class="grid">TEXTURE_CARDS</div></main></html>'''
    reference = next((value for value in (root / "Reference").glob("*.replayed.png")), None)
    replacements = {"ASSET_NAME": html.escape(manifest["selection"].get("displayName", manifest["assetName"])),
        "FRAME": str(manifest["frame"]), "MESH_COUNT": str(report["meshCount"]),
        "VERTEX_COUNT": format(report["vertices"], ","), "TRIANGLE_COUNT": format(report["triangles"], ","),
        "TEXTURE_COUNT": str(report["textureCount"]), "SHADER_COUNT": str(report["shaderCount"]),
        "REFERENCE_IMAGE": reference.relative_to(root).as_posix() if reference else "", "MESH_ROWS": rows,
        "TEXTURE_CARDS": ''.join(cards)}
    for key, value in replacements.items():
        page = page.replace(key, value)
    (root / "index.html").write_text(page, encoding="utf-8")
    managed = []
    for path in sorted(root.rglob("*")):
        relative = path.relative_to(root)
        if path.is_file() and relative.parts[0] not in ("Analysis", ".replay-profile") and path.name != "Files.sha256.json":
            managed.append({"path": relative.as_posix(), "size": path.stat().st_size, "sha256": digest(path)})
    dump_json(root / "Files.sha256.json", managed)
    print(json.dumps({key: report[key] for key in ("status", "meshCount", "textureCount", "shaderCount", "ddsMip0ByteExactCount")}))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path)
    catalog(parser.parse_args().export.resolve())
