"""Fold immutable capture constants without changing shader calculations or live resources."""
import argparse
from ConversionFiles import work_directory
from pathlib import Path
import re


ARRAY = re.compile(r"static const (\w+) (\w+)\[(\d+)\]\s*=\s*\{")


def bracket_end(source, start, opening, closing):
    depth = 1
    cursor = start
    while depth:
        if cursor == len(source):
            raise ValueError('Unclosed initializer or index')
        depth += (source[cursor] == opening) - (source[cursor] == closing)
        cursor += 1
    return cursor


def elements(body):
    result, first, braces, parentheses = [], 0, 0, 0
    for index, char in enumerate(body):
        braces += (char == '{') - (char == '}')
        parentheses += (char == '(') - (char == ')')
        if char == ',' and braces == 0 and parentheses == 0:
            result.append(body[first:index].strip())
            first = index + 1
    if body[first:].strip():
        result.append(body[first:].strip())
    return result


def fold(source):
    setup_entry = re.search(r'(?:float4 EvaluateSourceSurface|SPIRV_Cross_Output main)\(', source)
    if setup_entry:
        setup = source[setup_entry.end():].split('frag_main();', 1)[0]
        for name, value in re.findall(r'\b(\w+)\s*=\s*(\d+u);', setup):
            assignments = re.findall(r'\b' + re.escape(name) + r'\s*=(?!=)', source)
            if len(assignments) == 1 and re.search(r'\bstatic uint ' + re.escape(name) + r'\s*;', source):
                source = re.sub(r'(\b\w+\[\s*)' + re.escape(name) + r'(\s*\])', r'\g<1>' + value + r'\2', source)
    cursor = 0
    while True:
        match = ARRAY.search(source, cursor)
        if not match:
            return source
        kind, name, count = match[1], match[2], int(match[3])
        end = bracket_end(source, match.end(), '{', '}')
        terminator = re.match(r'\s*;', source[end:])
        if not terminator:
            raise ValueError('Array initializer has no terminator: ' + name)
        end += terminator.end()
        outside = source[:match.start()] + source[end:]
        uses = list(re.finditer(r'\b' + re.escape(name) + r'\[\s*(\d+)u?\s*\]', outside))
        occurrences = list(re.finditer(r'\b' + re.escape(name) + r'\b', outside))
        if len(uses) != len(occurrences):
            cursor = end
            continue
        if not uses:
            source = outside
            cursor = match.start()
            continue
        values = elements(source[match.end():end - terminator.end() - 1])
        if len(values) != count:
            raise ValueError('Incorrect array initializer count for ' + name)
        indices = sorted({int(use[1]) for use in uses})
        if indices[-1] >= count:
            raise ValueError('Constant index is outside ' + name)
        declarations = '\n'.join('static const {} {}_Element{} = {};'.format(kind, name, index, values[index]) for index in indices)
        replacement = re.compile(r'\b' + re.escape(name) + r'\[\s*(\d+)u?\s*\]')
        before = replacement.sub(lambda item: name + '_Element' + item[1], source[:match.start()])
        after = replacement.sub(lambda item: name + '_Element' + item[1], source[end:])
        source = before + declarations + after
        cursor = len(before) + len(declarations)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path)
    parser.add_argument('--backup', required=True, type=Path)
    args = parser.parse_args()
    args.directory = work_directory(args.directory)
    args.backup = work_directory(args.backup)
    changes = []
    for file in sorted(args.directory.rglob('Generated/*.hlsli')):
        work_directory(file)
        source = file.read_text(encoding='utf-8')
        optimized = fold(source)
        if optimized != source:
            changes.append((file, source, optimized))
    for file, source, optimized in changes:
        backup = args.backup / file.relative_to(args.directory)
        backup.parent.mkdir(parents=True, exist_ok=True)
        backup.write_text(source, encoding='utf-8')
        file.write_text(optimized, encoding='utf-8')
        print('{}: {:.1f} -> {:.1f} KiB'.format(file.stem, len(source)/1024, len(optimized)/1024))


if __name__ == '__main__':
    main()
