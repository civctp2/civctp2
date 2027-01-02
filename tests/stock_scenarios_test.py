#!/usr/bin/env python3
"""Check stock conversion without distributing or changing the game assets."""

import argparse
from hashlib import sha256
from pathlib import Path
import re
import sys
import tempfile

from make_save_cases import split_save

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS / "stock_scenarios"))
from prepare import build_lists, fallback, installed, prepare, write_new
from template import migrate

# Decompressed streams loaded, played and saved again by the UTF-8 game.
# A different zlib build can legitimately produce different compressed data.
VERIFIED = {
    "WorldMaps": "25dd94076ec0f44c36ded1f867b47cc02a1810eecb7092709070d161548ffa29",
    "NuclearDetente": "3196da86474fdcafb4be855eb13f4b8b59d4e3dc8eb394c426e9cc4db4afc441",
    "MagnificentSamurai": "b68baab60b7c346871ffa4ce8008c3c84260821dcb1aa99d102d5bb10554caa4",
    "AlexanderTheGreat": "beec32131880dc3dc665bacd39c558af99bbb258f3635eacbf07044a67bbf938",
}


def refuses_unknown(name, blob):
    try:
        migrate(name, blob)
    except ValueError:
        return
    raise AssertionError(f"accepted unrecognized {name} file")


def check_portraits():
    # The stock pictures archive has updp023.rim, etc. A translated
    # scenario overriding the key with upd023.tga blocks a peace offer.
    root = TOOLS.parent
    photos = re.compile(rb'(?m)^[ \t]*(\w+_PHOTO)[ \t]+"([^"]+)"')
    base = root / "ctp2_data"
    expected = dict(photos.findall((base / "english/gamedata/civ_str.txt").read_bytes()))
    assert expected[b"GREEK_DIPLOMAT_PHOTO"] == b"updp023.tga"
    assert expected[b"AFRICAN_MAN_PHOTO"] == b"updp050.tga"
    for path in base.glob("*/gamedata/civ_str.txt"):
        table = dict(photos.findall(path.read_bytes()))
        for key in expected:
            assert key in table, (path, key)
    # The unmodified master has these twelve overrides. AE-313 removes
    # them together. Reject partial application and any other stale name.
    scenarios = root / "Scenarios"
    stock = {
        (scenarios / pack / "scen0000" / lang / "gamedata/civ_str.txt",
         b"AFRICAN_MAN_PHOTO", b"upd050.tga")
        for pack in ("MagnificentSamurai", "NuclearDetente")
        for lang in ("chinese", "czech", "english", "french", "german", "polish")
    }
    stale = [(path, key, name)
             for path in scenarios.glob("*/scen0000/*/gamedata/civ_str.txt")
             for key, name in photos.findall(path.read_bytes())
             if re.fullmatch(rb"upd\d{3}\.tga", name, re.I)]
    if stale:
        assert set(stale) == stock and len(stale) == len(stock), stale
        print("Stock portrait references found (AE-313 not applied)")


def examples():
    check_portraits()
    # Keep retired keys even if their text is identical in an older table.
    old = 'UNIT "Gunner"\nCANADIANS_CITY_1 "Ottawa"\nLEADER "Old"\n'
    base = old.replace("CANADIANS_", "CANADIAN_")
    scenario = (old.replace("Old", "Anan") + 'NEW "Łódź 風"\n').encode()
    assert fallback(scenario, old, base) == (
        'CANADIANS_CITY_1 "Ottawa"\nLEADER "Anan"\nNEW "Łódź 風"\n').encode()

    units = b"UNIT_A {\n}\nUNIT_B {\n}\n"
    common = b"UNIT_BUILD_LIST_A {\n Unit UNIT_B\n Unit UNIT_C\n Unit UNIT_A\n}\n"
    assert build_lists(units, common, None) == common.replace(b" Unit UNIT_C\n", b"")
    local = b"UNIT_BUILD_LIST_A {\n Unit UNIT_A\n}\n"
    extra = b"UNIT_BUILD_LIST_B {\n Unit UNIT_B\n}\n"
    merged = build_lists(units, common + extra, local)
    assert merged.startswith(local) and extra in merged and b"UNIT_C" not in merged

    with tempfile.TemporaryDirectory() as temp:
        target = Path(temp) / "Scenarios"
        write_new(target, {Path("first.txt"): b"original"})
        try:
            write_new(target, {Path("second.txt"): b"copy"})
        except FileExistsError:
            pass
        else:
            raise AssertionError("merged with an existing installation")
        assert not (target / "second.txt").exists()
    refuses_unknown("WorldMaps", b"CTP0063\0")


def installed_templates(game, encoding):
    files = prepare(game, {}, encoding)
    for path, data in files.items():
        if path.suffix.lower() in {".txt", ".slc", ".ldl"}:
            text = data.decode("utf-8")
            assert not text.startswith("\ufeff") and "\0" not in text and "\x1a" not in text, path
    for name, digest in VERIFIED.items():
        pack = installed(installed(game, "Scenarios"), name)
        original = installed(installed(pack, "scen0000"), "savegame.c2g").read_bytes()
        refuses_unknown(name, original[:-1] + bytes([original[-1] ^ 1]))
        folder = Path(name) / "scen0000"
        header, body, _ = split_save(files[folder / "savegame.c2g"])
        assert sha256(body).hexdigest() == digest, name
        assert header[-920:] == original[len(header) - 920:len(header)], name
        assert files[Path(name) / "packlist.txt"].splitlines()[2] == b"1"
        assert files[folder / "scenario.txt"].splitlines()[0]
        if name != "WorldMaps":
            data = folder / "default/gamedata"
            units = set(re.findall(rb"(?m)^\s*(UNIT_\w+)\b(?=\s*\{)", files[data / "Units.txt"]))
            lists = files[folder / "default/aidata/UnitBuildLists.txt"]
            assert set(re.findall(rb"(?m)^\s*Unit\s+(UNIT_\w+)", lists)) <= units
            assert b"UNIT_BUILD_LIST_FLANKERS" in lists
            assert re.search(rb"(?m)^\s*CANADIANS_CITY_1\s", files[data / "civ_str.txt"])
            assert not re.search(rb"(?m)^\s*UNIT_MACHINE_GUNNER\s", files[data / "gl_str.txt"])
        print(name, "passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, help="also check four installed templates")
    parser.add_argument("--encoding", default="cp1252")
    args = parser.parse_args()
    examples()
    print("Stock scenario fallback and refusal tests passed")
    if args.game:
        installed_templates(args.game, args.encoding)
