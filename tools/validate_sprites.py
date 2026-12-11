#!/usr/bin/env python3
"""Validate the canonical Blender sprite set (requires Pillow)."""
from pathlib import Path
import argparse
import hashlib

from PIL import Image

PERSONALITIES = ('taxi', 'cuoco', 'promemoria', 'parrucchiere', 'tabacchino')


def validate(root, reference=None):
    expected = {Path(name) / f'frame_{frame:02}.png'
                for name in PERSONALITIES for frame in range(24)}
    actual = {path.relative_to(root) for path in root.rglob('*.png')}
    if actual != expected:
        raise ValueError(f'Unexpected PNG set: missing={expected - actual}, extra={actual - expected}')
    total = 0
    for relative in sorted(expected):
        path = root / relative
        with Image.open(path) as image:
            image.load()  # Decode every pixel, including PNG CRC checks.
            if image.format != 'PNG' or image.mode != 'RGBA' or image.size != (466, 466):
                raise ValueError(f'Expected 466x466 RGBA PNG: {path}')
            alpha = image.getchannel('A')
            bounds = alpha.getbbox()
            if alpha.getextrema() != (0, 255) or not bounds:
                raise ValueError(f'Expected visible sprite with transparent background: {path}')
            if bounds[0] <= 0 or bounds[1] <= 0 or bounds[2] >= 466 or bounds[3] >= 466:
                raise ValueError(f'Sprite touches canvas edge: {path}, {bounds}')
        data = path.read_bytes()
        total += len(data)
        if reference and hashlib.sha256(data).digest() != hashlib.sha256((reference / relative).read_bytes()).digest():
            raise ValueError(f'Export differs: {relative}')
    print(f'PASS: 120 RGBA 466x466 PNGs, 24 per personality; transparent margins; {total} bytes')
    if reference:
        print('PASS: all 120 files match Blender export SHA-256')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', nargs='?', type=Path,
                        default=Path(__file__).resolve().parents[1] / 'shared/assets/sprites')
    parser.add_argument('--reference', type=Path)
    args = parser.parse_args()
    validate(args.root, args.reference)
