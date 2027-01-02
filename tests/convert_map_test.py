#!/usr/bin/env python3
"""Read synthetic pre-UTF-8 and U8M1 Export maps without a game install."""

from pathlib import Path
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from convert_map import convert, write_copy


def chunk(name, body):
    return struct.pack("<4sI", name[::-1], len(body)) + body


def counted(name):
    return struct.pack("<I", len(name) + 1) + name + b"\0"


def envelope(version, body):
    return version + struct.pack("<I", len(body)) + body


def short(name):
    return struct.pack("<H", len(name)) + name


def rejected(source, encoding="cp1251"):
    try:
        convert(source, encoding)
    except ValueError:
        return
    raise AssertionError(f"Unexpected conversion of {source[:8]!r}")


def main():
    size = struct.pack("<hh", 10, 12)
    terrain = chunk(b"TERR", size + bytes(range(120)))
    vision = chunk(b"VISN", b"\1" + size + bytes(240))
    environment = chunk(b"TENV", size + bytes(480))
    types = chunk(b"UTYP", struct.pack("<i", 1) + short(b"UNIT_SETTLER"))
    prefix = terrain + vision + environment + types + chunk(b"UNIT", bytes(4))
    huts = chunk(b"HUTS", size + bytes(120))
    known = chunk(b"PADV", b"\1\0\0")
    suffix = (chunk(b"ITYP", bytes(4)) + chunk(b"IMPS", bytes(4)) +
              chunk(b"ATYP", bytes(4)) + known + huts)
    fields = struct.pack("<ihhiQQB", 1, 4, 5, 8, 2**59, 2**49, 1)
    first = struct.pack("<I", 3)
    city = "Київ"
    leader = "я" * 32
    cities = chunk(b"NCTY", fields + counted(city.encode("cp1251")))
    civs = chunk(b"CIVS", first + leader.encode("cp1251") + bytes(31 * 36))
    original = prefix + cities + suffix + civs
    target = prefix + chunk(b"NCTY", fields + short(b"") + counted(city.encode()))
    target += suffix + chunk(b"CIVS", first + short(leader.encode()) + bytes(31 * 6))
    result = envelope(b"U8M2", target)
    assert convert(original, "cp1251") == result

    # An early UTF-8 map can have a longer leader and decomposed text.
    label = "Łódź e\u0301 Δ 風".encode()
    records = chunk(b"CIVS", first + short(label * 4) + bytes(31 * 6))
    early = envelope(b"U8M1", prefix + chunk(b"NCTY", fields + counted(label)) + suffix + records)
    assert convert(early) == envelope(
        b"U8M2", prefix + chunk(b"NCTY", fields + short(b"") + counted(label)) + suffix + records)
    rejected(early, "cp1252")
    rejected(early[:-1], None)
    rejected(result)
    rejected(original, None)
    rejected(original, "utf-8")
    rejected(original[:-1])
    rejected(original + b"bad")
    rejected(original + civs)
    rejected(original.replace(huts, b""))
    rejected(original.replace(huts, chunk(b"HUTS", size + bytes(119))))
    rejected(original.replace(vision, vision * 2))
    rejected(original.replace(known, chunk(b"PADV", b"\1\1\0\1")))
    rejected(original.replace(known + huts, huts + known))
    rejected(prefix + chunk(b"NCTY", fields + counted(b"a\0b")) + suffix + civs)
    rejected(prefix + chunk(b"NCTY", fields + counted(b"x" * 33)) + suffix + civs)
    rejected(prefix + chunk(b"NCTY", fields + counted(b"x")[:-1]) + suffix + civs)
    rejected(b"CTPMAP__\0")
    with tempfile.TemporaryDirectory() as temp:
        before = Path(temp) / "Львів.map"
        after = Path(temp) / "Łódź.map"
        before.write_bytes(original)
        try:
            write_copy(before, after, "utf-8")
        except UnicodeDecodeError:
            pass
        assert not after.exists()
        write_copy(before, after, "cp1251")
        for path in (before, after):
            try:
                write_copy(before, path, "cp1251")
            except FileExistsError:
                pass
            else:
                raise AssertionError("Overwrote an existing map")
        assert before.read_bytes() == original and after.read_bytes() == result
        if len(sys.argv) > 1:
            # Exercise the actual game reader on both converter inputs.
            (Path(temp) / "legacy.map").write_bytes(result)
            (Path(temp) / "early.map").write_bytes(convert(early))
            subprocess.run([sys.argv[1], "legacy.map", "early.map"], cwd=temp, check=True)
    print("Map conversion, field preservation and refusal tests passed")


if __name__ == "__main__":
    main()
