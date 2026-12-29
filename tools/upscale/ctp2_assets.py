#!/usr/bin/env python3
# ctp2-redux: the pixel work for ctp2-redux-hochskalieren.sh (the Linux
# counterpart of the C# class embedded in ctp2-redux-upscale.ps1).
# Reads the game's own .zfs/.rim/.tga assets, prepares them for Real-ESRGAN
# and writes the upscaled result back as a 16 bit Targa (555), byte for byte
# the same format the game (and the Windows script) produces. Standard
# library only, except that ScaleMask uses numpy when available (falls back
# to a slower, non-smooth mask otherwise - "pip install numpy" to avoid that).

import argparse
import struct
import sys
import zlib

try:
    import numpy as _np
except ImportError:
    _np = None


def is_key(r, g, b, black):
    if black:
        return r == 0 and g == 0 and b == 0
    return r >= 248 and g <= 7 and b >= 248


def _luma(p, i):
    return 0.3 * p[i] + 0.6 * p[i + 1] + 0.1 * p[i + 2]


def is_noise(up, orig, ow, oh, s, black):
    """Whether up (orig upscaled by s) is noise rather than a real upscale of
    orig: Real-ESRGAN sometimes gives noise instead of a picture. Mirrors
    Ctp2Assets.IsNoise (ctp2-redux-upscale.ps1): a real result keeps the
    brightness (mean difference at most 40 of 255) and the structure
    (correlation at least 0.5) of the original; a nearly even original (no
    structure to compare) must stay even at the new size (spread of the
    brightness grown by at most 200)."""
    if _np is not None:
        return _is_noise_np(up, orig, ow, oh, s, black)
    w = ow * s
    diff = sa = sb = saa = sbb = sab = su = suu = 0.0
    n = 0
    for y in range(oh):
        for x in range(ow):
            i = (y * ow + x) * 3
            if is_key(orig[i], orig[i + 1], orig[i + 2], black):
                continue
            b = 0.0
            for dy in range(s):
                for dx in range(s):
                    l = _luma(up, ((y * s + dy) * w + x * s + dx) * 3)
                    su += l
                    suu += l * l
                    b += l
            b /= s * s
            for c in range(3):
                v = 0
                for dy in range(s):
                    for dx in range(s):
                        v += up[((y * s + dy) * w + x * s + dx) * 3 + c]
                diff += abs(v // (s * s) - orig[i + c])
            a = _luma(orig, i)
            sa += a
            sb += b
            saa += a * a
            sbb += b * b
            sab += a * b
            n += 1
    if n == 0:
        return False
    if diff / (3.0 * n) > 40:
        return True
    va = saa / n - (sa / n) ** 2
    vb = sbb / n - (sb / n) ** 2
    if va >= 64:
        if vb < 1e-9:
            return True
        return (sab / n - (sa / n) * (sb / n)) / (va * vb) ** 0.5 < 0.5
    m = n * s * s
    return suu / m - (su / m) ** 2 > va + 200


def _is_noise_np(up, orig, ow, oh, s, black):
    """is_noise, vectorized with numpy (same formulas, see is_noise)."""
    orig_arr = _np.frombuffer(orig, dtype=_np.uint8).reshape(oh, ow, 3)
    up_arr = _np.frombuffer(up, dtype=_np.uint8).reshape(oh, s, ow, s, 3)

    if black:
        visible = ~((orig_arr[..., 0] == 0) & (orig_arr[..., 1] == 0) & (orig_arr[..., 2] == 0))
    else:
        visible = ~((orig_arr[..., 0] >= 248) & (orig_arr[..., 1] <= 7) & (orig_arr[..., 2] >= 248))
    n = int(visible.sum())
    if n == 0:
        return False

    orig_f = orig_arr.astype(_np.float64)
    luma_orig = 0.3 * orig_f[..., 0] + 0.6 * orig_f[..., 1] + 0.1 * orig_f[..., 2]

    up_f = up_arr.astype(_np.float64)
    luma_up = (0.3 * up_f[..., 0] + 0.6 * up_f[..., 1] + 0.1 * up_f[..., 2])  # (oh, s, ow, s)
    b = luma_up.mean(axis=(1, 3))

    block_sum = up_arr.astype(_np.int64).sum(axis=(1, 3))  # (oh, ow, 3)
    block_floor = block_sum // (s * s)
    diff_per_pixel = _np.abs(block_floor - orig_arr.astype(_np.int64)).sum(axis=2)  # (oh, ow)
    diff_total = float(diff_per_pixel[visible].sum())
    if diff_total / (3.0 * n) > 40:
        return True

    a = luma_orig[visible]
    bv = b[visible]
    sa, sb = float(a.sum()), float(bv.sum())
    saa, sbb, sab = float((a * a).sum()), float((bv * bv).sum()), float((a * bv).sum())
    va = saa / n - (sa / n) ** 2
    vb = sbb / n - (sb / n) ** 2
    if va >= 64:
        if vb < 1e-9:
            return True
        return (sab / n - (sa / n) * (sb / n)) / (va * vb) ** 0.5 < 0.5

    # the (oh, s, ow, s) block layout came straight from reshaping the real
    # (oh*s, ow*s) upscaled image, so reshaping it back needs no reordering
    visible_full = visible.repeat(s, axis=0).repeat(s, axis=1)
    luma_full = luma_up.reshape(oh * s, ow * s)
    vals = luma_full[visible_full]
    su, suu = float(vals.sum()), float((vals * vals).sum())
    m = n * s * s
    return suu / m - (su / m) ** 2 > va + 200


# --- reading -----------------------------------------------------------------

def read_zfs(path):
    """The .rim entries of a .zfs package: original name -> bytes."""
    with open(path, 'rb') as f:
        data = f.read()
    name_len = struct.unpack_from('<i', data, 8)[0]
    per_table = struct.unpack_from('<i', data, 12)[0]
    pos = struct.unpack_from('<i', data, 24)[0]
    entry_size = name_len + 20
    result = {}
    while pos != 0:
        next_pos = struct.unpack_from('<i', data, pos)[0]
        p = pos + 4
        for _ in range(per_table):
            end = p
            while end < p + name_len and data[end] != 0:
                end += 1
            name = data[p:end].decode('latin-1')
            offset = struct.unpack_from('<i', data, p + name_len)[0]
            size = struct.unpack_from('<i', data, p + name_len + 8)[0]
            flags = struct.unpack_from('<i', data, p + name_len + 16)[0]
            if len(name) > 0 and (flags & 1) == 0:
                result[name] = data[offset:offset + size]
            p += entry_size
        pos = next_pos
    return result


def _expand(p, is565, rgb, i):
    if is565:
        r = (p >> 11) & 31
        g = (p >> 5) & 63
        b = p & 31
        g = (g << 2) | (g >> 4)
    else:
        r = (p >> 10) & 31
        g = (p >> 5) & 31
        b = p & 31
        g = (g << 3) | (g >> 2)
    rgb[i] = ((r << 3) | (r >> 2)) & 0xFF
    rgb[i + 1] = g & 0xFF
    rgb[i + 2] = ((b << 3) | (b >> 2)) & 0xFF


def _expand_np(p, is565):
    """r, g, b planes (uint8, same shape as p) of a 565 or 555 pixel array."""
    p = p.astype(_np.uint32)
    if is565:
        r = (p >> 11) & 31
        g = (p >> 5) & 63
        b = p & 31
        g = (g << 2) | (g >> 4)
    else:
        r = (p >> 10) & 31
        g = (p >> 5) & 31
        b = p & 31
        g = (g << 3) | (g >> 2)
    r = ((r << 3) | (r >> 2)) & 0xFF
    g = g & 0xFF
    b = ((b << 3) | (b >> 2)) & 0xFF
    return r.astype(_np.uint8), g.astype(_np.uint8), b.astype(_np.uint8)


def decode_rim(rim):
    """RGB pixels (r,g,b per pixel, top row first) of a RIM (16 bit 565 or 555)."""
    width = struct.unpack_from('<H', rim, 8)[0]
    height = struct.unpack_from('<H', rim, 10)[0]
    pitch = struct.unpack_from('<H', rim, 12)[0]
    is565 = (struct.unpack_from('<H', rim, 14)[0] & 1) != 0
    if _np is not None:
        rows = _np.frombuffer(rim, dtype=_np.uint8, count=height * pitch, offset=16)
        rows = rows.reshape(height, pitch)[:, :width * 2].copy()
        p = rows.view('<u2').reshape(height, width)
        r, g, b = _expand_np(p, is565)
        rgb = _np.stack([r, g, b], axis=-1)
        return rgb.tobytes(), width, height
    rgb = bytearray(width * height * 3)
    for y in range(height):
        row = 16 + y * pitch
        for x in range(width):
            p = struct.unpack_from('<H', rim, row + x * 2)[0]
            _expand(p, is565, rgb, (y * width + x) * 3)
    return bytes(rgb), width, height


def decode_tga(tga):
    """RGB pixels of a 16 bit Targa (555), uncompressed."""
    id_length = tga[0]
    tga_type = tga[2]
    width = struct.unpack_from('<H', tga, 12)[0]
    height = struct.unpack_from('<H', tga, 14)[0]
    depth = tga[16]
    top_down = (tga[17] & 0x20) != 0
    if tga_type != 2 or depth != 16:
        raise ValueError("only uncompressed 16-bit TGAs")
    start = 18 + id_length
    if _np is not None:
        p = _np.frombuffer(tga, dtype='<u2', count=width * height, offset=start)
        p = p.reshape(height, width)
        r, g, b = _expand_np(p, False)
        rgb = _np.stack([r, g, b], axis=-1)
        if not top_down:
            rgb = rgb[::-1]
        return _np.ascontiguousarray(rgb).tobytes(), width, height
    rgb = bytearray(width * height * 3)
    for row in range(height):
        y = row if top_down else height - 1 - row
        base = start + row * width * 2
        for x in range(width):
            p = struct.unpack_from('<H', tga, base + x * 2)[0]
            _expand(p, False, rgb, (y * width + x) * 3)
    return bytes(rgb), width, height


# --- before the upscaling -----------------------------------------------------

def _fill_transparent_np(rgb, width, height, black):
    # a pixel's key[] state only changes between passes (never inside the y/x
    # loop below), so every pass reads a frozen snapshot and this is just a
    # masked 3x3 box filter repeated until nothing is left to fill - exactly
    # what the pure-Python version below computes, one pass at a time
    img = _np.frombuffer(rgb, dtype=_np.uint8).reshape(height, width, 3).astype(_np.int32)
    r, g, b = img[..., 0], img[..., 1], img[..., 2]
    if black:
        key = (r == 0) & (g == 0) & (b == 0)
    else:
        key = (r >= 248) & (g <= 7) & (b >= 248)
    open_count = int(key.sum())
    if open_count == 0 or open_count == width * height:
        return rgb

    # buffers reused across passes (same shape every time) instead of a
    # fresh np.pad/zeros_like per pass - their __array_function__ dispatch
    # overhead dominates when this runs on many small images (e.g. one
    # 94x48 terrain tile at a time)
    pad_imgv = _np.zeros((height + 2, width + 2, 3), dtype=_np.int32)
    pad_valid = _np.zeros((height + 2, width + 2), dtype=_np.int32)
    inner_imgv = pad_imgv[1:1 + height, 1:1 + width]
    inner_valid = pad_valid[1:1 + height, 1:1 + width]
    sum_rgb = _np.empty((height, width, 3), dtype=_np.int32)
    cnt = _np.empty((height, width), dtype=_np.int32)

    for _ in range(64):
        if open_count == 0:
            break
        inner_valid[...] = ~key
        inner_imgv[...] = img
        inner_imgv[key] = 0
        sum_rgb.fill(0)
        cnt.fill(0)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                sum_rgb += pad_imgv[1 + dy:1 + dy + height, 1 + dx:1 + dx + width]
                cnt += pad_valid[1 + dy:1 + dy + height, 1 + dx:1 + dx + width]
        fill_mask = key & (cnt > 0)
        n = int(fill_mask.sum())
        if n == 0:
            break
        ys, xs = _np.nonzero(fill_mask)
        cnt_f = cnt[ys, xs]
        img[ys, xs, 0] = sum_rgb[ys, xs, 0] // cnt_f
        img[ys, xs, 1] = sum_rgb[ys, xs, 1] // cnt_f
        img[ys, xs, 2] = sum_rgb[ys, xs, 2] // cnt_f
        key[ys, xs] = False
        open_count -= n
    return img.astype(_np.uint8).tobytes()


def fill_transparent(rgb, width, height, black):
    """The transparent areas filled with the neighbouring colors, so the
    upscaler does not blur the transparent color into the edges."""
    if _np is not None:
        return _fill_transparent_np(rgb, width, height, black)
    img = bytearray(rgb)
    size = width * height
    key = bytearray(size)
    open_count = 0
    for i in range(size):
        if is_key(img[i * 3], img[i * 3 + 1], img[i * 3 + 2], black):
            key[i] = 1
            open_count += 1
    if open_count == 0 or open_count == size:
        return bytes(img)

    for _ in range(64):
        if open_count == 0:
            break
        filled = bytearray(size)
        for y in range(height):
            for x in range(width):
                i = y * width + x
                if not key[i]:
                    continue
                r = g = b = n = 0
                for dy in (-1, 0, 1):
                    yy = y + dy
                    if yy < 0 or yy >= height:
                        continue
                    for dx in (-1, 0, 1):
                        xx = x + dx
                        if xx < 0 or xx >= width:
                            continue
                        j = yy * width + xx
                        if key[j]:
                            continue
                        r += img[j * 3]; g += img[j * 3 + 1]; b += img[j * 3 + 2]; n += 1
                if n == 0:
                    continue
                img[i * 3] = r // n; img[i * 3 + 1] = g // n; img[i * 3 + 2] = b // n
                filled[i] = 1
        for i in range(size):
            if filled[i]:
                key[i] = 0
                open_count -= 1
    return bytes(img)


# --- minimal PNG (stdlib only: zlib for the compressed scanlines) ------------

def save_png(path, width, height, rgb):
    def chunk(tag, data):
        out = struct.pack('>I', len(data)) + tag + data
        out += struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
        return out

    sig = b'\x89PNG\r\n\x1a\n'
    ihdr = struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0)
    raw = bytearray()
    for y in range(height):
        raw.append(0)  # filter type: None
        raw += rgb[y * width * 3:(y + 1) * width * 3]
    idat = zlib.compress(bytes(raw), 6)
    with open(path, 'wb') as f:
        f.write(sig)
        f.write(chunk(b'IHDR', ihdr))
        f.write(chunk(b'IDAT', idat))
        f.write(chunk(b'IEND', b''))


