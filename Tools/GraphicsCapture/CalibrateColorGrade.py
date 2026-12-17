"""Offline calibration of a continuous LogC color response for StudioGrade.hlsli.

Only color coordinates enter the fit. There are no image coordinates, scene images,
or captured texture reads in the resulting shader. Requires NumPy and SciPy.
"""
import argparse
from ConversionFiles import work_directory
import os
from pathlib import Path
import struct

os.environ['OPENBLAS_NUM_THREADS'] = '1'
os.environ['OMP_NUM_THREADS'] = '1'
import numpy as np


WIDTHS = (15, 24, 20, 16, 3)
SEED = 211


def read_swatches(path):
    """Read a DX10 RGBA16F calibration strip with blue slices along X."""
    data = path.read_bytes()
    if (len(data) != 148 + 32**3 * 8 or data[:4] != b'DDS ' or data[84:88] != b'DX10'
            or struct.unpack_from('<II', data, 12) != (32, 1024) or struct.unpack_from('<I', data, 128)[0] != 10):
        raise ValueError('Expected one 1024 x 32 RGBA16F DDS calibration strip')
    strip = np.frombuffer(data, '<f2', offset=148).reshape(32, 32, 32, 4)
    rgb = strip.transpose(2, 0, 1, 3)[:, :, :, :3].reshape(-1, 3).astype('d')
    if not np.all(np.isfinite(rgb)) or np.min(rgb) < 0 or np.max(rgb) > 1:
        raise ValueError('Calibration values must be finite linear display RGB in [0, 1]')
    return rgb


def color_basis(coords):
    # Match the smooth toe, shoulder, and midtone transitions in the runtime shader.
    s = (coords - 12) / 6.0
    features = np.hstack([s, np.tanh(s), np.tanh(2*s - 1), np.tanh(3*s - 3.6), np.tanh(6*s - 3)])
    film = 0.5 * (1 + np.tanh(1.64*s - 0.58))
    return features, film


def evaluate(parameters, features):
    from scipy.special import expit
    activations, matrices, derivatives = [features], [], []
    offset = 0
    for inputs, outputs in zip(WIDTHS, WIDTHS[1:]):
        matrix = parameters[offset:offset+inputs*outputs].reshape(inputs, outputs)
        offset += inputs * outputs
        z = activations[-1] @ matrix + parameters[offset:offset+outputs]
        offset += outputs
        matrices.append(matrix)
        if outputs != 3:
            sigmoid = expit(z)
            activation = z * sigmoid
            derivatives.append(sigmoid + activation * (1 - sigmoid))
            activations.append(activation)
    return z, activations, matrices, derivatives


def objective(parameters, features, target, low, high, weight):
    prediction, activations, matrices, derivatives = evaluate(parameters, features)
    error = prediction - target
    # Ignore the part already clipped to display black or white.
    error[((error < 0) & low) | ((error > 0) & high)] = 0
    loss = (error * error * weight).sum() * 0.5 + 1e-7 * (parameters @ parameters)
    gradient = error * weight
    parts = []
    for k in range(len(matrices) - 1, -1, -1):
        parts.extend([gradient.sum(0), (activations[k].T @ gradient).ravel()])
        if k:
            gradient = (gradient @ matrices[k].T) * derivatives[k - 1]
    return loss, np.concatenate(parts[::-1]) + 2e-7 * parameters


