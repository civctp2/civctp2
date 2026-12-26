#!/usr/bin/env python3
# ctp2-redux: the terrain of the map (gtset565.til) for
# ctp2-redux-hochskalieren.sh - Linux counterpart of the Ctp2Tiles C# class
# embedded in ctp2-redux-hochskalieren.ps1. Reads base tiles, transition
# streams (laid into the diamond along their fixed marker layout), hats,
# rivers and improvements, exports them for Real-ESRGAN and writes the
# upscaled result back into one file in the in-memory format of the game
# (see TileSet::ScaleUp / HDTerrain in tileset.cpp).

import argparse
import os
import struct
import sys

import ctp2_assets as ca

try:
    import numpy as _np
except ImportError:
    _np = None

W, H = 94, 48
DIAMOND = 2304       # pixels of the tile diamond
TRANSITIONS = 4
CLEAR, COPY, SHADOW, COLORIZE = 0, 1, 2, 3
MASK_SUFFIX = ca.MASK_SUFFIX


def _start(y):
    return 2 * (23 - y) if y < 24 else 2 * (y - 24)


def _u16(data, p):
    return struct.unpack_from('<H', data, p)[0]


def _s16(data, p):
    return struct.unpack_from('<h', data, p)[0]


def _i32(data, p):
    return struct.unpack_from('<i', data, p)[0]


def _words(data, p, count):
    return list(struct.unpack_from('<%dH' % count, data, p))


def _decode_overlay(data, p):
    """The kinds and colors of a tile image (RLE as in tileutils_EncodeTile16):
    start row, end row, kind per pixel, color per pixel (row-major, W wide)."""
    start, end = _u16(data, p), _u16(data, p + 2)
    rows = end - start + 1
    table = p + 4
    rows_data = table + 2 * rows
    size = (end + 1) * W
    kind = bytearray(size)
    color = [0] * size
    for j in range(rows):
        offset = _u16(data, table + 2 * j)
        if offset == 0xFFFF:
            continue
        q = rows_data + 2 * offset
        x, y = 0, start + j
        while True:
            tag = _u16(data, q); q += 2
            k = (tag >> 8) & 0xF
            length = tag & 0xFF
            for _ in range(length):
                if x >= W:
                    if k == 0xC:
                        q += 2
                    x += 1
                    continue
                at = y * W + x
                if k == 0xC:
                    kind[at] = COPY
                    color[at] = _u16(data, q); q += 2
                elif k == 0xD:
                    kind[at] = SHADOW
                elif k == 0xB:
                    kind[at] = COLORIZE
                x += 1
            if (tag & 0xF000) != 0:
                break
    return start, end, kind, color


