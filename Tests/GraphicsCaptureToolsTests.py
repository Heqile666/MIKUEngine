"""Check archived project inputs and rebuild the map layers without replaying a capture."""
import hashlib
from pathlib import Path
import struct
import sys
from tempfile import TemporaryDirectory
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools" / "GraphicsCapture"))
from InstallCapturedMesh import install
from PrepareCharacterScene import build_map, read_json, write_json


class CaptureProjectTests(unittest.TestCase):
    project = ROOT / "Projects" / "HatsuneMiku"
    content = project / read_json(project / "HatsuneMiku.project")["contentDirectory"]
    recipes = project / "SourceAssets" / "Import" / "Laevatein"
    recipe = read_json(recipes / "ImportRecipe.json")
    record = read_json(recipes / "ImportRecord.json")

    def test_map_assembly(self):
        expected = read_json(self.content / self.recipe["mapFile"])
        # The mesh and camera transforms come from the raw export. Reuse these
        # inputs, then reconstruct the remaining actors from the checked-in recipe.
        base = expected["persistentLevel"]["actors"][:5]
        base[2] = {"name": "Soft fill"}
        result = build_map(base, self.recipe, self.project, self.record["sourceCaptureSha256"])
        self.assertEqual(result, expected)
        level = result["persistentLevel"]
        self.assertIn("camera", level["actors"][level["worldSettings"]["activeCamera"]]["components"])
        for actor in level["actors"]:
            mesh = actor["components"].get("staticMesh")
            if mesh:
                self.assertTrue((self.content / mesh["asset"]).is_file(), mesh["asset"])

    def test_reject_foreign_rig(self):
        with self.assertRaisesRegex(ValueError, "local lights"):
            build_map([], self.recipe, self.project, "different capture")
        with self.assertRaisesRegex(ValueError, "inside the project"):
            build_map([], dict(self.recipe, lightingRig="../Outside.json"), self.project,
                      self.record["sourceCaptureSha256"])

    def test_hair_depth_geometry(self):
        def draws(name):
            folder = self.content / "Characters" / name
            model = read_json(folder / (name + ".gltf"))
            binary = (folder / model["buffers"][0]["uri"]).read_bytes()

            def stream(index):
                accessor = model["accessors"][index]
                view = model["bufferViews"][accessor["bufferView"]]
                start = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
                size = {"VEC3": 12, "SCALAR": 4}[accessor["type"]]
                return binary[start:start + size * accessor["count"]]

            for index in model["scenes"][model["scene"]]["nodes"]:
                node = model["nodes"][index]
                for part in model["meshes"][node["mesh"]]["primitives"]:
                    state = model["materials"][part["material"]]["extras"]["mikuRenderState"]
                    yield part["extras"]["event"], (node["matrix"], stream(part["attributes"]["POSITION"]),
                                                   stream(part["indices"]), state["depthCompare"])

        hair = dict(draws("Laevatein"))[641]
        layers = dict(draws("LaevateinLayers"))
        recipe = read_json(self.recipes / "Characters" / "CharacterLayersPort.json")
        self.assertEqual(list(layers), recipe["includeEvents"])
        # Frame 6532 has exactly matching positions and topology within each pair.
        self.assertEqual(hashlib.sha256(hair[1]).hexdigest(),
                         "a659d616cb0308c5548367a6bc33cb9b6bc853e7ca8d9d60cdbb62e52a8b38e1")
        for base, layer in [(hair, layers[741]), (layers[688], layers[746])]:
            self.assertEqual(base[0], layer[0])
            self.assertTrue(base[1] == layer[1], "Coplanar positions must be bit-identical")
            self.assertTrue(base[2] == layer[2], "Triangle order must match")
            self.assertEqual((base[3], layer[3]), ("equal", "greater"))
        self.assertTrue(hair[1] != layers[688][1], "Preserve the expanded outline")

    def test_position_source_import(self):
        # A mirrored draw between two clip-space draws must retain its original
        # indices. Its post-VS stream has padding and a nontrivial vertex remap.
        recipe = read_json(self.recipes / "Characters" / "CharacterLayersPort.json")
        capture = self.record["sourceCaptureSha256"]
        with TemporaryDirectory() as folder:
            root = Path(folder).resolve()
            project = root / "test.project"
            write_json(project, {})
            write_json(root / recipe["positionSources"]["741"]["transform"], self.record)
            write_json(root / "recipe.json", dict(recipe, copyRenderState=False, includeEvents=[688, 741, 746]))
            choices = [{"event": event} for event in (688, 741, 746)]
            write_json(root / "manifest.json", {"captureSha256": capture, "selection": {"draws": choices}})
            write_json(root / "selection.json", {"draws": choices})
            parts, views, accessors, reports = [], [], [], []
            for i, choice in enumerate(choices):
                event = choice["event"]
                eid = f"EID_{event}"
                reports.append(root / (eid + ".json"))
                write_json(reports[-1], dict(choice, captureSha256=capture, customAttributes=[], shader="test", parameters={}))
                write_json(root / "Bindings" / eid / "bindings.json", {"rasterizer": {"cullMode": 2}})
                layout = {"name": "_output1", "type": "VarType.Float", "componentBytes": 4, "components": 3, "offset": 4}
                write_json(root / "Meshes" / eid / "bundle.json", {"mesh": {
                    "postVSLayout": [layout], "postVSStride": 16, "sourceVertexIndices": [2, 0, 1]}})
                (root / "Meshes" / eid / "postvs_vertices.bin").write_bytes(struct.pack("<12f", *range(12)))
                parts.append({"extras": choice, "attributes": {"POSITION": 2 * i}, "indices": 2 * i + 1, "material": i})
                for offset, size, kind, component in [(0, 36, "VEC3", 5126), (36, 6, "SCALAR", 5123)]:
                    accessors.append({"bufferView": len(views), "count": 3, "type": kind, "componentType": component})
                    views.append({"byteOffset": 44 * i + offset, "byteLength": size})
            write_json(root / "Meshes/Character.gltf", {"scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0}],
                       "meshes": [{"primitives": parts}], "materials": [{}, {}, {}], "buffers": [{}],
                       "accessors": accessors, "bufferViews": views})
            (root / "Meshes/Character.bin").write_bytes((bytes(36) + struct.pack("<3Hxx", 0, 1, 2)) * 3)
            install(root, project, root / "recipe.json", reports, self.recipes / "ClipToWorld.json")
            output = root / "Content" / recipe["assetDirectory"] / recipe["assetName"]
            model = read_json(output.with_suffix(".gltf"))
            binary = output.with_suffix(".bin").read_bytes()
            self.assertEqual(model["scenes"][0]["nodes"], [0, 1, 2])
            self.assertEqual(model["nodes"][1]["matrix"], [x for col in zip(*self.record["basis"]) for x in col])
            self.assertEqual(struct.unpack_from("<9f3H", binary, 44), (9, 10, 11, 1, 2, 3, 5, 6, 7, 0, 1, 2))
            self.assertEqual(model["accessors"][2]["min"], [1, 2, 3])
            self.assertEqual(model["accessors"][2]["max"], [9, 10, 11])
            for offset in (0, 88):
                self.assertEqual(struct.unpack_from("<9f3H", binary, offset), (0,) * 9 + (0, 2, 1))
            write_json(root / recipe["positionSources"]["741"]["transform"], dict(self.record, sourceCaptureSha256="other"))
            with self.assertRaisesRegex(ValueError, "another capture"):
                install(root, project, root / "recipe.json", reports, self.recipes / "ClipToWorld.json")

    def test_project_assets(self):
        archive = read_json(ROOT / "Captures" / "Endfield" / "20261207" / "manifest.json")
        files = archive["projectAssets"]
        paths = {item["path"] for item in files}
        self.assertEqual(len(paths), len(files))
        for item in files:
            with self.subTest(path=item["path"]):
                path = ROOT / item["path"]
                self.assertTrue(path.resolve().is_relative_to(self.content.resolve()))
                self.assertEqual(path.stat().st_size, item["bytes"])
                self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(), item["sha256"])
        for texture in self.record["textures"]:
            self.assertIn((self.content / texture["path"]).relative_to(ROOT).as_posix(), paths)


if __name__ == "__main__":
    unittest.main()
