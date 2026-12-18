"""Convert a flat v4 or streaming v5 map into a separate entity map."""
import argparse
import json
from pathlib import Path


def convert(document):
    streaming = 'streamingLevels' in document
    if document.get('version') != (5 if streaming else 4):
        raise ValueError('Expected a v4 map or a v5 map with streamingLevels')
    level = document['persistentLevel']
    if 'entities' in level:
        raise ValueError('The level already has an entities array')
    entities = level.pop('actors')
    if not isinstance(entities, list):
        raise ValueError('Invalid actors array')
    # Keep array order. Parent and active camera indices refer to this order.
    for entity in entities:
        components = entity['components']
        for key in ('staticMesh', 'skeletalMesh'):
            mesh = components.get(key, {})
            if 'particleEmitter' in mesh:
                if 'particleEmitter' in components:
                    raise ValueError('Multiple particle emitters on one entity')
                components['particleEmitter'] = mesh.pop('particleEmitter')
    level['entities'] = entities
    document['version'] = 7 if streaming else 6
    return document


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path, help='New map path, must not exist')
    args = parser.parse_args()
    try:
        data = convert(json.loads(args.source.read_text(encoding='utf-8-sig')))
        text = json.dumps(data, indent=2, ensure_ascii=False, allow_nan=False)
        with args.destination.open('x', encoding='utf-8', newline='\n') as output:
            output.write(text + '\n')
    except (OSError, ValueError, KeyError, TypeError, AttributeError) as error:
        parser.error(str(error))


if __name__ == '__main__':
    main()