def calibrate(swatches, iterations=None):
    from scipy.optimize import minimize
    coords = np.moveaxis(np.indices((32, 32, 32)), 0, -1).reshape(-1, 3)
    features, film = color_basis(coords)
    target = (np.sqrt(swatches + 0.0025) - 0.05 - film) / 0.18
    low, high = swatches == 0, swatches >= 0.9999
    minimum, maximum = coords.min(1), coords.max(1)
    spread = maximum - minimum
    # Balance midtones and near-neutral colors against the large HDR highlight volume.
    phases = ([(2100, 1050), (3400, 1600), (5400, 2400), (8300, 2600)], [(5300, 2900), (9400, 2900)])
    for refine, steps in enumerate(phases):
        rng = np.random.default_rng(SEED)
        held_out = (rng.random(len(coords)) < 0.2) & (spread > 2)
        if not refine:
            initial = []
            for a, b in zip(WIDTHS, WIDTHS[1:]):
                initial.extend([rng.normal(0, np.sqrt(1.7/a), (a, b)), rng.normal(0, 0.35, (1, b))])
            initial[-2] *= 0.15
            initial[-1][:] = 0
            parameters = np.concatenate([x.ravel() for x in initial])
        weights = np.ones((len(coords), 1))
        weights[maximum <= 20] *= 5
        weights[spread <= 3] *= 4
        weights[spread == 0] *= 3
        weights[minimum < 2] *= 0.22 if refine else 0.06
        weights[(spread <= 2) & (minimum >= 6) & (maximum <= 20)] *= 15
        weights[(spread <= 1) & (minimum >= 11) & (maximum <= 18)] *= 12
        weights[(maximum >= 21) & (maximum <= 24)] *= 0.5
        weights[maximum > 24] *= 0.28 if refine else 0.08
        probability = weights[~held_out, 0] ** 0.75
        probability /= sum(probability)
        for count, limit in steps:
            ids = rng.choice(np.where(~held_out)[0], size=count, replace=False, p=probability)
            weight = weights[ids] ** (0.91 if refine else 0.68)
            result = minimize(objective, parameters, args=(features[ids], target[ids], low[ids], high[ids], weight),
                              method='L-BFGS-B', jac=True, options=dict(maxcor=48, maxiter=iterations or limit,
                                                                    ftol=1e-13, gtol=1e-10))
            if not np.isfinite(result.fun) or result.status not in (0, 1):
                raise ValueError(result.message)
            parameters = result.x
    response = film + 0.18 * evaluate(parameters, features)[0]
    predicted = np.clip((np.maximum(response, 0) + 0.05)**2 - 0.0025, 0, 1)

    def srgb(rgb):
        return np.where(rgb < 0.0031308, 12.92*rgb, 1.055*rgb**(1/2.4) - 0.055)

    mae = np.abs(srgb(predicted[held_out]) - srgb(swatches[held_out])).mean() * 255
    print(f'{np.sum(held_out)} held-out colors, sRGB MAE {mae:.4f} / 255')
    return parameters


def generate(parameters):
    """Export just the fitted weights. StudioGrade.hlsli owns the evaluation code."""
    lines = ['// Fitted residual in log RGB. Groups of four channels use row vectors.',
             '// Network widths are 15, 24, 20, 16 and 3. Each group starts with its bias.']

    def array(name, kind, blocks):
        lines.extend(['', f'static const {kind} Grade{name}[{len(blocks)}] =', '{'])
        separator = ',\n' + ' ' * (len(kind) + 5)
        for index, block in enumerate(blocks):
            values = separator.join(', '.join(format(x, '.9g') for x in row) for row in np.atleast_2d(block))
            comma = ',' if index + 1 < len(blocks) else ''
            lines.append(f'    {kind}({values}){comma}')
        lines.append('};')

    offset = 0
    for name, inputs, outputs in zip(('Input', 'Hidden', 'Output', 'Residual'), WIDTHS, WIDTHS[1:]):
        matrix = parameters[offset:offset + inputs * outputs].reshape(inputs, outputs)
        offset += inputs * outputs
        bias = parameters[offset:offset + outputs]
        offset += outputs
        rows = 3 if inputs == 15 else 4
        cols = 3 if outputs == 3 else 4
        array(name + 'Bias', f'float{cols}', [bias[j:j+cols] for j in range(0, outputs, cols)])
        array(name + 'Weights', f'float{rows}x{cols}',
              [matrix[i:i+rows, j:j+cols] for j in range(0, outputs, cols) for i in range(0, inputs, rows)])
    return '\n'.join(lines) + '\n'


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('reference', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    if args.output.suffix != '.hlsli':
        parser.error('Expected .hlsli output')
    work_directory(args.output).write_text(generate(calibrate(read_swatches(args.reference))), encoding='utf-8', newline='\n')
