"""Extract connected, skinned bodice panels from a BindPerformance scene.

blender -b --factory-startup -t 2 Performance.blend --python-exit-code 1 \
    -P Tools/MmdMotion/SplitBodice.py -- --output Bodice

Output triangle IDs are zero-based within each original glTF material.
Matching equal positions is for connectivity only. The actual mesh is never
welded, retopologised, rebound or baked. No source file is overwritten.
"""
import argparse
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import sys

import bpy
from mathutils.bvhtree import BVHTree
import numpy as np

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from RetargetPmdDance import mesh_reader


BODY = 'CinderellaBody'
# Process the fitted cloth first. Trim selection tests against that surface.
LAYERS = {'Dress': 'Bodice', 'GoldLeaves': 'BodiceTrim', 'DressTrain': 'BodiceStraps'}
FACE_ID = 'mikuSourceTriangle'
VERTEX_ID = 'mikuSourceVertex'


def require(condition, message):
    if not condition:
        raise ValueError(message)


def components(triangles):
    """Group by shared edges in the supplied index space."""
    parent = list(range(len(triangles)))
    edges = {}

    def root(i):
        while i != parent[i]:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    for i, face in enumerate(triangles.tolist()):
        for a, b in zip(face, face[1:]+face[:1]):
            if a != b:
                edge = (a, b) if a < b else (b, a)
                parent[root(i)] = root(edges.setdefault(edge, i))
    groups = defaultdict(list)
    for i in range(len(parent)):
        groups[root(i)].append(i)
    return list(groups.values())


def extract(source):
    model, read = mesh_reader(source)
    skin, = model['skins']
    names = [model['nodes'][i]['name'] for i in skin['joints']]
    chest = np.array([n.startswith('chest_') for n in names])
    spine = np.array([n.startswith('spine_') for n in names])
    front_strap = np.array([n.startswith('strap') and n.endswith('_f') for n in names])
    parts = {}
    reference = {}
    summary = {}
    primitives = model['meshes'][0]['primitives']
    panel = None
    for material, label in LAYERS.items():
        def primitive(name):
            match, = [p for p in primitives if model['materials'][p['material']]['name'] == name]
            require(match.get('mode', 4) == 4, 'Expected triangle list for '+name)
            return match

        main = primitive(material)
        attrs = main['attributes']
        xyz = read(attrs['POSITION'])
        tri = read(main['indices']).reshape(-1, 3)
        joints, skin_weights = read(attrs['JOINTS_0']), read(attrs['WEIGHTS_0'])
        weights = (chest[joints] * skin_weights).sum(1)
        if material == 'DressTrain':
            # The front and back straps meet at coincident, separately
            # skinned edges. Keep the source seams and both fabric layers.
            groups = components(tri)
            strap = (front_strap[joints] * skin_weights).sum(1)
        else:
            # Match edges across UV and normal splits on the cloth and trim.
            weld = np.unique(xyz, axis=0, return_inverse=True)[1].ravel()
            groups = components(weld[tri])
        if material == 'GoldLeaves':
            require(panel is not None, 'Missing cloth reference surface')
            trim = BVHTree.FromPolygons(xyz.tolist(), tri.tolist(), all_triangles=True)
            touching = {i for i, _ in trim.overlap(panel)}
            torso = (spine[joints] * skin_weights).sum(1)
        chosen = []
        for g in groups:
            peak = float(weights[tri[g]].max())
            # The cloth is seeded by majority chest influence. Fine metallic
            # trim is disconnected and can be attached mostly to the spine.
            if material == 'DressTrain':
                influence = float(strap[np.unique(tri[g])].mean())
                if influence > .5:
                    chosen.append(dict(triangles=g, maxChestWeight=peak,
                                       meanFrontStrapWeight=influence))
            elif peak > (.5 if material == 'Dress' else 0.):
                chosen.append(dict(triangles=g, maxChestWeight=peak))
            elif material == 'GoldLeaves' and not touching.isdisjoint(g):
                # Keep a whole intersecting braid or leaf, including its UV
                # seams. Avoid pulling arm and neck accessories into the sheet.
                influence = float(torso[np.unique(tri[g])].mean())
                if influence > .5:
                    chosen.append(dict(triangles=g, maxChestWeight=peak,
                                       meanSpineWeight=influence, intersectsPanel=True))
        require(chosen, 'Missing fitted components for '+material)
        ids = sorted(i for item in chosen for i in item['triangles'])
        if material == 'Dress':
            panel = BVHTree.FromPolygons(xyz.tolist(), tri[ids].tolist(), all_triangles=True)
        mask = np.zeros(len(tri), dtype=bool)
        mask[ids] = True
        used = np.unique(tri[mask])
        require(not len(np.intersect1d(used, tri[~mask])), 'Split would cut shared vertices')
        summary[material] = dict(sourceComponents=len(groups), selectedComponents=len(chosen),
                                 beforeJoiningSeams=len(components(tri[mask])),
                                 vertices=len(used), triangles=len(ids),
                                 boundsMetres=[xyz[used].min(0).tolist(), xyz[used].max(0).tolist()],
                                 components=chosen)
        for suffix in ('', 'Outline'):
            name = material+suffix
            p = primitive(name)
            faces = read(p['indices']).reshape(-1, 3)
            require(p['attributes'] == attrs and np.array_equal(np.sort(tri, 1), np.sort(faces, 1)),
                    name+' outline does not correspond to main triangles')
            parts[name] = dict(object=label+suffix, material=name, triangles=ids,
                               sourceTriangleCount=len(faces))
            reference[name] = xyz[faces]
    return parts, reference, summary