def _paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def load_png(path):
    """RGB pixels (top row first), width, height. 8 bit, RGB or RGBA
    (alpha dropped), no interlacing - what we write and what Real-ESRGAN's
    ncnn-vulkan build writes."""
    with open(path, 'rb') as f:
        data = f.read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError("not a PNG: " + path)
    pos = 8
    width = height = bit_depth = color_type = interlace = None
    idat = bytearray()
    while pos < len(data):
        length = struct.unpack_from('>I', data, pos)[0]
        tag = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        if tag == b'IHDR':
            width, height, bit_depth, color_type, _, _, interlace = struct.unpack('>IIBBBBB', body)
        elif tag == b'IDAT':
            idat += body
        elif tag == b'IEND':
            break
        pos += 8 + length + 4
    if bit_depth != 8 or interlace != 0 or color_type not in (2, 6):
        raise ValueError("unsupported PNG (bit depth/color type/interlace): " + path)
    channels = 4 if color_type == 6 else 3
    raw = zlib.decompress(bytes(idat))
    stride = width * channels
    rgb = bytearray(width * height * 3)
    prev = bytearray(stride)
    pos = 0
    for y in range(height):
        filt = raw[pos]
        line = bytearray(raw[pos + 1:pos + 1 + stride])
        pos += 1 + stride
        if filt == 1:  # Sub
            for i in range(channels, stride):
                line[i] = (line[i] + line[i - channels]) & 0xFF
        elif filt == 2:  # Up
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 0xFF
        elif filt == 3:  # Average
            for i in range(stride):
                a = line[i - channels] if i >= channels else 0
                line[i] = (line[i] + (a + prev[i]) // 2) & 0xFF
        elif filt == 4:  # Paeth
            for i in range(stride):
                a = line[i - channels] if i >= channels else 0
                b = prev[i]
                c = prev[i - channels] if i >= channels else 0
                line[i] = (line[i] + _paeth(a, b, c)) & 0xFF
        for x in range(width):
            si = x * channels
            di = (y * width + x) * 3
            rgb[di] = line[si]; rgb[di + 1] = line[si + 1]; rgb[di + 2] = line[si + 2]
        prev = line
    return bytes(rgb), width, height


MASK_SUFFIX = "__maske"


def export(rgb, width, height, name, in_dir, orig_dir, black):
    """The original (with the transparent areas) and the image for the
    upscaler; with transparent areas also their mask (white = visible),
    which goes through the upscaler too: it turns the pixel steps of the
    outlines into clean lines."""
    save_png(f"{orig_dir}/{name}.png", width, height, rgb)
    save_png(f"{in_dir}/{name}.png", width, height, fill_transparent(rgb, width, height, black))

    mask = bytearray(len(rgb))
    any_key = any_visible = False
    for i in range(width * height):
        key = is_key(rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2], black)
        v = 0 if key else 255
        mask[i * 3] = mask[i * 3 + 1] = mask[i * 3 + 2] = v
        if key:
            any_key = True
        else:
            any_visible = True
    if any_key and any_visible:
        save_png(f"{in_dir}/{name}{MASK_SUFFIX}.png", width, height, bytes(mask))


