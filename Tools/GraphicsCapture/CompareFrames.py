"""Compare equal-size renderer outputs without rescaling or color normalization."""
import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageOps


def compare(reference, actual, output, flip_reference_y=False):
    expected = Image.open(reference).convert('RGB')
    if flip_reference_y:
        expected = ImageOps.flip(expected)
    rendered = Image.open(actual).convert('RGB')
    if expected.size != rendered.size:
        raise ValueError('Different render extents: {} versus {}'.format(expected.size, rendered.size))
    difference = np.abs(np.asarray(expected, dtype=np.float32) - np.asarray(rendered, dtype=np.float32))
    largest = difference.max(axis=2)
    report = {
        'reference': str(reference), 'actual': str(actual), 'extent': list(expected.size),
        'referenceSha256': hashlib.sha256(reference.read_bytes()).hexdigest(),
        'actualSha256': hashlib.sha256(actual.read_bytes()).hexdigest(),
        'referenceFlippedY': flip_reference_y,
        'meanAbsoluteError8Bit': float(difference.mean()),
        'rootMeanSquaredError8Bit': float(np.sqrt((difference * difference).mean())),
        'percentWithin2Levels': float((largest <= 2).mean() * 100),
        'percentWithin8Levels': float((largest <= 8).mean() * 100),
        'maximumChannelError95thPercentile': float(np.percentile(largest, 95)),
    }
    output.mkdir(parents=True, exist_ok=True)
    (output / 'comparison.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    heat = Image.fromarray(np.clip(difference * 4, 0, 255).astype(np.uint8))
    heat.save(output / 'difference-times-four.png')
    panels = []
    for panel in (expected, rendered, heat):
        panel.thumbnail((960, 540))
        panels.append(panel)
    overview = Image.new('RGB', (960, 1620))
    for index, panel in enumerate(panels):
        overview.paste(panel, (0, index * 540))
    overview.save(output / 'comparison.jpg')
    print(json.dumps(report))
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('reference', type=Path)
    parser.add_argument('actual', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--flip-reference-y', action='store_true')
    arguments = parser.parse_args()
    compare(arguments.reference.resolve(), arguments.actual.resolve(), arguments.output.resolve(), arguments.flip_reference_y)