def array(items, key, width=1, dtype=np.int32):
    a = np.empty(len(items)*width, dtype=dtype)
    items.foreach_get(key, a)
    return a.reshape(-1, width) if width > 1 else a


def coords(obj):
    m = np.asarray(obj.matrix_world)
    v = array(obj.data.vertices, 'co', 3, np.float32)
    return v @ m[:3, :3].T + m[:3, 3]


def material_rows(obj, name):
    ids = array(obj.data.polygons, 'material_index')
    return np.flatnonzero(ids == obj.data.materials.keys().index(name))


def check_gltf(obj, name, target):
    """Compare every ordered corner. Never infer IDs from a nearest surface."""
    rows = material_rows(obj, name)
    require(len(rows) == len(target), 'Unexpected face count for '+name)
    tri = array(obj.data.polygons, 'vertices', 3)[rows]
    xyz = coords(obj)[:, [0, 2, 1]] * [1, 1, -1]
    error = float(np.linalg.norm(xyz[tri]-target, axis=2).max())
    require(error < 2.e-6, f'{name} glTF correspondence failed by {error} m')
    return rows, error*1000.


def write_ids(mesh, domain, name, values):
    require(name not in mesh.attributes, 'Already tagged: '+name)
    attr = mesh.attributes.new(name=name, type='INT', domain=domain)
    attr.data.foreach_set('value', np.asarray(values, dtype=np.int32))


