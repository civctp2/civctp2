#!/usr/bin/env python3
"""Convert a little-endian CtP2 AE Export map into a new U8M2 file.

Give the original text encoding explicitly, e.g.
    python tools/convert_map.py old.map new.map --encoding cp1250
Early U8M1 test exports carry their own encoding tag. This is not the
CTPMAP editor snapshot format or a saved game. Use matching rules when
importing. Civilisation and terrain indices still depend on the ruleset.
"""

import argparse
import codecs
from pathlib import Path
import struct

BLOCK = struct.Struct("<4sI")
CITY = struct.Struct("<hhiQQB")
PLAYERS = 32
CAPACITY = 512
IDENTIFIERS = {b"UTYP", b"ITYP", b"ATYP"}
ORDER = (b"TERR", b"VISN", b"TENV", b"UTYP", b"UNIT", b"NCTY",
         b"ITYP", b"IMPS", b"ATYP", b"PADV", b"HUTS", b"CIVS")
PER_PLAYER = {b"VISN", b"PADV"}
REQUIRED = set(ORDER) - PER_PLAYER - {b"NCTY"}


class Reader:
    def __init__(self, data):
        self.data = data
        self.pos = 0

    def take(self, length):
        end = self.pos + length
        if end > len(self.data):
            raise ValueError(f"Truncated map record at byte {self.pos}")
        result = self.data[self.pos:end]
        self.pos = end
        return result

    def number(self, width):
        return int.from_bytes(self.take(width), "little")

    def finished(self):
        if self.pos != len(self.data):
            raise ValueError(f"Unexpected data at byte {self.pos}")


def text(value, encoding):
    # No normalisation or replacement. The caller chooses the legacy page.
    name = value.decode(encoding)
    if "\0" in name or name.encode(encoding) != value:
        raise ValueError("Ambiguous name or embedded NUL")
    raw = name.encode("utf-8")
    if len(raw) >= CAPACITY:
        raise ValueError("Text exceeds the game's UTF-8 field capacity")
    return raw


def cities(reader, encoding, tagged, world):
    count = reader.number(4)
    output = bytearray(struct.pack("<I", count))
    for _ in range(count):
        fields = reader.take(CITY.size)
        x, y, population, _, _, owner = CITY.unpack(fields)
        if not (0 <= x < world[0] and 0 <= y < world[1] and
                0 <= owner < PLAYERS and population >= 0):
            raise ValueError("Invalid city position, population or owner")
        length = reader.number(4)
        if not 1 <= length <= (CAPACITY if tagged else 33):
            raise ValueError("Invalid original city name length")
        raw = reader.take(length)
        if raw[-1] != 0:
            raise ValueError("Missing city name terminator")
        label = text(raw[:-1], encoding)
        # Both inputs store only the spelling, with no origin key.
        output.extend(fields)
        output.extend(struct.pack("<HI", 0, len(label) + 1))
        output.extend(label + b"\0")
    return output


def leaders(reader, encoding, tagged):
    output = bytearray()
    for _ in range(PLAYERS):
        output.extend(reader.take(4))
        if tagged:
            name = reader.take(reader.number(2))
        else:
            name, _, padding = reader.take(32).partition(b"\0")
            if padding.strip(b"\0"):
                raise ValueError("Unexpected data after leader name")
        label = text(name, encoding)
        output.extend(struct.pack("<H", len(label)))
        output.extend(label)
    return output


def identifiers(reader, encoding):
    count = reader.number(4)
    output = bytearray(struct.pack("<I", count))
    for _ in range(count):
        label = text(reader.take(reader.number(2)), encoding)
        if not label:
            raise ValueError("Empty database identifier")
        output.extend(struct.pack("<H", len(label)))
        output.extend(label)
    return output


def convert(data, encoding=None):
    tagged = data.startswith(b"U8M1")
    if data.startswith(b"U8M2"):
        raise ValueError("Map already uses U8M2")
    if tagged:
        if encoding and codecs.lookup(encoding).name != "utf-8":
            raise ValueError("U8M1 requires UTF-8")
        if len(data) < BLOCK.size or BLOCK.unpack_from(data)[1] != len(data) - BLOCK.size:
            raise ValueError("Invalid U8M1 envelope")
        data = data[BLOCK.size:]
        encoding = "utf-8"
    elif not encoding:
        raise ValueError("Specify --encoding for an untagged AE map")
    elif not data.startswith(b"RRET"):
        raise ValueError("Expected a little-endian CtP2 Export map")
    codecs.lookup(encoding)

    output = bytearray()
    stream = Reader(data)
    seen = set()
    players = {kind: set() for kind in PER_PLAYER}
    previous = -1
    advance_count = None
    world = None
    while stream.pos < len(data):
        tag, length = BLOCK.unpack(stream.take(BLOCK.size))
        kind = tag[::-1]
        if kind not in ORDER or not length:
            raise ValueError(f"Unknown or empty map block {kind!r}")
        if kind in seen and kind not in PER_PLAYER:
            raise ValueError(f"Duplicate block {kind!r}")
        if ORDER.index(kind) < previous or (world is None and kind != b"TERR"):
            raise ValueError("Unexpected map block order")
        previous = ORDER.index(kind)
        block = Reader(stream.take(length))
        if kind in PER_PLAYER:
            player = block.data[0]
            if player >= PLAYERS or player in players[kind]:
                raise ValueError(f"Unknown or repeated player in {kind!r}")
            players[kind].add(player)
        if kind == b"NCTY":
            payload = cities(block, encoding, tagged, world)
        elif kind == b"CIVS":
            payload = leaders(block, encoding, tagged)
        elif kind in IDENTIFIERS:
            payload = identifiers(block, encoding)
            if kind == b"ATYP":
                advance_count = int.from_bytes(payload[:4], "little")
        else:
            payload = block.take(length)
            if kind == b"TERR":
                if length < 4:
                    raise ValueError("Missing terrain dimensions")
                world = struct.unpack_from("<hh", payload)
                if min(world) < 10 or world[0] * world[1] != length - 4:
                    raise ValueError("Invalid terrain dimensions")
            elif kind in (b"VISN", b"TENV", b"HUTS"):
                offset = 1 if kind == b"VISN" else 0
                width = {b"VISN": 2, b"TENV": 4, b"HUTS": 1}[kind]
                if (length != offset + 4 + width * world[0] * world[1] or
                        struct.unpack_from("<hh", payload, offset) != world):
                    raise ValueError(f"Inconsistent dimensions in {kind!r}")
            elif kind == b"PADV":
                if (length < 3 or int.from_bytes(payload[1:3], "little") != advance_count
                        or length - 3 != advance_count):
                    raise ValueError("Invalid advance list")
        block.finished()
        seen.add(kind)
        output.extend(BLOCK.pack(tag, len(payload)))
        output.extend(payload)
    if not REQUIRED <= seen or len(output) > 0x7ffffff7:
        raise ValueError("Incomplete or oversized map")
    return BLOCK.pack(b"U8M2", len(output)) + output


def write_copy(source, destination, encoding):
    converted = convert(source.read_bytes(), encoding)
    with destination.open("xb") as file:
        file.write(converted)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--encoding", help="source page, e.g. cp1250, cp1251, cp1252")
    args = parser.parse_args()
    try:
        write_copy(args.source, args.destination, args.encoding)
    except (OSError, ValueError, LookupError) as error:
        parser.error(str(error))
    print("Wrote U8M2 map", args.destination)
