#!/usr/bin/env python3
# ctp2-redux: the sprites of the map (units, cities, goods, effects) for
# ctp2-redux-hochskalieren.sh - Linux counterpart of the Ctp2Sprites C#
# class embedded in ctp2-redux-hochskalieren.ps1. The game exports every
# frame as a 32 bit Targa named after the hash of its data (ctp2
# spriteexport:<folder>, alpha 255 copy, 1-254 feathered, 0 transparent,
# shadow alpha 0 with magenta); this reads them back, prepares the color
# and coverage pictures for Real-ESRGAN, and - once upscaled - encodes them
# into one file with an index in the sprite RLE of the game (see
# spriteutils_HDFrame in spriteutils.cpp).
#
# Unlike ctp2_tiles.py's single-pass import, collecting the upscaled sprite
# pictures is split into its own step (collect) from writing the result
# (write), with the accumulated state kept in a small pickle file between
# the two: the caller (the shell script) may run Real-ESRGAN a second time
# over just the frames that came out noisy (see "Failed" below) and collect
# again before the final write.

import argparse
import os
import pickle
import struct
import sys

import ctp2_assets as ca
import ctp2_tiles as ct   # resize_dir: area average down to the chosen scale

try:
    import numpy as _np
except ImportError:
    _np = None

CLEAR, COPY, FEATHER, SHADOW = 0, 1, 2, 3
MASK_SUFFIX = ct.MASK_SUFFIX

# a picture is noise (not a real upscale of the original) above this mean
# difference of its down-sampled-again color to the original's
DIFFERENCE_LIMIT = 20


def _read_tga(path):
    """(width, height, bgra bytes, top row first) of a 32 bit Targa, as
    written by spriteutils_ExportFrame (no color map, no RLE)."""
    with open(path, 'rb') as f:
        t = f.read()
    w, h = struct.unpack_from('<HH', t, 12)
    top_down = bool(t[17] & 0x20)
    row_bytes = w * 4
    bgra = bytearray(w * h * 4)
    for row in range(h):
        y = row if top_down else h - 1 - row
        src = 18 + row * row_bytes
        bgra[y * row_bytes:(y + 1) * row_bytes] = t[src:src + row_bytes]
    return w, h, bytes(bgra)


def _is_shadow(bgra, i):
    return bgra[i * 4 + 3] == 0 and bgra[i * 4] == 255 and bgra[i * 4 + 1] == 0 and bgra[i * 4 + 2] == 255


def export(tga_dir, png_dir):
    """The color image (transparent and shadow filled from the neighbours)
    and the coverage mask for the upscaler; returns the number of frames."""
    n = 0
    for name in os.listdir(tga_dir):
        if not name.lower().endswith('.tga'):
            continue
        w, h, bgra = _read_tga(os.path.join(tga_dir, name))
        rgb = bytearray(w * h * 3)
        mask = bytearray(w * h * 3)
        for i in range(w * h):
            a = bgra[i * 4 + 3]
            if a == 0:
                rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2] = 255, 0, 255
            else:
                rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2] = bgra[i * 4 + 2], bgra[i * 4 + 1], bgra[i * 4]
            mask[i * 3] = mask[i * 3 + 1] = mask[i * 3 + 2] = a
        base = os.path.splitext(name)[0]
        filled = ca.fill_transparent(bytes(rgb), w, h, False)
        ca.save_png(os.path.join(png_dir, base + ".png"), w, h, filled)
        ca.save_png(os.path.join(png_dir, base + MASK_SUFFIX + ".png"), w, h, bytes(mask))
        n += 1
    return n


def _to565(rgb, i):
    r, g, b = rgb[i * 3] >> 3, rgb[i * 3 + 1] >> 2, rgb[i * 3 + 2] >> 3
    p = (r << 11) | (g << 5) | b
    return p if p != 0 else 1   # 0 is the chroma key of the game


