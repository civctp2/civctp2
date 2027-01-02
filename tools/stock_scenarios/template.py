"""Migrate only the identified CTP0063 stock templates to CTPU466.

fields.json records byte positions observed with the v63 reader. A matching
digest is mandatory before using any offset. No layout is inferred for an
unknown file. This module has no file-writing or game-installation logic.
"""

from hashlib import sha256
import json
from pathlib import Path
import re
import struct
import zlib

FIELDS = json.loads(Path(__file__).with_name("fields.json").read_bytes())
INT = struct.Struct("<i")
SIZES = struct.Struct("<II")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def number(data, offset):
    return INT.unpack_from(data, offset)[0]


def reference(key):
    return struct.pack("<H", len(key)) + key


def clean_label(field):
    name, nul, _ = field.partition(b"\0")
    require(nul and name.isascii(), "Unexpected stock label")
    return name.ljust(len(field), b"\0")


def header(data):
    require(data[:8] == b"CTP0063\0", "Expected an original stock template")
    result = bytearray(b"CTPU466\0")

    def copy_label(size):
        i = len(result)
        result.extend(clean_label(data[i:i + size]))

    for width in (260, 512, 512, 260):
        copy_label(width)
    for _ in range(2):
        i = len(result)
        width, height = SIZES.unpack_from(data, i)
        result.extend(data[i:i + 8 + 2 * width * height])

    i = len(result)
    result.extend(data[i:i + 4])
    for _ in range(32):
        i = len(result)
        result.extend(data[i:i + 4])
        if number(data, i):
            copy_label(512)
        i = len(result)
        result.extend(data[i:i + 20])

    # GameSetup, options and starting positions use the v66 layout.
    i = len(result)
    result.extend(data[i:i + 720 + 88 + 12 + 512])
    require(number(data, i + 808) == 1 and data[len(result)] == 0,
            "Expected an unbound template, not a saved campaign")
    copy_label(260)
    i = len(result)
    result.extend(data[i:i + 136])
    return bytes(result)


def script_fields(raw, fields, edits):
    # All stock string variables are named symbols. Each contains the
    # binding key just after the value union, symbol index and source flag.
    start, end, count = fields["script"]
    symbol = re.compile(rb"\x01\x01\x01..\0{6}..\0\0\xff..\w", re.DOTALL)
    names = {}
    for match in symbol.finditer(raw, start, end):
        pos = match.start() + 3
        index = number(raw, pos)
        size = struct.unpack_from("<H", raw, pos + 13)[0]
        key = raw[pos + 15:pos + 15 + size]
        require(re.fullmatch(rb"\w+", key) and index not in names,
                "Invalid or duplicate stock string variable")
        names[index] = key
        # The script engine reloads the installed scenario script on
        # template start. This binding was retired from the AE database.
        if key == b"LEAVE_OUR_LANDS_BROKEN_BY_YOU":
            key = b""
        edits.append((pos, 8, reference(key)))
    require(len(names) == count, "Unexpected number of script bindings")
    # The original writer persisted 256 bytes of scratch space even
    # when no prompt was queued. Restore the empty SlicEngine state.
    prompt = fields["research"]
    require(raw[prompt - 5] == 0, "Stock research prompt unexpectedly active")
    edits.append((prompt - 4, 4 + 256, INT.pack(-1) + bytes(256)))
    for pos in fields["structures"]:
        # v64 added a trailing, unresolved data-symbol index. The old
        # stream already contains the actual index for bound parameters.
        edits.append((pos, 0, INT.pack(-1)))
    for pos in fields.get("button", []):
        edits.append((pos, 4, reference(names[number(raw, pos)])))