# --- after the upscaling -------------------------------------------------------

def _cubic(t):
    t = abs(t)
    if t < 1:
        return 1.5 * t * t * t - 2.5 * t * t + 1
    if t < 2:
        return -0.5 * t * t * t + 2.5 * t * t - 4 * t + 2
    return 0.0


def scale_mask(orig, ow, oh, scale, black):
    """The transparent areas at the new size: the mask of the original
    sampled smoothly (Catmull-Rom) and cut at one half, so round edges
    follow the shape instead of the pixel steps of the original."""
    tw, th = ow * scale, oh * scale
    if _np is not None:
        arr = _np.frombuffer(orig, dtype=_np.uint8).reshape(oh, ow, 3).astype(_np.float64)
        if black:
            opaque = ~((arr[:, :, 0] == 0) & (arr[:, :, 1] == 0) & (arr[:, :, 2] == 0))
        else:
            opaque = ~((arr[:, :, 0] >= 248) & (arr[:, :, 1] <= 7) & (arr[:, :, 2] >= 248))
        opaque = opaque.astype(_np.float64)

        ys = _np.arange(th)
        sy = (ys + 0.5) / scale - 0.5
        iy = _np.floor(sy).astype(_np.int64)
        xs = _np.arange(tw)
        sx = (xs + 0.5) / scale - 0.5
        ix = _np.floor(sx).astype(_np.int64)

        wy = _np.stack([_np.vectorize(_cubic)(sy - (iy + dy)) for dy in (-1, 0, 1, 2)], axis=1)
        wx = _np.stack([_np.vectorize(_cubic)(sx - (ix + dx)) for dx in (-1, 0, 1, 2)], axis=1)

        sum_ = _np.zeros((th, tw))
        weight = _np.zeros((th, tw))
        for dyi, dy in enumerate((-1, 0, 1, 2)):
            yy = _np.clip(iy + dy, 0, oh - 1)
            row = opaque[yy, :]  # (th, ow)
            for dxi, dx in enumerate((-1, 0, 1, 2)):
                xx = _np.clip(ix + dx, 0, ow - 1)
                sample = row[:, xx]  # (th, tw)
                w = wy[:, dyi][:, None] * wx[:, dxi][None, :]
                sum_ += w * sample
                weight += w
        return (sum_ / weight) < 0.5

    sys.stderr.write("  (numpy not found, using a non-smooth mask; pip install numpy to avoid this)\n")
    key = [False] * (tw * th)
    for y in range(th):
        oy = min(y // scale, oh - 1)
        for x in range(tw):
            ox = min(x // scale, ow - 1)
            i = (oy * ow + ox) * 3
            key[y * tw + x] = is_key(orig[i], orig[i + 1], orig[i + 2], black)
    return key


def do_import(upscaled_png, original_png, scale, tga_path, black):
    """The upscaled image with the transparent areas of the original as a
    16 bit Targa (555) for the game. False (nothing written) when the
    upscaled image is noise."""
    up, w, h = load_png(upscaled_png)
    orig, ow, oh = load_png(original_png)
    tw, th = ow * scale, oh * scale
    if w != tw or h != th:
        raise ValueError(f"unexpected size {w}x{h}")
    if is_noise(up, orig, ow, oh, scale, black):
        return False

    mask_path = upscaled_png[:upscaled_png.rfind('.')] + MASK_SUFFIX + ".png"
    key = None
    try:
        mask, mw, mh = load_png(mask_path)
        if mw == tw and mh == th:
            if _np is not None:
                key = _np.frombuffer(mask, dtype=_np.uint8).reshape(th, tw, 3)[:, :, 1] < 128
            else:
                key = [mask[i * 3 + 1] < 128 for i in range(tw * th)]
    except OSError:
        pass
    if key is None:
        key = scale_mask(orig, ow, oh, scale, black)

    header = bytearray(18)
    header[2] = 2
    struct.pack_into('<H', header, 12, tw)
    struct.pack_into('<H', header, 14, th)
    header[16] = 16
    header[17] = 0  # bottom row first, as the game reads them

    if _np is not None and isinstance(key, _np.ndarray):
        up_arr = _np.frombuffer(up, dtype=_np.uint8).reshape(th, tw, 3).astype(_np.uint16)
        p = ((up_arr[:, :, 0] >> 3) << 10) | ((up_arr[:, :, 1] >> 3) << 5) | (up_arr[:, :, 2] >> 3)
        if black:
            p = _np.where(key, 0, p)
            p = _np.where((~key) & (p == 0), (1 << 10) | (1 << 5) | 1, p)
        else:
            key_color = (31 << 10) | 31
            p = _np.where(key, key_color, p)
            p = _np.where((~key) & (p == key_color), (31 << 10) | 30, p)
        pixels = p.astype('<u2')[::-1, :].tobytes()  # flipped: bottom row first
    else:
        pixels = bytearray(tw * th * 2)
        for y in range(th):
            for x in range(tw):
                if key[y * tw + x]:
                    p = 0 if black else (31 << 10) | 31
                else:
                    i = (y * tw + x) * 3
                    p = ((up[i] >> 3) << 10) | ((up[i + 1] >> 3) << 5) | (up[i + 2] >> 3)
                    if not black and p == ((31 << 10) | 31):
                        p = (31 << 10) | 30
                    if black and p == 0:
                        p = (1 << 10) | (1 << 5) | 1
                struct.pack_into('<H', pixels, ((th - 1 - y) * tw + x) * 2, p)

    with open(tga_path, 'wb') as f:
        f.write(header)
        f.write(pixels)
    return True


# --- command line ---------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='cmd', required=True)

    p = sub.add_parser('zfs-list')
    p.add_argument('zfs')

    p = sub.add_parser('zfs-extract')
    p.add_argument('zfs')
    p.add_argument('name')
    p.add_argument('out')

    p = sub.add_parser('export-rim')
    p.add_argument('rim')
    p.add_argument('name')
    p.add_argument('in_dir')
    p.add_argument('orig_dir')
    p.add_argument('--black', action='store_true')

    p = sub.add_parser('export-tga')
    p.add_argument('tga')
    p.add_argument('name')
    p.add_argument('in_dir')
    p.add_argument('orig_dir')
    p.add_argument('--black', action='store_true')

    p = sub.add_parser('export-batch')
    p.add_argument('jobs')
    p.add_argument('in_dir')
    p.add_argument('orig_dir')

    p = sub.add_parser('import')
    p.add_argument('upscaled_png')
    p.add_argument('original_png')
    p.add_argument('scale', type=int)
    p.add_argument('tga_path')
    p.add_argument('--black', action='store_true')

    p = sub.add_parser('import-batch')
    p.add_argument('jobs')

    args = parser.parse_args()

    if args.cmd == 'zfs-list':
        for name in read_zfs(args.zfs):
            if name.lower().endswith('.rim'):
                base = name.rsplit('.', 1)[0]
                print(f"{base.lower()}\t{name}")
    elif args.cmd == 'zfs-extract':
        entries = read_zfs(args.zfs)
        with open(args.out, 'wb') as f:
            f.write(entries[args.name])
    elif args.cmd == 'export-rim':
        with open(args.rim, 'rb') as f:
            rgb, w, h = decode_rim(f.read())
        if w >= 1 and h >= 1:
            export(rgb, w, h, args.name, args.in_dir, args.orig_dir, args.black)
    elif args.cmd == 'export-tga':
        with open(args.tga, 'rb') as f:
            rgb, w, h = decode_tga(f.read())
        if w >= 1 and h >= 1:
            export(rgb, w, h, args.name, args.in_dir, args.orig_dir, args.black)
    elif args.cmd == 'export-batch':
        # one process for every source instead of one per image: zfs archives
        # (tens of MB) are read and indexed once per archive, not once per
        # entry, and the interpreter itself only starts up once
        zfs_cache = {}
        with open(args.jobs, encoding='utf-8') as f:
            jobs = [line.rstrip('\n').split('\t') for line in f if line.strip()]
        for typ, name, path, black in jobs:
            black = black == '1'
            try:
                if typ == 'rim':
                    zfs_path, origname = path.split('|', 1)
                    entries = zfs_cache.setdefault(zfs_path, read_zfs(zfs_path))
                    rgb, w, h = decode_rim(entries[origname])
                else:
                    with open(path, 'rb') as f:
                        rgb, w, h = decode_tga(f.read())
                if w >= 1 and h >= 1:
                    export(rgb, w, h, name, args.in_dir, args.orig_dir, black)
                print(f"OK\t{name}")
            except Exception:
                print(f"SKIP\t{name}")
    elif args.cmd == 'import':
        # exit 2: the upscaled image is noise, nothing written (exit 1 stays
        # for an exception, e.g. an unexpected size)
        if not do_import(args.upscaled_png, args.original_png, args.scale, args.tga_path, args.black):
            sys.exit(2)
    elif args.cmd == 'import-batch':
        with open(args.jobs, encoding='utf-8') as f:
            jobs = [line.rstrip('\n').split('\t') for line in f if line.strip()]
        for name, up_png, orig_png, scale, tga_path, black in jobs:
            black = black == '1'
            try:
                if do_import(up_png, orig_png, int(scale), tga_path, black):
                    print(f"OK\t{name}")
                else:
                    print(f"NOISE\t{name}")
            except Exception as e:
                print(f"FAIL\t{name}\t{type(e).__name__}: {e}")


if __name__ == '__main__':
    main()