def split(body, parts, ref):
    mesh = body.data
    require(len(mesh.loops) == 3*len(mesh.polygons) and not mesh.shape_keys,
            'Expected a triangulated game skin without shape keys')
    source = np.full(len(mesh.polygons), -1, dtype=np.int32)
    selected = np.zeros(len(mesh.polygons), dtype=bool)
    for name, item in parts.items():
        rows, item['sourceErrorMm'] = check_gltf(body, name, ref[name])
        source[rows] = np.arange(len(rows))
        selected[rows[item['triangles']]] = True
    write_ids(mesh, 'FACE', FACE_ID, source)
    write_ids(mesh, 'POINT', VERTEX_ID, np.arange(len(mesh.vertices)))
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = body
    body.select_set(True)
    bpy.context.tool_settings.mesh_select_mode = (False, False, True)
    for group in (mesh.vertices, mesh.edges):
        group.foreach_set('select', np.zeros(len(group), dtype=bool))
    mesh.polygons.foreach_set('select', selected)
    before = set(bpy.context.scene.objects)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.separate(type='SELECTED')
    bpy.ops.object.mode_set(mode='OBJECT')
    panels, = set(bpy.context.scene.objects)-before
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = panels
    panels.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.separate(type='MATERIAL')
    bpy.ops.object.mode_set(mode='OBJECT')
    objects = set(bpy.context.scene.objects)-before
    require(len(objects) == len(parts), 'Incomplete material separation')
    for obj in objects:
        slot, = np.unique(array(obj.data.polygons, 'material_index'))
        name = obj.data.materials[int(slot)].name
        obj.name = parts[name]['object']
        obj.data.name = obj.name+'Mesh'
        require(obj.name == parts[name]['object'], 'Object name collision')
        ids = array(obj.data.attributes[FACE_ID].data, 'value')
        require(sorted(ids.tolist()) == parts[name]['triangles'], 'Unexpected material split for '+name)
    bpy.ops.object.select_all(action='DESELECT')
    obj = bpy.data.objects[parts['Dress']['object']]
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.context.view_layer.update()

