#!/usr/bin/env python3
"""Build standalone tests with a VS developer prompt or a C++11 toolchain."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CODE = ROOT / "ctp2_code"
TESTS = ROOT / "tests"
FILEIO = CODE / "gs/fileio"


def check_anet_ids():
    # Community game servers identify CtP2 by this value, even when two
    # individual rooms require different packet versions.
    for arch in ("", "ARM", "ARM64", "x64"):
        path = CODE / "ctp" / arch / "anet.inf"
        values = [line.strip() for line in path.read_bytes().splitlines()
                  if line.strip().startswith(b"SessionType=")]
        assert values == [b"SessionType=1504"], (path, values)
    for path, key in ((CODE / "net/io/net_anet.h", "CIV3_SPECIES"),
                      (CODE / "ui/netshell/netshell_game.h", "GAMEID")):
        values = [line.split()[2] for line in path.read_text("utf8").splitlines()
                  if line.split()[:2] == ["#define", key]]
        assert values == ["1504"], (path, values)
    print("Anet game ID 1504 verified in code and all four launch profiles")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--font", type=Path, help="also read the installed unifont.hex")
    args = parser.parse_args()
    check_anet_ids()
    win = os.name == "nt"
    cases = {
        "utf8": [FILEIO / "Utf8.cpp"],
        "save_path": [FILEIO / "SavePath.cpp", FILEIO / "Utf8.cpp"],
        "launch_options": [],
        "slic_text": [],
        "archive_record": [],
        "army_label": [],
        "net_text": [],
        "room_protocol": [],
        "map_text": [],
        "map_archive": [],
        "asset_path": [],
        "scenario_calendar": [],
        "scenario_display": [FILEIO / "SavePath.cpp", FILEIO / "Utf8.cpp"],
        "message_preview": [],
        "library_text": [],
        "hex_font": [],
        "unicode_text": [CODE / "ui/interface/String_Search.cpp",
                         FILEIO / "DisplayText.cpp", FILEIO / "Graphemes.cpp", FILEIO / "Utf8.cpp"],
    }
    tables = sorted(path.relative_to(ROOT) for directory in ("ctp2_data", "Scenarios")
                    for path in (ROOT / directory).rglob("Great_Library.txt"))
    if not tables:
        parser.error("No Great_Library.txt files found")
    if args.font and not args.font.is_file():
        parser.error("Font file not found")

    with tempfile.TemporaryDirectory(prefix="ctp2-utf8-") as directory:
        def run(*command, cwd=directory):
            subprocess.run([str(x) for x in command], cwd=cwd, check=True)

        library = CODE / "libs/utf8proc/utf8proc.c"
        if win:
            run("cl", "/nologo", "/O2", "/utf-8", "/W3", "/DUTF8PROC_STATIC",
                "/c", library)
            compiler = ["cl", "/nologo", "/utf-8", "/O2", "/EHsc", "/W4", "/WX",
                        "/D_CRT_SECURE_NO_WARNINGS", "/UNDEBUG"]
            obj = "utf8proc.obj"
        else:
            run(os.environ.get("CC", "cc"), "-O2", "-DUTF8PROC_STATIC", "-c", library)
            compiler = [os.environ.get("CXX", "c++"), "-std=c++11", "-O2", "-Wall",
                        "-Wextra", "-Werror", "-UNDEBUG"]
            obj = "utf8proc.o"
        cases["unicode_text"].append(obj)

        for name, sources in cases.items():
            print(f"Running {name}", flush=True)
            test = TESTS / (name + "_test.cpp")
            exe = Path(directory) / (name + ("_test.exe" if win else "_test"))
            output = ["/Fe:" + str(exe)] if win else ["-o", exe]
            run(*compiler, test, *sources, *output)
            if name == "utf8":
                run(sys.executable, TESTS / "utf8_resources_test.py", exe)
            elif name == "map_archive":
                run(sys.executable, "-B", TESTS / "convert_map_test.py", exe)
            elif name == "library_text":
                run(exe, *tables, cwd=ROOT)
            elif name == "hex_font" and args.font:
                run(exe, args.font.resolve())
            else:
                run(exe)
        run(sys.executable, "-B", TESTS / "stock_scenarios_test.py")
    print(f"Passed all {len(cases)} UTF-8 test programs")


if __name__ == "__main__":
    main()
