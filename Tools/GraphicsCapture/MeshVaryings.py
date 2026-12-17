"""Bake selected post-VS values into named, mesh-local glTF attributes."""
import json
import re
import numpy as np


def mesh_values(semantic, values, space, node, source, operation=None):
    """Convert captured values to mesh space. Only the recipe assigns geometric meaning to a custom stream."""
    if values.ndim != 2 or not 1 <= values.shape[1] <= 4:
        raise ValueError('Expected a scalar or vector attribute: ' + semantic)
    if semantic.startswith('_'):
        if (not re.fullmatch(r'_[A-Za-z][A-Za-z0-9_]*', semantic) or
                re.fullmatch(r'_custom[0-9]+', semantic, re.IGNORECASE) or semantic.startswith('_MIKU_SDEF_')):
            raise ValueError('Invalid named vertex attribute: ' + semantic)
        if operation is None and space == 'local':
            return values
        if operation != 'positionDelta':
            raise ValueError('Expected an explicit positionDelta operation for ' + semantic)
    elif operation is not None or semantic not in ('NORMAL', 'TANGENT', 'COLOR_0', 'TEXCOORD_0', 'TEXCOORD_1'):
        raise ValueError('Unsupported vertex semantic or operation: ' + semantic)
    if semantic.startswith('TEXCOORD_'):
        if values.shape[1] != 2 or space != 'local':
            raise ValueError('Expected float2 UVs')
        return values
    if semantic == 'COLOR_0':
        if values.shape[1] not in (3, 4) or space != 'local':
            raise ValueError('Expected RGB or RGBA colors')
        return values
    if values.shape[1] < 3:
        raise ValueError('Expected at least three components for ' + semantic)
    if space == 'studio':
        transform = np.linalg.inv(np.asarray(source['sourceWorldFromProject']) @ node)
    elif space == 'reference':
        if operation == 'positionDelta' and np.array_equal(node, source['basis']):
            return values[:, :3].copy()
        transform = np.linalg.solve(node, np.asarray(source['basis']))
    elif space == 'local':
        transform = np.eye(4)
    else:
        raise ValueError('Invalid vertex coordinate space: ' + space)
    linear = transform[:3, :3]
    xyz = values[:, :3]
    if operation == 'positionDelta':
        return xyz @ linear.T + transform[:3, 3]
    axis = xyz @ (np.linalg.inv(linear) if semantic == 'NORMAL' else linear.T)
    lengths = np.linalg.norm(axis, axis=1, keepdims=True)
    if (lengths <= 1e-12).any():
        raise ValueError('Degenerate vertex frame: ' + semantic)
    axis /= lengths
    if semantic == 'NORMAL':
        return axis
    if values.shape[1] != 4:
        raise ValueError('Expected a signed tangent')
    signs = np.where(values[:, 3] < 0, -1, 1) * np.sign(np.linalg.det(linear))
    return np.column_stack((axis, signs))


def mesh_positions(mesh, binary, target, count):
    if 'POSITION' not in target:
        raise ValueError('Missing mesh positions')
    position = mesh['accessors'][target['POSITION']]
    view = mesh['bufferViews'][position['bufferView']]
    stride = view.get('byteStride', 12)
    offset = position.get('byteOffset', 0)
    if (position['componentType'] != 5126 or position['type'] != 'VEC3' or position['count'] != count
            or not count or stride < 12 or offset + (count - 1) * stride + 12 > view.get('byteLength', len(binary))):
        raise ValueError('Expected matching float3 mesh positions')
    return np.ndarray((count, 3), dtype='<f4', buffer=binary,
                      offset=view.get('byteOffset', 0) + offset, strides=(stride, 4))


def append_vertex_inputs(export, event, attributes, mesh, binary, index, inputs, node, source):
    if not inputs:
        return
    folder = export / 'Meshes' / ('EID_{}'.format(event))
    bundle = json.loads((folder / 'bundle.json').read_text(encoding='utf-8-sig'))['mesh']
    raw = (folder / 'postvs_vertices.bin').read_bytes()
    stride = bundle['postVSStride']
    selection = json.loads((export / 'selection.json').read_text(encoding='utf-8-sig'))
    choice = next(item for item in selection['draws'] if item['event'] == event)
    overrides = choice.get('postVSOverrides', {})
    layout = {entry['name']: entry for entry in bundle['postVSLayout']}
    target = mesh['meshes'][0]['primitives'][index]['attributes']
    # Resolve positions first, even when an earlier rule requests their delta.
    for semantic, rule in sorted(inputs.items(), key=lambda item: item[0] != 'POSITION'):
        if semantic in target and semantic != 'POSITION':
            raise ValueError('Duplicate vertex input: ' + semantic)
        varying = rule['source']
        if isinstance(varying, int):
            if not 0 <= varying < len(attributes):
                raise ValueError('Missing source varying for ' + semantic)
            varying = attributes[varying]
        attribute = layout.get(varying)
        if not attribute or attribute['type'] != 'VarType.Float' or attribute['componentBytes'] != 4:
            raise ValueError('Expected a float varying for ' + semantic)
        width = attribute['components']
        packed = np.ndarray((len(raw) // stride, width), dtype='<f4', buffer=raw,
                            offset=attribute['offset'], strides=(stride, 4))[bundle['sourceVertexIndices']]
        if varying in overrides:
            override = overrides[varying]
            if not override.get('evidence'):
                raise ValueError('A post-VS correction requires source shader-debug evidence')
            corrected = np.asarray(override['value'], dtype='<f4')
            if corrected.shape != (width,) or not np.isfinite(corrected).all():
                raise ValueError('Invalid post-VS correction: ' + varying)
            packed[:] = corrected
        if 'components' in rule:
            components = rule['components']
            if (not isinstance(components, list) or not 1 <= len(components) <= 4 or
                    any(type(i) is not int or i < 0 or i >= width for i in components)):
                raise ValueError('Invalid source components for ' + semantic)
            packed = packed[:, components]
        operation = rule.get('operation')
        if semantic == 'POSITION':
            if (operation is not None or rule.get('space') != 'reference' or packed.shape[1] != 3
                    or not np.isfinite(packed).all() or not np.array_equal(node, source['basis'])):
                raise ValueError('Expected finite float3 positions in reference space')
            mesh_positions(mesh, binary, target, len(packed))[:] = packed
            accessor = mesh['accessors'][target['POSITION']]
            accessor['min'] = packed.min(axis=0).tolist()
            accessor['max'] = packed.max(axis=0).tolist()
            continue
        values = mesh_values(semantic, packed, rule.get('space', 'local'), node, source, operation)
        values = np.ascontiguousarray(values, dtype='<f4')
        if operation == 'positionDelta':
            values -= mesh_positions(mesh, binary, target, len(values))
        if not np.isfinite(values).all():
            raise ValueError('Non-finite mesh vertex input: ' + semantic)
        binary.extend(b'\0' * (-len(binary) % 4))
        view = len(mesh['bufferViews'])
        mesh['bufferViews'].append({'buffer': 0, 'byteOffset': len(binary), 'byteLength': values.nbytes, 'target': 34962})
        target[semantic] = len(mesh['accessors'])
        mesh['accessors'].append({'bufferView': view, 'componentType': 5126, 'count': len(values),
                                  'type': 'SCALAR' if values.shape[1] == 1 else 'VEC' + str(values.shape[1])})
        binary.extend(values.tobytes())