def snapshot(body, frames):
    scene = bpy.context.scene
    rig = body.find_armature()
    original = scene.frame_current
    samples = {}
    for frame in frames:
        scene.frame_set(frame)
        samples[frame] = coords(body.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    scene.frame_set(original)
    mesh = body.data
    uv = {layer.name: array(layer.uv, 'vector', 2, np.float32).reshape(-1, 3, 2)
          for layer in mesh.uv_layers}
    rows = {mat.name: material_rows(body, mat.name) for mat in mesh.materials}
    return dict(rig=rig.name, action=rig.animation_data.action.name, samples=samples,
                faces=len(body.data.polygons), vertices=len(body.data.vertices),
                groups=[g.name for g in body.vertex_groups], points=coords(body),
                uv=uv, materialRows=rows, smooth=array(mesh.polygons, 'use_smooth', dtype=bool),
                colors={a.name: array(a.data, 'color', 4, np.float32) for a in mesh.color_attributes
                        if a.domain == 'POINT'}, customNormals=mesh.has_custom_normals,
                weights=[tuple(sorted((g.group, g.weight) for g in v.groups)) for v in body.data.vertices])


def validate(parts, ref, original):
    scene = bpy.context.scene
    rig = bpy.data.objects[original['rig']]
    require(rig.animation_data.action.name == original['action'], 'Action changed')
    objects = [bpy.data.objects[BODY], *(bpy.data.objects[p['object']] for p in parts.values())]
    ids = {}
    for obj in objects:
        mesh = obj.data
        require(obj.find_armature() == rig and [g.name for g in obj.vertex_groups] == original['groups'],
                'Binding changed on '+obj.name)
        # Blender omits all-default material_index and sharp_face on a
        # single-material smooth panel. Verify actual per-face data below.
        require(mesh.has_custom_normals == original['customNormals'], 'Lost custom normals on '+obj.name)
        idx = array(mesh.attributes[VERTEX_ID].data, 'value')
        ids[obj.name] = idx
        require(np.max(np.abs(coords(obj)-original['points'][idx])) < 1.e-7, 'Bind coordinates changed')
        for name, values in original['colors'].items():
            colors = array(mesh.color_attributes[name].data, 'color', 4, np.float32)
            require(np.array_equal(colors, values[idx]), 'Vertex data changed on '+obj.name+' '+name)
        for i, v in zip(idx, mesh.vertices):
            require(original['weights'][i] == tuple(sorted((g.group, g.weight) for g in v.groups)),
                    'Skin weights changed on '+obj.name)
    require(sum(len(o.data.polygons) for o in objects) == original['faces'], 'Triangle count changed')
    require(np.array_equal(np.sort(np.concatenate(list(ids.values()))), np.arange(original['vertices'])),
            'A vertex was lost or duplicated')
    for name, part in parts.items():
        obj = bpy.data.objects[part['object']]
        tri = array(obj.data.attributes[FACE_ID].data, 'value')
        require(sorted(tri.tolist()) == part['triangles'], 'Invalid source IDs for '+name)
        _, part['splitErrorMm'] = check_gltf(obj, name, ref[name][tri])
        rows = original['materialRows'][name][tri]
        smooth = array(obj.data.polygons, 'use_smooth', dtype=bool)
        require(np.array_equal(smooth, original['smooth'][rows]), 'Face shading changed on '+name)
        for layer, data in original['uv'].items():
            uv = array(obj.data.uv_layers[layer].uv, 'vector', 2, np.float32).reshape(-1, 3, 2)
            require(np.array_equal(uv, data[rows]), 'UVs changed on '+name)
        rest = material_rows(objects[0], name)
        remainder = array(objects[0].data.attributes[FACE_ID].data, 'value')[rest]
        require(np.array_equal(np.sort(np.r_[tri, remainder]), np.arange(len(ref[name]))),
                'Incomplete triangle partition for '+name)
    errors = {}
    current = scene.frame_current
    for f, posed in original['samples'].items():
        scene.frame_set(f)
        graph = bpy.context.evaluated_depsgraph_get()
        peak = max(float(np.linalg.norm(coords(o.evaluated_get(graph))-posed[ids[o.name]], axis=1).max())
                   for o in objects)
        require(peak < 2.e-6, f'Pose changed by {peak} m at {f}')
        errors[f] = peak*1000.
    scene.frame_set(current)
    return errors


def panel_config(parts):
    """Compress sorted per-material triangle IDs into half-open ranges."""
    panel = []
    for part in parts:
        if part['material'].endswith('Outline'):
            continue
        ranges = []
        for i in part['triangles']:
            if ranges and ranges[-1][1] == i:
                ranges[-1][1] += 1
            else:
                ranges.append([i, i + 1])
        entry = dict(surface=part['material'], triangleCount=part['sourceTriangleCount'], ranges=ranges)
        if part['material'] == 'DressTrain':
            entry['strap'] = True
        panel.append(entry)
    return panel


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--source', type=Path, default=Path(
        'Projects/HatsuneMiku/Content/Characters/Cinderella/Cinderella-Dance.gltf'))
    parser.add_argument('--frames', type=int, nargs='+')
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    require(bpy.app.background and bpy.data.filepath, 'Open the bound action in background Blender')
    source = Path(bpy.data.filepath)
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    target, report = out/'Separated.blend', out/'Parts.json'
    require(not target.exists() and not report.exists(), 'Use a new output directory')
    scene = bpy.context.scene
    frames = sorted({scene.frame_start, scene.frame_end, *(args.frames or [scene.frame_current])})
    require(min(frames) >= scene.frame_start and max(frames) <= scene.frame_end, 'Frame outside action')
    parts, ref, summary = extract(args.source)
    body = bpy.data.objects[BODY]
    baseline = snapshot(body, frames)
    split(body, parts, ref)
    validate(parts, ref, baseline)
    bpy.ops.wm.save_as_mainfile(filepath=str(target), compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(target), load_ui=False, use_scripts=False)
    errors = validate(parts, ref, baseline)
    doc = dict(version=1, source=str(args.source), sourceBlend=source.name,
               sourceBlendSha256=hashlib.sha256(source.read_bytes()).hexdigest(),
               action=baseline['action'], inputTriangleCount=baseline['faces'],
               inputVertexCount=baseline['vertices'], poseErrorMm=errors,
               indexBase=0, indexSpace='triangle within material', parts=list(parts.values()),
               fittedPanel=panel_config(parts.values()), layers=summary)
    report.write_text(json.dumps(doc, ensure_ascii=False, separators=(',', ':'))+'\n', encoding='utf8')
    print(target, report, 'maximum pose error mm', max(errors.values()), flush=True)


if __name__ == '__main__':
    main()
