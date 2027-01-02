#!/usr/bin/env python3
"""Make independent load-error fixtures from a local UTF-8 save.

Use an ordinary single-player save from this build and a new output directory.
Keep the original. Each copy must be refused without exiting the game. A failure
of the outer stream must also leave an already running game playable.
"""
import argparse
from pathlib import Path
import struct
import zlib


def split_save(data):
    if data[:8] not in (b"CTPU466\0", b"CTPU467\0"):
        raise ValueError("expected an unmodified CTPU4 save")
    # Preview sizes and player labels make the size pair's offset variable.
    pos = data.find(b"\x78", 16)
    while pos >= 0:
        raw, packed = struct.unpack_from("<II", data, pos - 8)
        if packed == len(data) - pos:
            decoder = zlib.decompressobj()
            body = decoder.decompress(data[pos:])
            if (decoder.eof and not decoder.unused_data and
                    len(body) == raw and raw > 18 * 4):
                return data[:pos - 8], body, data[pos:]
        pos = data.find(b"\x78", pos + 1)
    raise ValueError("no complete game stream")


def cases(data, city=None):
    header, body, packed = split_save(data)

    def wrap(raw):
        compressed = zlib.compress(raw)
        return header + struct.pack("<II", len(raw), len(compressed)) + compressed

    yield "cut", data[:-4]
    yield "inflate", data[:-1] + bytes([data[-1] ^ 1])
    yield "version", wrap(bytes([body[0] ^ 1]) + body[1:])
    yield "header", header
    yield "short", wrap(body[:65])
    yield "extra", data + b"extra"
    yield "extra_in", data[:-len(packed) - 4] + struct.pack("<I", len(packed) + 5) + packed + b"extra"
    yield "count", header + struct.pack("<II", len(body) + 4, len(packed)) + packed

    # These are complete zlib streams. The failure happens while restoring
    # actual game objects, after the previous world may have been released.
    if body[72:80] == b"KATO89-U":
        yield "rmagic", wrap(body[:72] + b"\0" + body[73:])
        yield "rend", wrap(body[:80])
    # Exercise the optional city extension on a full save without any
    # trailing extension. Keep the original stream and its outer sizes valid.
    if b"SLO1" not in body and not body.endswith(b"WNAM"):
        yield "origins_count", wrap(body + b"SLO1")
        yield "origins_city", wrap(body + b"SLO1" + struct.pack("<I", 1))
        yield "origins_unknown", wrap(body + b"SLO1" + struct.pack("<II", 1, 0))

    if city:
        label = city.encode("utf-8") + b"\0"
        record = struct.pack("<I", len(label)) + label
        if body.count(record) != 1:
            raise ValueError("use a unique, custom city name in this game")
        start = body.index(record)
        yield "rcity", wrap(body[:start + 4] + b"\xf5" + body[start + 5:])
        yield "rcount", wrap(body[:start] + bytes(4) + body[start + 4:])
        yield "rmid", wrap(body[:start + 4 + min(2, len(label) - 1)])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path)
    parser.add_argument("output", type=Path, help="directory that does not exist yet")
    parser.add_argument("--city", help="also interrupt a unique player-named city record")
    args = parser.parse_args()
    fixtures = list(cases(args.save.read_bytes(), args.city))
    args.output.mkdir()
    for name, copy in fixtures:
        with (args.output / (name + ".ctp")).open("xb") as target:
            target.write(copy)


if __name__ == "__main__":
    main()
