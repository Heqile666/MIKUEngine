"""Preserve captured float varyings in optional glTF custom attribute streams."""
import json
import numpy as np


def read_vertex_varying(export, event, varying, components):
    folder = export / 'Meshes' / ('EID_{}'.format(event))
    bundle = json.loads((folder / 'bundle.json').read_text(encoding='utf-8-sig'))['mesh']
    attribute = next((value for value in bundle['postVSLayout'] if value['name'] == varying), None)
    if (not attribute or attribute['type'] != 'VarType.Float' or attribute['componentBytes'] != 4
            or attribute['components'] != components):
        raise ValueError(f'Event {event} requires float{components} varying {varying}')
    raw = (folder / 'postvs_vertices.bin').read_bytes()
    values = np.ndarray((len(raw) // bundle['postVSStride'], components), dtype='<f4', buffer=raw,
                        offset=attribute['offset'], strides=(bundle['postVSStride'], 4))[bundle['sourceVertexIndices']].copy()
    if not np.isfinite(values).all():
        raise ValueError(f'Non-finite varying {varying} in event {event}')
    return values


def append_vertex_uv(export, event, varying, mesh, binary, primitive_index):
    values = read_vertex_varying(export, event, varying, 2)
    binary.extend(b'\0' * (-len(binary) % 4))
    view = len(mesh['bufferViews'])
    mesh['bufferViews'].append({'buffer': 0, 'byteOffset': len(binary), 'byteLength': values.nbytes, 'target': 34962})
    accessor = len(mesh['accessors'])
    mesh['accessors'].append({'bufferView': view, 'componentType': 5126, 'count': len(values), 'type': 'VEC2'})
    mesh['meshes'][0]['primitives'][primitive_index]['attributes']['TEXCOORD_0'] = accessor
    binary.extend(values.tobytes())


def append_custom_attributes(export, event, attributes, mesh, binary, primitive_index):
    if len(attributes) > 8:
        raise ValueError('The mesh surface interface supports at most eight custom float4 channels')
    folder = export / 'Meshes' / ('EID_{}'.format(event))
    bundle = json.loads((folder / 'bundle.json').read_text(encoding='utf-8-sig'))['mesh']
    raw = (folder / 'postvs_vertices.bin').read_bytes()
    stride = bundle['postVSStride']
    selection = json.loads((export / 'selection.json').read_text(encoding='utf-8-sig'))
    choice = next(item for item in selection['draws'] if item['event'] == event)
    overrides = choice.get('postVSOverrides', {})
    for channel, varying in enumerate(attributes):
        attribute = next(value for value in bundle['postVSLayout'] if value['name'] == varying)
        if attribute['type'] != 'VarType.Float' or attribute['componentBytes'] != 4:
            raise ValueError('Custom mesh attributes must be floating-point varyings')
        packed = np.ndarray((len(raw) // stride, attribute['components']), dtype='<f4', buffer=raw,
                            offset=attribute['offset'], strides=(stride, 4))[bundle['sourceVertexIndices']]
        if not np.isfinite(packed).all():
            raise ValueError('Non-finite custom mesh attribute: ' + varying)
        values = np.zeros((len(packed), 4), dtype='<f4')
        values[:, :attribute['components']] = packed
        if varying in overrides:
            override = overrides[varying]
            if not override.get('evidence'):
                raise ValueError('A post-VS correction requires source shader-debug evidence')
            corrected = np.asarray(override['value'], dtype='<f4')
            if corrected.shape != (attribute['components'],) or not np.isfinite(corrected).all():
                raise ValueError('Invalid post-VS correction: ' + varying)
            values[:, :attribute['components']] = corrected
        binary.extend(b'\0' * (-len(binary) % 4))
        view = len(mesh['bufferViews'])
        mesh['bufferViews'].append({'buffer': 0, 'byteOffset': len(binary), 'byteLength': values.nbytes, 'target': 34962})
        accessor = len(mesh['accessors'])
        mesh['accessors'].append({'bufferView': view, 'componentType': 5126, 'count': len(values), 'type': 'VEC4'})
        mesh['meshes'][0]['primitives'][primitive_index]['attributes']['_CUSTOM' + str(channel)] = accessor
        binary.extend(values.tobytes())
