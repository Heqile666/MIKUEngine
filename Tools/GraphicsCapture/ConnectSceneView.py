"""Map captured view declarations to the current renderer view, using an imported coordinate basis."""
import re

import numpy as np
from ConnectSceneLights import float_words, replace_access
from OptimizeShaderConstants import bracket_end


def replace_field(source, prefix, field, value, kind='float4'):
    pattern = r'static const ' + kind + ' ' + re.escape(prefix) + r'_m' + str(field) + r' = .*?;'
    return re.sub(pattern, '#define {}_m{} ({})'.format(prefix, field, value), source)


def connect_program(source, wrapper, rig):
    original = source
    if rig.get('sourceShadowTransform'):
        for match in reversed(list(re.finditer(r'static const float4x4 (\w+)_m13\[(\d+)\] = \{', source))):
            end = bracket_end(source, match.end(), '{', '}')
            values = float_words(source[match.end():end-1])
            if len(values) < 16 or not np.allclose(values[:16].reshape(4, 4), rig['sourceShadowTransform'], atol=1e-6):
                continue
            prefix = match[1]
            for field, kind, function in ((13, 'float4x4', 'SourcePrimaryShadowTransform'), (14, 'float4', 'SourcePrimaryShadowBias'),
                                          (15, 'float4', 'SourcePrimaryShadowDirection'), (16, 'float4', 'SourcePrimaryShadowRect')):
                declaration = re.search(r'static const ' + kind + ' ' + re.escape(prefix) + r'_m' + str(field) + r'\[\d+\] = \{', source)
                if declaration:
                    end = bracket_end(source, declaration.end(), '{', '}')
                    end += re.match(r'\s*;', source[end:]).end()
                    source = source[:declaration.start()] + source[end:]
                    source = replace_access(source, prefix + '_m' + str(field), function)
            source = replace_field(source, prefix, 24, 'SourceShadowAtlasSize()')
    cameras = []
    for prefix in re.findall(r'static const float4x4 (\w+)_m0 =', source):
        if re.search(r'static const float4 ' + re.escape(prefix) + r'_m11 =', source) and all(
                re.search(r'static const float4x4 ' + re.escape(prefix) + r'_m' + str(field) + ' =', source) for field in (1, 2, 3)):
            cameras.append(prefix)
    frames = []
    for prefix, literal in re.findall(r'static const float4 (\w+)_m0 = float4\((.*?)\);', source):
        values = float_words(literal)
        if len(values) == 4 and min(values[:2]) > 32 and np.allclose(values[:2] * values[2:], 1, atol=1e-6):
            frames.append(prefix)
    if not cameras and not frames and source == original:
        return source, wrapper

    for prefix in cameras:
        # Relative world positions must follow the current camera, including for extra mesh layers.
        relative = set(re.findall(r'\b(\w+) \+ ' + re.escape(prefix) + r'_m11\.xyz', source))
        for name in relative:
            world = re.compile(r'\b' + re.escape(name) + r' = mul\(sourceFromWorld, float4\(input.worldPosition, 1.0\)\)\.xyz;')
            source = world.sub(name + ' = SourceRelativeWorldPosition(input.worldPosition);', source)
            reference = re.compile(r'\b' + re.escape(name) + r' = (input\.custom\[\d+\]\.xyz);')
            source = reference.sub(lambda item: name + ' = SourceRelativeReferencePosition(' + item[1] + ');', source)
            # The source packs unjittered clip X/Y/W into motion and scene-input varyings.
            for varying in set(re.findall(r'\b(\w+)\.xy / max\(\1\.z,', source)):
                assignment = re.compile(r'\b' + re.escape(varying) + r' = input\.custom\[\d+\]\.xyz;')
                source = assignment.sub(varying + ' = mul(SourceRelativeToClip(false), float4(' + name + ', 1)).xyw;', source)
        fields = {0: 'SourceWorldToView()', 1: 'SourceViewToWorld()', 2: 'SourceViewToClip()', 3: 'SourceClipToView()',
                  4: 'SourceWorldToClip(true)', 5: 'SourceRelativeToClip(true)', 6: 'SourceClipToWorld(true)',
                  7: 'SourceWorldToClip(false)', 8: 'SourceRelativeToClip(false)', 9: 'SourceClipToWorld(false)',
                  12: 'SourceWorldToClip(false)'}
        for field, value in fields.items():
            source = replace_field(source, prefix, field, value, 'float4x4')
        source = replace_field(source, prefix, 11, 'float4(SourceCameraPosition(), 0)')

    for prefix in frames:
        for field in (0, 1):
            source = replace_field(source, prefix, field, 'GetViewUniforms().viewportSize')
        source = replace_field(source, prefix, 2, 'SourceLinearDepthParameters()')
        source = replace_field(source, prefix, 3, 'SourceNearFarParameters()')
        source = replace_field(source, prefix, 4, 'float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0)')
        source = replace_field(source, prefix, 5, 'float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw)')
        source = replace_field(source, prefix, 9, 'GetViewUniforms().temporalJitter')
        # Preserve exposure and other frame controls while replacing aspect and depth scale.
        for field, components in {8: ('y', 'GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x'),
                                  20: ('z', 'GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y')}.items():
            declaration = re.search(r'static const float4 ' + re.escape(prefix) + r'_m' + str(field) + r' = (.*?);', source)
            if declaration:
                value = declaration[1]
                name = prefix + '_m' + str(field)
                source = source[:declaration.start()] + 'float4 {}_Value() {{ float4 result = {}; result.{} = {}; return result; }}\n#define {} ({}_Value())'.format(
                    name, value, components[0], components[1], name, name) + source[declaration.end():]

    matrices = {'SOURCE_ABSOLUTE_FROM_PROJECT': np.array(rig['sourceWorldFromProject']),
                'PROJECT_FROM_SOURCE_REFERENCE': np.array(rig['projectFromSourceReference'])}
    matrices['PROJECT_FROM_SOURCE_ABSOLUTE'] = np.linalg.inv(matrices['SOURCE_ABSOLUTE_FROM_PROJECT'])
    if 'SourceBridge/SceneView.hlsli' in wrapper:
        return source, wrapper
    defines = '#define SOURCE_SHADOW_GROUP_TAG {}u\n'.format(rig.get('shadowGroupTag', 0))
    for name, matrix in matrices.items():
        if matrix.shape != (4, 4) or not np.isfinite(matrix).all():
            raise ValueError('Expected a finite source view coordinate transform')
        defines += '#define {} float4x4({})\n'.format(name, ', '.join('{:.12g}'.format(value) for value in matrix.flat))
    include = next((line for line in wrapper.splitlines() if 'SourceBridge/SceneInputs.hlsli' in line), None)
    if not include:
        raise ValueError('Missing live scene bridge')
    wrapper = defines + wrapper.replace(include, include + '\n' + include.replace('SceneInputs.hlsli', 'SceneView.hlsli'))
    return source, wrapper