def load(path):
    """The terrain of a .til file: base tiles, transition streams, hats,
    rivers and improvements, plus the marker layout of each transition
    stream (the same 352 pixels in every tile)."""
    with open(path, 'rb') as f:
        data = f.read()
    p = 0
    transforms = _u16(data, p); p += 2 + transforms * 15 * 2
    tcount, tsize = _i32(data, p), _i32(data, p + 4); p += 8
    trans_keys, trans_data = [], []
    for _ in range(tcount):
        frm, to = _s16(data, p), _s16(data, p + 2); p += 4
        for k in range(TRANSITIONS):
            trans_keys.append((frm, to, k))
            trans_data.append(_words(data, p, tsize // 2))
            p += tsize

    nbase = _i32(data, p); p += 4
    base_nums, bases, overlays = [], {}, {}
    for _ in range(nbase):
        num, tlen = _u16(data, p), _u16(data, p + 4); p += 6
        if tlen == 2 * DIAMOND:
            base_nums.append(num)
            bases[num] = _words(data, p, tlen // 2)
        p += tlen
        hlen = _u16(data, p); p += 2
        if hlen > 0:
            overlays['hat_%d' % num] = _decode_overlay(data, p)
        p += hlen

    rivers = _u16(data, p); p += 2
    for i in range(rivers):
        p += 20
        length = _i32(data, p); p += 4
        if length > 0:
            overlays['riv_%d' % i] = _decode_overlay(data, p)
        p += length

    improvements = _u16(data, p); p += 2
    for _ in range(improvements):
        num, length = _u16(data, p), _i32(data, p + 2); p += 6
        if length > 0:
            overlays['imp_%d' % num] = _decode_overlay(data, p)
        p += length

    # the stream layout of each transition: the same 352 pixels in every tile
    layout = [None] * TRANSITIONS
    for num in base_nums:
        tile = bases[num]
        for k in range(TRANSITIONS):
            if layout[k] is not None:
                continue
            index = [-1] * (W * H)
            n = i = 0
            for y in range(H):
                st = _start(y)
                for x in range(W):
                    if st <= x < W - st:
                        if tile[i] == k:
                            index[y * W + x] = n
                            n += 1
                        i += 1
            if n >= 100:
                layout[k] = index

    return {
        'base_nums': base_nums, 'bases': bases,
        'trans_keys': trans_keys, 'trans_data': trans_data,
        'overlays': overlays, 'layout': layout,
    }


def part_count(model):
    return len(model['base_nums']) + len(model['trans_data']) + len(model['overlays'])


def _put(rgb, at, color):
    r, g, b = (color >> 11) & 31, (color >> 5) & 63, color & 31
    rgb[at * 3] = ((r << 3) | (r >> 2)) & 0xFF
    rgb[at * 3 + 1] = ((g << 2) | (g >> 4)) & 0xFF
    rgb[at * 3 + 2] = ((b << 3) | (b >> 2)) & 0xFF


def _fill_magenta(rgb):
    for i in range(0, len(rgb), 3):
        rgb[i], rgb[i + 1], rgb[i + 2] = 255, 0, 255


def _save_filled(rgb, w, h, path):
    ca.save_png(path, w, h, ca.fill_transparent(bytes(rgb), w, h, False))


# --- the images for the upscaler (unknown pixels filled from the
# neighbours, so the diamonds get no dark fringes) --------------------------

def export(model, out_dir):
    for num in model['base_nums']:
        rgb = bytearray(W * H * 3)
        _fill_magenta(rgb)
        tile = model['bases'][num]
        i = 0
        for y in range(H):
            st = _start(y)
            for x in range(st, W - st):
                if tile[i] >= 4:
                    _put(rgb, y * W + x, tile[i])
                i += 1
        _save_filled(rgb, W, H, os.path.join(out_dir, "t_base_%d.png" % num))

    for t, (_, _, k) in enumerate(model['trans_keys']):
        if model['layout'][k] is None:
            continue
        rgb = bytearray(W * H * 3)
        _fill_magenta(rgb)
        stream = model['trans_data'][t]
        for at in range(W * H):
            idx = model['layout'][k][at]
            if 0 <= idx < len(stream):
                _put(rgb, at, stream[idx])
        _save_filled(rgb, W, H, os.path.join(out_dir, "t_tr_%d.png" % t))

    for key, (ov_start, ov_end, kind, color) in model['overlays'].items():
        h = ov_end + 1
        rgb = bytearray(W * h * 3)
        _fill_magenta(rgb)
        mask = bytearray(W * h * 3)
        any_visible = False
        for at in range(W * h):
            if kind[at] == COPY:
                _put(rgb, at, color[at])
                mask[at * 3] = mask[at * 3 + 1] = mask[at * 3 + 2] = 255
                any_visible = True
        if not any_visible:
            continue
        _save_filled(rgb, W, h, os.path.join(out_dir, "t_%s.png" % key))
        ca.save_png(os.path.join(out_dir, "t_%s%s.png" % (key, MASK_SUFFIX)), W, h, bytes(mask))


# --- after the upscaling -----------------------------------------------------

def _area_resize_axis(arr, new_n):
    """arr: (n, ...) float array; axis 0 resized to new_n by exact box-area
    averaging (so a non-integer ratio, e.g. 4x down to 3x, stays correct)."""
    n = arr.shape[0]
    if new_n == n:
        return arr
    cum = _np.concatenate([_np.zeros((1,) + arr.shape[1:]), _np.cumsum(arr, axis=0)], axis=0)
    edges = _np.arange(new_n + 1) * n / new_n
    out = _np.empty((new_n,) + arr.shape[1:])
    for i in range(new_n):
        a, b = edges[i], edges[i + 1]
        ia, ib = int(a), min(int(b), n - 1)
        if ia == ib:
            out[i] = arr[ia]
        else:
            total = (ia + 1 - a) * arr[ia]
            if ib > ia + 1:
                total = total + (cum[ib] - cum[ia + 1])
            frac_last = b - ib
            if frac_last > 0 and ib < n:
                total = total + frac_last * arr[ib]
            out[i] = total / (b - a)
    return out


def resize_dir(out_dir, to_scale, from_scale):
    """The upscaled images from factor 'from_scale' down to 'to_scale' (area
    average): the realesrgan-x4 model family only makes 4x results."""
    if to_scale == from_scale:
        return
    if _np is None:
        sys.stderr.write("  (numpy not found, terrain resize skipped; pip install numpy to avoid this)\n")
        return
    for name in os.listdir(out_dir):
        if not name.endswith('.png'):
            continue
        path = os.path.join(out_dir, name)
        rgb, w, h = ca.load_png(path)
        nw, nh = w * to_scale // from_scale, h * to_scale // from_scale
        arr = _np.frombuffer(rgb, dtype=_np.uint8).reshape(h, w, 3).astype(_np.float64)
        arr = _area_resize_axis(arr, nh)
        arr = _area_resize_axis(arr.transpose(1, 0, 2), nw).transpose(1, 0, 2)
        ca.save_png(path, nw, nh, _np.clip(arr, 0, 255).astype(_np.uint8).tobytes())


def _to565(rgb, at):
    r, g, b = rgb[at * 3] >> 3, rgb[at * 3 + 1] >> 2, rgb[at * 3 + 2] >> 3
    return (r << 11) | (g << 5) | b


def _upscaled(out_dir, name, w, h):
    path = os.path.join(out_dir, name + ".png")
    if not os.path.exists(path):
        return None
    rgb, uw, uh = ca.load_png(path)
    return rgb if (uw == w and uh == h) else None


def _record(rec_type, k, a, b, words):
    r = bytearray(10 + len(words) * 2)
    r[0], r[1] = rec_type & 0xFF, k & 0xFF
    struct.pack_into('<H', r, 2, a & 0xFFFF)
    struct.pack_into('<H', r, 4, b & 0xFFFF)
    struct.pack_into('<I', r, 6, len(words))
    for i, w16 in enumerate(words):
        struct.pack_into('<H', r, 10 + 2 * i, w16 & 0xFFFF)
    return bytes(r)


def _encode_overlay(kind, color, w, start_row, end_row):
    """A tile image in the RLE of the game: rows encoded once each, runs of
    at most 255, the last one marked as end of line; None when too large."""
    offsets, runs = [], []
    for y in range(start_row, end_row + 1):
        if all(kind[y * w + x] == CLEAR for x in range(w)):
            offsets.append(0xFFFF)
            continue
        if len(runs) >= 0xFFFF:
            return None
        offsets.append(len(runs))
        xx = 0
        while xx < w:
            k = kind[y * w + xx]
            length = 1
            while xx + length < w and kind[y * w + xx + length] == k and length < 255:
                length += 1
            rid = 0xC if k == COPY else 0xD if k == SHADOW else 0xB if k == COLORIZE else 0xA
            last = len(runs)
            runs.append((rid << 8) | length)
            if k == COPY:
                runs.extend(color[y * w + xx + i] for i in range(length))
            runs[last] |= 0xE000 if (xx + length >= w) else 0
            xx += length
    if len(runs) > 0xFFFF:
        return None
    return [start_row, end_row] + offsets + runs


def do_import(model, out_dir, scale, target_path):
    records = []
    ws, hs = W * scale, H * scale

    for num in model['base_nums']:
        up = _upscaled(out_dir, "t_base_%d" % num, ws, hs)
        if up is None:
            continue
        tile = model['bases'][num]
        src_index = [-1] * (W * H)
        i = 0
        for y in range(H):
            st = _start(y)
            for x in range(W):
                if st <= x < W - st:
                    src_index[y * W + x] = i
                    i += 1
        words = []
        for y in range(hs):
            st = scale * _start(y // scale)
            for x in range(st, ws - st):
                src = tile[src_index[(y // scale) * W + x // scale]]
                if src < 4:
                    words.append(src)   # transition marker, kept as is
                else:
                    c = _to565(up, y * ws + x)
                    words.append(4 if c < 4 else c)
        records.append(_record(1, 0, num, 0, words))

    for t, (frm, to, k) in enumerate(model['trans_keys']):
        if model['layout'][k] is None:
            continue
        up = _upscaled(out_dir, "t_tr_%d" % t, ws, hs)
        if up is None:
            continue
        words = []
        for y in range(hs):
            st = scale * _start(y // scale)
            for x in range(st, ws - st):
                idx = model['layout'][k][(y // scale) * W + x // scale]
                if idx >= 0:
                    words.append(_to565(up, y * ws + x))
        records.append(_record(2, k, frm, to, words))

    for key, (ov_start, ov_end, src_kind, _) in model['overlays'].items():
        h = ov_end + 1
        up = _upscaled(out_dir, "t_%s" % key, ws, h * scale)
        if up is None:
            continue
        mask = _upscaled(out_dir, "t_%s%s" % (key, MASK_SUFFIX), ws, h * scale)
        kind = bytearray(ws * h * scale)
        color = [0] * (ws * h * scale)
        for y in range(h * scale):
            for x in range(ws):
                at = y * ws + x
                src = src_kind[(y // scale) * W + x // scale]
                # what the original shows stays (the mask loses thin parts, such as
                # the edges of hats along the diamond)
                visible = (src == COPY) or (mask is not None and mask[at * 3 + 1] >= 128)
                if visible:
                    kind[at] = COPY
                    color[at] = _to565(up, at)
                elif src in (SHADOW, COLORIZE):
                    kind[at] = src
        words = _encode_overlay(kind, color, ws, ov_start * scale, ov_end * scale + scale - 1)
        if words is None:
            continue
        kindname, num = key.split('_')
        rec_type = 3 if kindname == 'hat' else 4 if kindname == 'riv' else 5
        records.append(_record(rec_type, 0, int(num), 0, words))

    with open(target_path, 'wb') as f:
        head = bytearray(16)
        head[0:7] = b"CTPHDT1"
        struct.pack_into('<i', head, 8, scale)
        struct.pack_into('<i', head, 12, len(records))
        f.write(bytes(head))
        for r in records:
            f.write(r)
    return len(records)


# --- command line ---------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='cmd', required=True)

    p = sub.add_parser('export')
    p.add_argument('til')
    p.add_argument('out_dir')

    p = sub.add_parser('resize')
    p.add_argument('out_dir')
    p.add_argument('to_scale', type=int)
    p.add_argument('from_scale', type=int)

    p = sub.add_parser('import')
    p.add_argument('til')
    p.add_argument('out_dir')
    p.add_argument('scale', type=int)
    p.add_argument('target')

    args = parser.parse_args()

    if args.cmd == 'export':
        model = load(args.til)
        export(model, args.out_dir)
        print(part_count(model))
    elif args.cmd == 'resize':
        resize_dir(args.out_dir, args.to_scale, args.from_scale)
    elif args.cmd == 'import':
        model = load(args.til)
        made = do_import(model, args.out_dir, args.scale, args.target)
        print(made)


if __name__ == '__main__':
    main()
