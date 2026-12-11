#!/usr/bin/env python3
"""Build opaque native RGB565/LZ4 sprites for the fixed 480px S3 demo.

Original PNGs stay unchanged. All outfits share the same canvas and scale;
Alpha is composited onto the actual flat Home background at build time.
RGB565 is little endian, with no alpha plane or runtime blending.
The 12-byte LVGL v9 compression header precedes the raw LZ4 block.
"""
import argparse
from pathlib import Path
import struct
import re

from PIL import Image
import lz4.block


def fnv1a(data):
    value = 2166136261
    for byte in data:
        value = ((value ^ byte) * 16777619) & 0xFFFFFFFF
    return value


def convert(image, edge, background, bounds):
    image = image.resize((edge, edge), Image.Resampling.LANCZOS).crop(bounds)
    canvas = Image.new('RGBA', image.size, (*background, 255))
    image = Image.alpha_composite(canvas, image)
    color = bytearray()
    for red, green, blue, _ in image.getdata():
        pixel = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3)
        color += struct.pack('<H', pixel)
    return bytes(color)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('target', type=Path)
    args = parser.parse_args()
    # One device profile controls both build-time resampling and GUI placement.
    layout = Path(__file__).resolve().parents[1] / 'main/graphics_layout.h'
    stage_match = re.search(r'^#define\s+FALAFEL_GRAPHICS_STAGE_SIZE\s+(\d+)\s*$',
                            layout.read_text(), re.MULTILINE)
    if not stage_match:
        raise ValueError('Expected literal FALAFEL_GRAPHICS_STAGE_SIZE in graphics_layout.h')
    edge = int(stage_match[1])
    theme = Path(__file__).resolve().parents[3] / 'shared/gui/falafel_gui_internal.h'
    match = re.search(r'^#define\s+FALAFEL_COLOR_SAGE\s+(0x[0-9A-Fa-f]+)\s*$',
                      theme.read_text(), re.MULTILINE)
    if not match:
        raise ValueError('Expected a literal FALAFEL_COLOR_SAGE in shared GUI theme')
    color = int(match[1], 16)
    background = ((color >> 16) & 255, (color >> 8) & 255, color & 255)
    personalities = ('taxi', 'cuoco', 'promemoria', 'parrucchiere', 'tabacchino')
    # Keep one shared crop/placement for every pose/outfit. Only empty alpha
    # margins are removed; the logical canvas and body proportions stay.
    bounds = None
    dimensions = None
    for outfit in personalities:
        for frame in range(24):
            path = args.source / outfit / f'frame_{frame:02}.png'
            with Image.open(path) as image:
                if image.format != 'PNG' or image.mode != 'RGBA':
                    raise ValueError(f'Expected RGBA PNG: {path}')
                if dimensions is not None and image.size != dimensions:
                    raise ValueError(f'Outfit canvases differ: {path}')
                dimensions = image.size
                box = image.resize((edge, edge), Image.Resampling.LANCZOS).getbbox()
            if box is None:
                raise ValueError(f'Empty sprite: {path}')
            bounds = box if bounds is None else (
                min(bounds[0], box[0]), min(bounds[1], box[1]),
                max(bounds[2], box[2]), max(bounds[3], box[3]))
    bounds = (max(0, bounds[0] - 1), max(0, bounds[1] - 1),
              min(edge, bounds[2] + 1), min(edge, bounds[3] + 1))
    width, height = bounds[2] - bounds[0], bounds[3] - bounds[1]
    lines = ['/* Generated opaque RGB565/LZ4 sprites; do not edit. */',
             '#include "falafel_gui_internal.h"',
             f'#if FALAFEL_COLOR_SAGE != 0x{color:06x}',
             '#error "Regenerate sprites after changing the Home background"', '#endif',
             '#include "graphics_layout.h"',
             f'#if FALAFEL_GRAPHICS_STAGE_SIZE != {edge}',
             '#error "Regenerate sprites after changing the device stage size"', '#endif',
             f'const lv_area_t falafel_asset_bounds = {{{bounds[0]}, {bounds[1]}, {bounds[2]-1}, {bounds[3]-1}}};']
    total = 0
    hashes = []
    for outfit in personalities:
        outfit_hashes = []
        for frame in range(24):
            path = args.source / outfit / f'frame_{frame:02}.png'
            with Image.open(path) as image:
                if image.format != 'PNG' or image.mode != 'RGBA':
                    raise ValueError(f'Expected RGBA PNG: {path}')
                if dimensions is not None and image.size != dimensions:
                    raise ValueError(f'Outfit canvases differ: {path}')
                dimensions = image.size
                raw = convert(image, edge, background, bounds)
            compressed = lz4.block.compress(raw, mode='high_compression',
                                            compression=12, store_size=False)
            assert lz4.block.decompress(compressed, uncompressed_size=len(raw)) == raw
            data = struct.pack('<III', 2, len(compressed), len(raw)) + compressed
            total += len(data)
            outfit_hashes.append(fnv1a(raw))
            lines.append(f'static const uint8_t {outfit}_{frame:02}[] = {{')
            lines.extend(','.join(f'0x{b:02x}' for b in data[i:i+24]) + ','
                         for i in range(0, len(data), 24))
            lines.append('};')
        hashes.append(outfit_hashes)
    lines.append('const lv_image_dsc_t falafel_asset_rotation[FALAFEL_PERSONALITY_COUNT][FALAFEL_ROTATION_FRAME_COUNT] = {')
    for outfit in personalities:
        lines.append('{')
        for frame in range(24):
            lines.extend(['{ .header.magic=LV_IMAGE_HEADER_MAGIC,',
                          '.header.cf=LV_COLOR_FORMAT_RGB565, .header.flags=LV_IMAGE_FLAGS_COMPRESSED,',
                          f'.header.w={width}, .header.h={height}, .header.stride={width * 2},',
                          f'.data_size=sizeof({outfit}_{frame:02}), .data={outfit}_{frame:02} }},'])
        lines.append('},')
    lines.append('};')
    # Host tests verify all output bytes through the real LVGL C decoder.
    # Unreferenced verification data is discarded by the device linker.
    lines.append('const uint32_t falafel_asset_hashes[FALAFEL_PERSONALITY_COUNT][FALAFEL_ROTATION_FRAME_COUNT] = {')
    for outfit_hashes in hashes:
        lines.append('{' + ','.join(f'0x{value:08x}u' for value in outfit_hashes) + '},')
    lines.append('};')
    args.target.write_text('\n'.join(lines) + '\n')
    print(f'Embedded 120 opaque RGB565/LZ4 sprites ({width}x{height} at {bounds[:2]} '
          f'in {edge}px stage, background #{color:06x}): '
          f'{total} flash bytes, {width * height * 2} decoded bytes/frame')


if __name__ == '__main__':
    main()
