"""Run with Python 3.12 and NumPy. No RenderDoc, GPU, game assets or capture required."""
from hashlib import sha256
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest
from urllib.parse import unquote
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'Tools/GraphicsCapture'))

from ConversionFiles import offline_path, read_json, read_recipe, source_basis, work_directory
from InstallCapturedMesh import install
from MeshVaryings import append_vertex_inputs, mesh_values
from PortSurfaceShader import describe, emit
from unittest.mock import patch


def write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data), encoding='utf-8')
    return path


class ConversionTests(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = Path(temp.name)
        self.project = write(root / 'Sample/Sample.project', {'contentDirectory': 'Assets'})
        self.content = self.project.parent / 'Assets'
        self.map_file = write(self.content / 'Scenes/Studio.map', {
            'version': 6, 'persistentLevel': {
                'worldSettings': {'activeCamera': 0},
                'entities': [{'name': 'Camera', 'visible': True, 'components': {'camera': {'verticalFovDegrees': 32},
                            'postProcessVolume': {'unbound': True, 'settings': {'postProcessMaterials': [{'material': 'Grade.mat', 'blendWeight': 0.375}]}},
                            'transform': {'position': [0, 0, 0], 'rotationDegrees': [0, 0, 0], 'scale': [1, 1, 1]}}}]}})
        self.rules = root / 'Capture/Conversion'
        self.profile = write(self.rules / 'Mesh.json', {
            'assetDirectory': 'Characters/Demo', 'assetName': 'Demo', 'sourceSpace': 'Space.json',
            'materials': {'7': {'displayName': 'Cloth', 'customAttributes': []}}})
        basis = [[int(i == j) for j in range(4)] for i in range(4)]
        write(self.rules / 'Space.json', {'sourceCaptureSha256': 'fixture', 'basis': basis})
        self.export = root / 'Exports'
        self.report = write(root / 'Reports/Cloth.port.json', {
            'event': 7, 'captureSha256': 'fixture', 'shader': 'Cloth.hlsl',
            'parameters': {'Strength': 0.8}, 'customAttributes': []})
        write(self.export / 'manifest.json', {'captureSha256': 'fixture', 'textures': [],
            'selection': {'draws': [{'event': 7, 'name': 'EID_7'}]}})
        write(self.export / 'Bindings/EID_7/bindings.json', {'rasterizer': {'cullMode': 2}})
        write(self.export / 'Meshes/Character.gltf', {
            'asset': {'version': '2.0'}, 'extras': {'captureSha256': 'fixture'},
            'buffers': [{}], 'nodes': [{'mesh': 0}], 'materials': [{'extras': {'captureEvent': 7}}],
            'meshes': [{'primitives': [{'attributes': {'TEXCOORD_0': 0}, 'material': 0,
                                        'extras': {'event': 7, 'name': 'EID_7'}}]}]})
        (self.export / 'Meshes/Character.bin').write_bytes(b'geometry')
        self.mesh = self.content / 'Characters/Demo/Demo.gltf'
        self.mesh.parent.mkdir(parents=True)
        self.shader = self.mesh.parent / 'Cloth.hlsl'
        self.shader.write_text('// @domain Surface\nfloat Strength;\n', encoding='utf-8')

    def test_offline_varyings_become_semantic_inputs(self):
        mirror = np.diag([-1., 1., 1., 1.])
        identity = np.eye(4)
        space = {'sourceWorldFromProject': mirror, 'basis': identity}
        self.assertTrue(np.allclose(mesh_values('TANGENT', np.array([[1., 0., 0., -1.]]),
                                                'studio', identity, space), [[-1., 0., 0., 1.]]))
        with self.assertRaises(ValueError):
            mesh_values('_CUSTOM0', np.zeros((1, 4)), 'local', identity, space)
        directory = self.export / 'Meshes/EID_7'
        write(self.export / 'selection.json', {'draws': [{'event': 7}]})
        write(directory / 'bundle.json', {'mesh': {
            'postVSStride': 16, 'sourceVertexIndices': [1, 0],
            'postVSLayout': [{'name': 'uvs', 'type': 'VarType.Float', 'components': 4,
                              'componentBytes': 4, 'offset': 0}]}})
        (directory / 'postvs_vertices.bin').write_bytes(np.arange(8, dtype='<f4').tobytes())
        mesh = {'meshes': [{'primitives': [{'attributes': {}}]}], 'bufferViews': [], 'accessors': []}
        binary = bytearray()
        append_vertex_inputs(self.export, 7, ['uvs'], mesh, binary, 0, {
            'TEXCOORD_0': {'source': 0, 'components': [0, 1]},
            'TEXCOORD_1': {'source': 0, 'components': [2, 3]}}, identity, space)
        self.assertEqual(mesh['meshes'][0]['primitives'][0]['attributes'], {'TEXCOORD_0': 0, 'TEXCOORD_1': 1})
        self.assertEqual([a['type'] for a in mesh['accessors']], ['VEC2', 'VEC2'])
        self.assertEqual(np.frombuffer(binary, dtype='<f4').tolist(), [4, 5, 0, 1, 6, 7, 2, 3])

        # Strided positions and a separate scalar stream. The offline result must
        # contain local offsets, never the absolute values from the source draw.
        mesh = {'meshes': [{'primitives': [{'attributes': {'POSITION': 0}}]}],
                'bufferViews': [{'byteOffset': 4, 'byteStride': 16}],
                'accessors': [{'bufferView': 0, 'byteOffset': 4, 'count': 2, 'type': 'VEC3', 'componentType': 5126}]}
        binary = bytearray(np.array([0, 0, 3, 4, 5, 0, 1, 2, 3], dtype='<f4').tobytes())
        append_vertex_inputs(self.export, 7, [], mesh, binary, 0, {
            '_ShellOffset': {'source': 'uvs', 'components': [0, 1, 2], 'operation': 'positionDelta'},
            '_WindWeight': {'source': 'uvs', 'components': [3]}}, identity, space)
        self.assertEqual(mesh['accessors'][2]['type'], 'SCALAR')
        self.assertEqual(np.frombuffer(binary, dtype='<f4')[9:].tolist(), [1, 1, 1, -1, -1, -1, 7, 3])

    def test_attribute_names_do_not_select_transformations(self):
        node = np.eye(4)
        node[:3, 3] = [1., 2., 3.]
        data = np.array([[8., 6., 4.]])
        source = {'basis': np.eye(4)}
        self.assertTrue(np.array_equal(mesh_values('_ReferenceOffset', data, 'local', node, source), data))
        converted = mesh_values('_ShellOffset', data, 'reference', node, source, 'positionDelta')
        self.assertTrue(np.allclose(converted, [[7., 4., 1.]]))
        for name, space, operation in [('_Arbitrary', 'reference', None), ('_Value', 'local', 'typo'),
                                       ('NORMAL', 'local', 'positionDelta')]:
            with self.assertRaises(ValueError):
                mesh_values(name, data, space, node, source, operation)

    def test_reference_positions_preserve_depth_and_section_order(self):
        basis = np.diag([-1., 1., 1., 1.])
        identity = np.eye(4)
        write(self.rules / 'Space.json', {'sourceCaptureSha256': 'fixture', 'basis': basis.tolist(),
                                         'sourceWorldFromProject': identity.tolist()})
        write(self.rules / 'Clipped.json', {'basis': identity.tolist()})
        inputs = {'_Offset': {'source': 'xyz', 'space': 'reference', 'operation': 'positionDelta'},
                  'NORMAL': {'source': 'normal', 'space': 'studio'},
                  'POSITION': {'source': 'xyz', 'space': 'reference'}}
        profile = read_json(self.profile)
        profile.update(transform='Clipped.json', reverseWinding=True, vertexInputs=[{'events': [7], 'attributes': inputs}])
        write(self.profile, profile)
        selection = {'draws': [{'event': event, 'name': str(event)} for event in (6, 7, 8)]}
        write(self.export / 'manifest.json', {'captureSha256': 'fixture', 'textures': [], 'selection': selection})
        write(self.export / 'selection.json', selection)
        mesh = read_json(self.export / 'Meshes/Character.gltf')
        mesh.update(scenes=[{'nodes': [0]}], accessors=[], bufferViews=[])
        sections = mesh['meshes'][0]['primitives'] = []
        binary = bytearray()
        for event in (6, 7, 8):
            write(self.export / f'Bindings/EID_{event}/bindings.json', {'rasterizer': {'cullMode': 2}})
            index = len(mesh['accessors'])
            sections.append({'attributes': {'POSITION': index}, 'indices': index + 1, 'extras': {'event': event}})
            mesh['accessors'].extend([{'bufferView': index, 'componentType': 5126, 'count': 3, 'type': 'VEC3'},
                                      {'bufferView': index + 1, 'componentType': 5123, 'count': 3, 'type': 'SCALAR'}])
            mesh['bufferViews'].extend([{'byteOffset': len(binary), 'byteStride': 16, 'byteLength': 48},
                                        {'byteOffset': len(binary) + 48, 'byteLength': 6}])
            binary.extend(np.full((3, 4), -1, dtype='<f4').tobytes())
            binary.extend(np.array([0, 1, 2, 0], dtype='<u2').tobytes())
        write(self.export / 'Meshes/Character.gltf', mesh)
        (self.export / 'Meshes/Character.bin').write_bytes(binary)
        directory = self.export / 'Meshes/EID_7'
        write(directory / 'bundle.json', {'mesh': {
            'postVSStride': 24, 'sourceVertexIndices': [2, 0, 1],
            'postVSLayout': [{'name': name, 'type': 'VarType.Float', 'components': 3,
                              'componentBytes': 4, 'offset': offset} for name, offset in [('xyz', 0), ('normal', 12)]]}})
        raw = np.array([[0, 1, 2, 1, 0, 0], [3, 4, 5, 1, 0, 0], [6, 7, 8, 1, 0, 0]], dtype='<f4')
        (directory / 'postvs_vertices.bin').write_bytes(raw.tobytes())
        write(self.mesh, {'materials': [{'name': slot} for slot in ('6', 'Cloth', '8')]})
        install(self.export, self.project, self.profile)
        result = read_json(self.mesh)
        data = self.mesh.with_suffix('.bin').read_bytes()
        self.assertEqual(result['scenes'][0]['nodes'], [0, 1, 2])
        self.assertEqual([n['matrix'] for n in result['nodes']], [m.flatten(order='F').tolist()
                                                                  for m in (identity, basis, identity)])
        self.assertEqual([p['material'] for m in result['meshes'] for p in m['primitives']], [0, 1, 2])
        self.assertEqual([np.frombuffer(data, '<u2', 3, i * 56 + 48).tolist() for i in range(3)],
                         [[0, 2, 1], [0, 1, 2], [0, 2, 1]])
        positions = np.frombuffer(data, '<f4', 12, 56).reshape(3, 4)
        self.assertEqual(positions[:, :3].tobytes(), raw[[2, 0, 1], :3].tobytes())
        self.assertEqual(positions[:, 3].tolist(), [-1] * 3)
        self.assertEqual(result['accessors'][2]['min'], [0, 1, 2])
        self.assertEqual(result['accessors'][2]['max'], [6, 7, 8])
        self.assertEqual(np.frombuffer(data, '<f4', offset=len(binary)).tolist(), [0] * 9 + [-1, 0, 0] * 3)
        raw[0, 0] = np.nan
        (directory / 'postvs_vertices.bin').write_bytes(raw.tobytes())
        with self.assertRaisesRegex(ValueError, 'finite float3'):
            install(self.export, self.project, self.profile)
        self.assertEqual(self.mesh.with_suffix('.bin').read_bytes(), data)

    def test_install_and_reimport_leave_scene_and_material_edits_alone(self):
        before = self.map_file.read_bytes()
        rules = self.profile.read_bytes()
        install(self.export, self.project, self.profile, [self.report])
        mesh = read_json(self.mesh)
        self.assertNotIn('extras', mesh)
        self.assertNotIn('extras', mesh['meshes'][0]['primitives'][0])
        extras = mesh['materials'][0]['extras']
        self.assertEqual(extras, {'mikuMaterial': 'Materials/Cloth.mat'})
        path = self.mesh.parent / extras['mikuMaterial']
        material = read_json(path)
        self.assertEqual(material, {'version': 1, 'shader': 'Characters/Demo/Cloth.hlsl',
                                    'parameters': {'Strength': 0.8}})
        material['parameters']['Strength'] = 0.2
        write(path, material)
        updated = b'edited geometry'
        (self.export / 'Meshes/Character.bin').write_bytes(updated)
        install(self.export, self.project, self.profile)
        self.assertEqual(self.mesh.with_suffix('.bin').read_bytes(), updated)
        by_name = read_json(self.profile)
        del by_name['materials']['7']['customAttributes']
        named_profile = write(self.profile.with_name('named.json'), by_name)
        install(self.export, self.project, named_profile)
        mesh['buffers'][0]['byteLength'] = len(updated)
        self.assertEqual(read_json(self.mesh), mesh)
        self.assertEqual(read_json(path), material)
        self.assertEqual(self.map_file.read_bytes(), before)
        self.assertEqual(self.profile.read_bytes(), rules)
        self.assertEqual(list(self.project.parent.rglob('*.json')), [])

    def test_material_dependencies_use_content_keys(self):
        manifest = read_json(self.export / 'manifest.json')
        manifest['textures'] = [{'resource': 'albedo', 'frameResource': False, 'preview': 'Cloth color.png'}]
        manifest['selection']['draws'][0]['baseColorResource'] = 'albedo'
        (self.export / 'Cloth color.png').write_bytes(b'image')
        write(self.export / 'manifest.json', manifest)
        report = read_json(self.report)
        report['parameters'].update(BaseColorMap='Textures/Cloth%20color.dds',
                                    Mask='Textures/Cloth%20color.png', Probe='white_cube')
        write(self.report, report)
        install(self.export, self.project, self.profile, [self.report])
        material = read_json(self.mesh.parent / 'Materials/Cloth.mat')
        self.assertEqual(set(material), {'version', 'shader', 'parameters'})
        self.assertEqual(material['parameters']['BaseColorMap'], 'Characters/Demo/Textures/Cloth color.dds')
        self.assertEqual(material['parameters']['Mask'], 'Characters/Demo/Textures/Cloth color.png')
        self.assertEqual(material['parameters']['Probe'], 'white_cube')
        self.assertTrue((self.content / material['parameters']['Mask']).is_file())
        mesh = read_json(self.mesh)
        self.assertEqual(mesh['materials'][0]['pbrMetallicRoughness']['baseColorTexture'], {'index': 0})
        self.assertEqual(mesh['images'][0]['uri'], 'Textures/Cloth%20color.png')

        report['parameters']['Mask'] = '../../../outside.png'
        write(self.report, report)
        with self.assertRaisesRegex(ValueError, 'inside'):
            install(self.export, self.project, self.profile, [self.report])
        self.assertEqual(read_json(self.mesh.parent / 'Materials/Cloth.mat'), material)

    def test_reject_project_work_files_and_legacy_scene_recipe(self):
        for folder in (self.content, self.project.parent / 'SourceAssets'):
            with self.assertRaises(ValueError):
                work_directory(folder / 'Exports')
            with self.assertRaises(ValueError):
                offline_path(self.project, folder / 'Report.json')
        for key in ('renderSettings', 'mapFile', 'persistentLevel', 'additionalActors'):
            write(self.profile, {key: {}})
            with self.assertRaisesRegex(ValueError, r'\.map'):
                read_recipe(self.project, self.profile)

    def test_raw_capture_reports_do_not_replace_materials(self):
        for edit in [{'analysisOnly': True}, {'shader': 'Generated/Cloth.hlsl'},
                     {'parameters': {'TextureBinding1_3': 'foo.dds'}},
                     {'parameters': {'DataBinding0_17': 'raw.buffer'}}]:
            report = write(self.rules / 'Unsupported.json', {**read_json(self.report), **edit})
            with self.assertRaisesRegex(ValueError, 'authored shader'):
                install(self.export, self.project, self.profile, [report])
            self.assertFalse(self.mesh.exists())

    def test_shader_inspection_keeps_project_clean(self):
        before = self.shader.read_bytes()
        with self.assertRaises(ValueError):
            emit(self.export, 7, self.project, 'Cloth', self.content, self.rules, {})
        stage = {'readOnly': [{'binding': 1, 'set': 0, 'resource': 'rt'}],
                 'readWrite': [], 'samplers': []}
        bindings = {'pipeline': {'stages': {'ShaderStage.Pixel': stage}}}
        write(self.export / 'Bindings/EID_7/bindings.json', bindings)
        source = ('Texture2D<float4> Depth : register(t1, space0);\n'
                  'struct SPIRV_Cross_Input { float2 uv : TEXCOORD0; };')
        reflection = '; Resource Bindings:\n; Depth texture t1\n; ViewId state:'
        output = self.rules / 'Analysis'

        def reflect(export, event, name, directory, tools, recipe):
            (directory / 'temp.hlsl').write_text(source)
            return source, reflection

        with patch('PortSurfaceShader.reflect', side_effect=reflect):
            result = emit(self.export, 7, self.project, 'Cloth', output, self.rules, {'sceneInputs': {'rt': 'SceneDepth'}})
        self.assertTrue(result['analysisOnly'])
        self.assertEqual(result['bindings'][0]['sceneInput'], 'SceneDepth')
        self.assertEqual(list(output.iterdir()), [output / 'Cloth.port.json'])
        self.assertEqual(self.shader.read_bytes(), before)
        manifest = read_json(self.export / 'manifest.json')
        manifest['textures'] = [{'resource': 'rt', 'frameResource': True}]
        with self.assertRaisesRegex(ValueError, 'Unmapped live frame texture'):
            describe(7, manifest, bindings, source, reflection, {})

    def test_project_shaders_use_named_bindings_and_registered_programs(self):
        root = Path(__file__).resolve().parents[1] / 'Projects/HatsuneMiku/Content'
        if not root.exists():
            self.skipTest('Sample project not present')
        # Follow imported slots through the external material to the authored surface program.
        programs = set()
        for mesh in root.rglob('*.gltf'):
            for slot in read_json(mesh).get('materials', []):
                extras = slot.get('extras', {})
                self.assertFalse({'mikuShader', 'mikuSurface', 'mikuRenderState'} & extras.keys())
                if 'mikuMaterial' not in extras:
                    continue
                material = read_json(mesh.parent / unquote(extras['mikuMaterial']))
                self.assertEqual(material['version'], 1)
                if material['shader']:
                    shader = root / material['shader']
                    self.assertTrue(shader.is_file(), shader)
                    if shader.parent.name == 'Generated':
                        programs.add(shader)
        self.assertEqual(set(root.rglob('Generated/*.hlsl')), programs)
        for path in root.rglob('*'):
            if path.suffix.lower() not in ('.map', '.gltf', '.mat', '.hlsli', '.hlsl'):
                continue
            with self.subTest(file=path.relative_to(root)):
                text = path.read_text(encoding='utf-8-sig')
                if 'Generated' in path.relative_to(root).parts:
                    self.assertIn(path, programs)
                self.assertNotRegex(text, r'(Data|Texture)Binding\d+_\d+|\bfrag_main\b|SourceSceneTexture\(|\b_\d+_m\d+')
                if path.suffix == '.hlsl':
                    self.assertRegex(text, r'^// @domain (Surface|ScreenPass|PostProcess)\b')

    def test_rendered_texture_cannot_be_installed(self):
        manifest = read_json(self.export / 'manifest.json')
        manifest['textures'] = [{'resource': 'rt', 'frameResource': True}]
        manifest['selection']['draws'][0]['baseColorResource'] = 'rt'
        write(self.export / 'manifest.json', manifest)
        with self.assertRaisesRegex(ValueError, 'rendered attachment'):
            install(self.export, self.project, self.profile, [self.report])
        self.assertFalse(self.mesh.exists())

    def test_local_transform_and_capture_check(self):
        profile = read_json(self.profile)
        profile['transform'] = 'Clipped.json'
        write(self.profile, profile)
        transform = read_json(self.rules / 'Space.json')['basis']
        transform[0][3] = 3
        write(self.rules / 'Clipped.json', {'basis': transform})
        recipe = read_recipe(self.project, self.profile)
        self.assertEqual(source_basis(self.project, recipe, None), transform)
        write(self.export / 'manifest.json', {'captureSha256': 'wrong capture'})
        with self.assertRaisesRegex(ValueError, 'same capture'):
            install(self.export, self.project, self.profile, [self.report])
        self.assertFalse(self.mesh.exists())


class SampleAssetTests(unittest.TestCase):
    def test_hair_color_uses_authored_texture_parameter(self):
        root = Path(__file__).resolve().parents[1] / 'Projects/HatsuneMiku/Content'
        if not root.is_dir():
            self.skipTest('Sample project not present')
        for character, filename in (('BreathYou', 'hair.png'), ('Cinderella', 'Hair_BaseColor.dds')):
            with self.subTest(character=character):
                directory = root / 'Characters' / character
                material = read_json(directory / 'Materials/Hair.mat')
                color = directory / 'Textures' / filename
                self.assertEqual(material['parameters']['BaseColorMap'], color.relative_to(root).as_posix())
                self.assertTrue(color.is_file())
                self.assertNotIn('baseColorTexture', material)

    def test_hair_depth_matches_frame_6532(self):
        root = Path(__file__).resolve().parents[1]
        characters = root / 'Projects/HatsuneMiku/Content/Characters'
        if not characters.is_dir():
            self.skipTest('Sample project not present')
        sections = {}
        for asset in ('Laevatein', 'LaevateinLayers'):
            path = characters / asset / (asset + '.gltf')
            mesh = read_json(path)
            binary = path.with_suffix('.bin').read_bytes()
            if binary.startswith(b'version https://git-lfs.github.com/spec/v1'):
                self.skipTest('Fetch the Git LFS mesh buffers to check vertex data')

            def stream(index):
                accessor = mesh['accessors'][index]
                view = mesh['bufferViews'][accessor['bufferView']]
                start = view.get('byteOffset', 0) + accessor.get('byteOffset', 0)
                return binary[start:start + view['byteLength']]

            slots = []
            for index in mesh['scenes'][mesh.get('scene', 0)]['nodes']:
                node = mesh['nodes'][index]
                for primitive in mesh['meshes'][node['mesh']]['primitives']:
                    slots.append(primitive['material'])
                    material = mesh['materials'][primitive['material']]
                    if material['name'].startswith('Hair'):
                        sections[material['name']] = {
                            'matrix': node['matrix'], 'indices': stream(primitive['indices']),
                            'depth': read_json(path.parent / unquote(material['extras']['mikuMaterial']))['renderState']['depthCompare'],
                            **{k: stream(v) for k, v in primitive['attributes'].items()}}
            self.assertEqual(slots, list(range(len(mesh['materials']))))
        hair, back = sections['Hair'], sections['HairLayerBack']
        self.assertEqual((hair['depth'], back['depth']), ('equal', 'greater'))
        self.assertEqual(sha256(hair['POSITION']).hexdigest(),
                         'a659d616cb0308c5548367a6bc33cb9b6bc853e7ca8d9d60cdbb62e52a8b38e1')
        for key in ('matrix', 'indices', 'POSITION', 'NORMAL', 'TANGENT', 'TEXCOORD_0'):
            self.assertTrue(hair[key] == back[key], key)
        self.assertFalse(any(back['_ReferenceOffset']))
        for key in ('matrix', 'indices', 'POSITION'):
            self.assertTrue(sections['HairOutline'][key] == sections['HairLayerFront'][key], key)
        self.assertTrue(sections['HairOutline']['POSITION'] != hair['POSITION'])

    def test_imported_asset_manifest(self):
        root = Path(__file__).resolve().parents[1]
        manifest = root / 'Captures/Endfield/20261207/manifest.json'
        content = root / 'Projects/HatsuneMiku/Content'
        if not manifest.is_file() or not content.is_dir():
            self.skipTest('Sample project or its offline manifest not present')

        seen = set()
        textures = {}
        for entry in read_json(manifest)['projectAssets']:
            path = (root / entry['path']).resolve()
            with self.subTest(file=entry['path']):
                self.assertTrue(path.is_relative_to(content.resolve()))
                self.assertNotIn(path, seen)
                seen.add(path)
                data = path.read_bytes()
                if data.startswith(b'version https://git-lfs.github.com/spec/v1'):
                    pointer = dict(line.split(' ', 1) for line in data.decode('ascii').splitlines())
                    self.assertEqual(pointer['oid'], 'sha256:' + entry['sha256'])
                    self.assertEqual(int(pointer['size']), entry['bytes'])
                else:
                    self.assertEqual(len(data), entry['bytes'])
                    self.assertEqual(sha256(data).hexdigest(), entry['sha256'])
                if path.suffix == '.dds':
                    key = (path.name, entry['sha256'])
                    self.assertNotIn(key, textures, f'Share the texture at {textures.get(key)}')
                    textures[key] = path


if __name__ == '__main__':
    unittest.main()