def object_fields(raw, fields, edits):
    for pos in fields.get("revolt", []):
        edits.append((pos, 0, b"\0"))  # v66, no revolt grace period
    for pos in fields.get("city", []):
        # The original 29 doubles end at the counted city name. v65
        # inserted HAPPY_REASON_FEATS at index 16. Preserve the tail.
        edits.append((pos - (29 - 16) * 8, 0, bytes(8)))
        edits.append((pos, 0, reference(b"")))  # literal scenario name
    for pos in fields.get("army", []):
        size = number(raw, pos)
        label = raw[pos + 4:pos + 4 + size]
        # Only known, unedited templates reach this code. Player saves
        # must never infer an ordinal from the spelling of a custom name.
        ordinal = re.fullmatch(rb"Army #([1-9]\d*)", label)
        if ordinal:
            edits.append((pos, 4 + size, INT.pack(-int(ordinal[1]))))
        else:
            require(label in (b"", b"Antipater's Army"), "Unexpected army name")
    for pos in fields.get("civilisation", []):
        # Preserve leader overrides. Personality and nation labels now
        # come from the installed civilisation record in the UI language.
        start = pos + 516
        edits.append((start, 5 * 512, clean_label(raw[start:start + 512])))


# Offsets of cached StringIds in the original records. Gameplay fields,
# including state, priorities, recipients, deals and turns, stay in place.
RECORDS = {
    "state": (20, (8, 12, 16)),
    "threat": (72, (64, 68)),
    "negotiation": (536, (120, 124, 128, 312, 316, 320, 448, 452, 520, 524)),
    "agreements": (128, (120, 124)),
}

# State event families in sstateevent.cpp and dstateevent.cpp. Indices
# vary even among these four templates. Validate the entire tuple.
STATE_LABELS = {
    (422, -1, 3728): b"REGROUP_SS",
    (422, -1, 3703): b"REGROUP_SS",
    (6417, 4361, 7283): b"FULL_ATTACK_SS",
    (6318, 4247, 7151): b"PROVOKE_WAR_DS",
    (6317, 4240, 7165): b"PROVOKE_WAR_DS",
}


def diplomatic_fields(raw, fields, edits):
    for kind, (length, offsets) in RECORDS.items():
        positions = fields.get(kind, [])
        if kind == "agreements" and positions:
            first, count = positions
            positions = range(first, first + count * length, length)
        for pos in positions:
            record = bytearray(raw[pos:pos + length])
            ids = tuple(number(record, off) for off in offsets)
            keys = [b""] * len(ids)
            if kind == "state" and ids != (-1, -1, -1):
                family = STATE_LABELS[ids]
                keys = [prefix + family if index != -1 else b""
                        for prefix, index in zip((b"SPY_", b"ADVICE_", b"NEWS_"), ids)]
            # The old threat and negotiation have stale display indices
            # from a different string table. Leave those optional captions
            # unset instead of binding a player message to an unrelated key.
            for off, key in zip(offsets, keys):
                INT.pack_into(record, off, -1)
                record.extend(reference(key))
            edits.append((pos, length, record))


def migrate(name, data):
    fields = FIELDS[name]
    require(sha256(data).hexdigest() == fields["sha256"],
            f"{name}: unknown savegame.c2g, no conversion attempted")
    head = header(data)
    expected, packed = SIZES.unpack_from(data, len(head))
    stream = data[len(head) + SIZES.size:]
    require(len(stream) == packed, "Invalid archive size")
    raw = zlib.decompress(stream)
    require(len(raw) == expected, "Unexpected decompressed size")

    edits = []
    script_fields(raw, fields, edits)
    object_fields(raw, fields, edits)
    diplomatic_fields(raw, fields, edits)
    result = bytearray()
    last = 0
    for pos, length, value in sorted(edits):
        require(last <= pos <= pos + length <= len(raw), "Overlapping stock fields")
        result.extend(raw[last:pos])
        result.extend(value)
        last = pos + length
    result.extend(raw[last:])
    encoded = zlib.compress(result)
    return head + SIZES.pack(len(result), len(encoded)) + encoded