def _difference(bgra, fw, fh, up, uw, s):
    """The mean difference of the upscaled picture, made small again, to the
    visible pixels of the original."""
    if _np is None:
        total, n = 0.0, 0
        for y in range(fh):
            for x in range(fw):
                i = y * fw + x
                if bgra[i * 4 + 3] == 0:
                    continue
                for c in range(3):
                    v = 0
                    for dy in range(s):
                        for dx in range(s):
                            v += up[((y * s + dy) * uw + x * s + dx) * 3 + c]
                    total += abs(v // (s * s) - bgra[i * 4 + 2 - c])
                n += 3
        return total / n if n else 0.0

    orig = _np.frombuffer(bgra, dtype=_np.uint8).reshape(fh, fw, 4).astype(_np.float64)
    alpha = orig[:, :, 3]
    orig_rgb = orig[:, :, (2, 1, 0)]
    up_arr = _np.frombuffer(up, dtype=_np.uint8).reshape(fh * s, uw, 3).astype(_np.float64)
    avg = up_arr.reshape(fh, s, fw, s, 3).mean(axis=(1, 3))
    visible = alpha != 0
    if not visible.any():
        return 0.0
    return float(_np.abs(avg - orig_rgb)[visible].mean())


def _encode(kind, alpha, color, w, h):
    """A frame in the sprite RLE: rows once each, runs of at most 255, a
    marked empty run at the end of every row (the draw functions stop
    there); None when it is too large for the 16 bit offsets."""
    table, runs = [], []
    for y in range(h):
        if all(kind[y * w + x] == CLEAR for x in range(w)):
            table.append(0xFFFF)
            continue
        if len(runs) >= 0xFFFF:
            return None
        table.append(len(runs))
        xx = 0
        while xx < w:
            k = kind[y * w + xx]
            if k == FEATHER:
                runs.append((0xF << 8) | alpha[y * w + xx])
                runs.append(color[y * w + xx])
                xx += 1
                continue
            length = 1
            while xx + length < w and kind[y * w + xx + length] == k and length < 255:
                length += 1
            rid = 0xC if k == COPY else 0xE if k == SHADOW else 0xA
            runs.append((rid << 8) | length)
            if k == COPY:
                runs.extend(color[y * w + xx + i] for i in range(length))
            xx += length
        runs.append((0xF0 | 0xA) << 8)
    if len(runs) > 0xFFFF:
        return None
    return [h] + table + runs


def _load_state(path):
    if os.path.exists(path):
        with open(path, 'rb') as f:
            return pickle.load(f)
    return {'hashes': [], 'frames': [], 'collected': set()}


def _save_state(path, state):
    with open(path, 'wb') as f:
        pickle.dump(state, f)


def collect(tga_dir, up_dir, scale, state_path):
    """Takes the upscaled frames of up_dir that match the originals in
    tga_dir, adding them to state_path; returns (added, failed names)."""
    state = _load_state(state_path)
    hashes, frames, collected = state['hashes'], state['frames'], state['collected']
    added, failed = 0, []
    for name_ext in os.listdir(tga_dir):
        if not name_ext.lower().endswith('.tga'):
            continue
        name = os.path.splitext(name_ext)[0]
        if name in collected:
            continue
        up_path = os.path.join(up_dir, name + ".png")
        mask_path = os.path.join(up_dir, name + MASK_SUFFIX + ".png")
        if not os.path.exists(up_path) or not os.path.exists(mask_path):
            continue
        fw, fh, bgra = _read_tga(os.path.join(tga_dir, name_ext))
        w, h = fw * scale, fh * scale
        up, uw, uh = ca.load_png(up_path)
        mask, mw, mh = ca.load_png(mask_path)
        if uw != w or uh != h or mw != w or mh != h:
            continue
        if _difference(bgra, fw, fh, up, uw, scale) > DIFFERENCE_LIMIT:
            failed.append(name)
            continue

        kind = bytearray(w * h)
        alpha = bytearray(w * h)
        color = [0] * (w * h)
        for y in range(h):
            for x in range(w):
                i = y * w + x
                src = (y // scale) * fw + x // scale
                m = mask[i * 3 + 1]
                if m >= 240:
                    kind[i] = COPY
                    color[i] = _to565(up, i)
                elif m >= 16:
                    kind[i] = FEATHER
                    alpha[i] = m
                    color[i] = _to565(up, i)
                elif _is_shadow(bgra, src):
                    kind[i] = SHADOW
        words = _encode(kind, alpha, color, w, h)
        if words is None:
            continue
        hashes.append(int(name, 16))
        frames.append(words)
        collected.add(name)
        added += 1

    _save_state(state_path, state)
    return added, failed


def write(scale, state_path, target_path):
    """The collected frames into one file: header, index (hash, offset,
    words), data; returns the number of frames."""
    state = _load_state(state_path)
    hashes, frames = state['hashes'], state['frames']
    with open(target_path, 'wb') as f:
        head = bytearray(16)
        head[0:7] = b"CTPHDS1"
        struct.pack_into('<i', head, 8, scale)
        struct.pack_into('<i', head, 12, len(frames))
        f.write(bytes(head))
        offset = 16 + 16 * len(frames)
        for h, words in zip(hashes, frames):
            entry = bytearray(16)
            struct.pack_into('<Q', entry, 0, h)
            struct.pack_into('<I', entry, 8, offset)
            struct.pack_into('<I', entry, 12, len(words))
            f.write(bytes(entry))
            offset += len(words) * 2
        for words in frames:
            data = bytearray(len(words) * 2)
            for i, w16 in enumerate(words):
                struct.pack_into('<H', data, 2 * i, w16 & 0xFFFF)
            f.write(bytes(data))
    return len(frames)


# --- command line -------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='cmd', required=True)

    p = sub.add_parser('export')
    p.add_argument('tga_dir')
    p.add_argument('png_dir')

    p = sub.add_parser('collect')
    p.add_argument('tga_dir')
    p.add_argument('up_dir')
    p.add_argument('scale', type=int)
    p.add_argument('state')

    p = sub.add_parser('write')
    p.add_argument('scale', type=int)
    p.add_argument('state')
    p.add_argument('target')

    args = parser.parse_args()
    if args.cmd == 'export':
        print(export(args.tga_dir, args.png_dir))
    elif args.cmd == 'collect':
        added, failed = collect(args.tga_dir, args.up_dir, args.scale, args.state)
        print(added)
        for name in failed:
            print(name)
    elif args.cmd == 'write':
        print(write(args.scale, args.state, args.target))


if __name__ == '__main__':
    main()
