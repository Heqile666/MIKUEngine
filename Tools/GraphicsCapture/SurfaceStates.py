"""Translate captured portable pipeline state into optional model surface state."""
COMPARE = {0: 'never', 1: 'always', 2: 'less', 3: 'lessOrEqual', 4: 'greater',
           5: 'greaterOrEqual', 6: 'equal', 7: 'notEqual'}
STENCIL = {0: 'keep', 1: 'zero', 2: 'replace', 3: 'increaseClamp', 4: 'decreaseClamp',
           5: 'invert', 6: 'increaseWrap', 7: 'decreaseWrap'}
BLEND_FACTOR = {0: 'zero', 1: 'one', 2: 'srcColor', 3: 'oneMinusSrcColor',
                4: 'dstColor', 5: 'oneMinusDstColor', 6: 'srcAlpha', 7: 'oneMinusSrcAlpha',
                8: 'dstAlpha', 9: 'oneMinusDstAlpha'}
BLEND_OP = {0: 'add', 1: 'subtract', 2: 'reverseSubtract', 3: 'min', 4: 'max'}


def captured_surface_state(bindings, depth_prepass, prepass_reference=None, sort_priority=0):
    source = bindings['depthStencil']
    result = {'depthPrepass': depth_prepass, 'depthCompare': COMPARE[source['depthFunction']],
              'depthWrite': source['depthWriteEnable']}
    if bindings.get('colorBlend'):
        blend = bindings['colorBlend'][0]
        if blend.get('logicOperationEnabled'):
            raise ValueError('Logic operations are not supported by the surface importer')
        result['blend'] = {'enabled': blend['enabled'], 'writeMask': blend['writeMask']}
        for target, field in [('color', 'colorBlend'), ('alpha', 'alphaBlend')]:
            equation = blend[field]
            result['blend'][target] = {'source': BLEND_FACTOR[equation['source']],
                'destination': BLEND_FACTOR[equation['destination']], 'operation': BLEND_OP[equation['operation']]}
    if not source['depthTestEnable']:
        result['depthCompare'] = 'always'
    if prepass_reference is not None:
        result['prepassStencilReference'] = prepass_reference
    if sort_priority:
        result['translucencySortPriority'] = sort_priority
    if source['stencilTestEnable']:
        front, back = source['frontFace'], source['backFace']
        if front != back:
            raise ValueError('This surface importer requires matching front/back stencil state')
        result['stencil'] = {'reference': front['reference'], 'compare': COMPARE[front['function']],
                             'readMask': front['compareMask'], 'writeMask': front['writeMask'],
                             'pass': STENCIL[front['passOperation']], 'fail': STENCIL[front['failOperation']],
                             'depthFail': STENCIL[front['depthFailOperation']]}
    return result


def captured_prepass_state(bindings, normal_target=3):
    state = captured_surface_state(bindings, True)
    mask = bindings['colorBlend'][normal_target]['writeMask']
    if mask not in (0, 15):
        raise ValueError('Partial normal writes are not supported by the scene normal interface')
    result = {name: state[name] for name in ('depthCompare', 'depthWrite', 'stencil') if name in state}
    result['normalWrite'] = mask == 15
    return result
