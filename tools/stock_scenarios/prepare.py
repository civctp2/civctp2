#!/usr/bin/env python3
"""Build a new Scenarios directory from the four original CtP2 templates."""

import argparse
from pathlib import Path
import re

from template import FIELDS, migrate, require

ROOT = Path(__file__).resolve().parents[2]


def installed(folder, name):
    """The CD and the Linux installer differ in case, e.g. SCEN0000."""
    matches = [p for p in folder.iterdir() if p.name.lower() == name.lower()]
    require(len(matches) == 1, f"Expected exactly one {name} under {folder}")
    return matches[0]


def calendar(path, encoding):
    text = path.read_bytes().decode(encoding)
    lines = text.splitlines()
    require(any(lines) and all(not row or re.fullmatch(r"[0-9]+,[^\0]+", row)
                               for row in lines), f"Invalid calendar in {path}")
    return text.encode("utf-8")


def caption(path):
    lines = path.read_bytes().decode("utf-8").splitlines()
    require(len(lines) >= 2 and lines[0] and lines[1], f"Incomplete title in {path}")
    return (lines[0] + "\n" + lines[1] + "\n").encode("utf-8")


def fallback(scenario, original, current):
    # These two stock dictionaries have one entry per line. A complete
    # English copy would override translated, ordinary units and cities.
    # The game's second StringDB pass supplies unchanged local strings.
    row = re.compile(r'^[ \t]*([\w.]+)[ \t]*"([^"]*)"', re.MULTILINE)
    shared = set(row.findall(current))
    current_keys = {key for key, _ in shared}
    regular = set(row.findall(original)) | shared
    output = []
    for line in scenario.decode("utf-8").splitlines():
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        match = row.match(line)
        require(match and line.count('"') == 2, "Expected one stock string per line")
        if match[1] not in current_keys or match.groups() not in regular:
            output.append(line.rstrip())
    return ("\n".join(output) + "\n").encode("utf-8")


def build_lists(units, common, local):
    # Keep unit and list ordering. Old templates can lack units mentioned
    # by current lists, or a list required by current strategies.
    present = set(re.findall(rb"(?m)^\s*(UNIT_\w+)\b(?=\s*\{)", units))
    require(present, "No unit definitions found")
    group = re.compile(rb"(?ms)^(UNIT_BUILD_LIST_\w+)\s*\{.*?^\}")
    entry = re.compile(rb"(?m)^[ \t]*Unit[ \t]+(UNIT_\w+)[ \t]*\r?\n")
    if local is None:
        return entry.sub(lambda m: m[0] if m[1] in present else b"", common)

    known = {m[1] for m in group.finditer(local)}
    for match in group.finditer(common):
        if match[1] not in known:
            local += b"\n\n" + match[0] + b"\n"
    require(set(entry.findall(local)) <= present, "Unresolved scenario unit list")
    return local


def add_text_fallback(files, scen, base, encoding):
    english = scen / "english/gamedata"
    default = scen / "default/gamedata"
    # Some packs already ship the shared strings in default/gamedata.
    # Reduce even those dictionaries to scenario-specific entries.
    if default / "scen_str.txt" not in files:
        files[default / "scen_str.txt"] = files[english / "scen_str.txt"]
    for file in ("gl_str.txt", "civ_str.txt"):
        current = (ROOT / "ctp2_data/english/gamedata" / file).read_text(encoding="utf-8")
        original = installed(base, file).read_bytes().decode(encoding)
        source = default / file if default / file in files else english / file
        files[default / file] = fallback(files[source], original, current)


def prepare(game, extra, encoding):
    source = installed(game, "Scenarios")
    base = installed(installed(installed(game, "ctp2_data"), "english"), "gamedata")
    lists = Path("default/aidata/UnitBuildLists.txt")
    common = (ROOT / "ctp2_data" / lists).read_bytes()
    files = {}
    for name in FIELDS:
        pack = Path(name)
        scen = pack / "scen0000"
        original = installed(source, name)
        folder = installed(original, "scen0000")
        saved = installed(folder, "savegame.c2g")
        template = migrate(name, saved.read_bytes())
        resources = ROOT / "Scenarios" / name
        for path in resources.rglob("*"):
            if path.is_file() and path.suffix.lower() in {".txt", ".slc", ".tga", ".ldl"}:
                files[pack / path.relative_to(resources)] = path.read_bytes()
        files[scen / "savegame.c2g"] = template
        files[pack / "Activision.txt"] = b""
        files[pack / "packicon.tga"] = installed(original, "packicon.tga").read_bytes()
        files[scen / "scenicon.tga"] = installed(folder, "scenicon.tga").read_bytes()
        files[pack / "packlist.txt"] = caption(resources / "english/packlist.txt") + b"1\n"
        if scen / "scenario.txt" not in files:
            files[scen / "scenario.txt"] = caption(resources / "scen0000/english/scenario.txt")

        if name == "WorldMaps":
            files[scen / "default/gamedata/scenario.slc"] = b"// Scenario script for Earth\n"
            continue

        add_text_fallback(files, scen, base, encoding)
        units = files[scen / "default/gamedata/Units.txt"]
        files[scen / lists] = build_lists(units, common, files.get(scen / lists))
        dates = "turnlength.txt"
        files[scen / dates] = calendar(installed(folder, dates), encoding)
        for language, root in extra.items():
            parent = installed(installed(installed(root, "Scenarios"), name), "scen0000")
            labels = calendar(installed(parent, dates), encoding)
            if labels != files[scen / dates]:
                files[scen / language / dates] = labels
    return files


def write_new(output, files):
    output.mkdir(exist_ok=False)
    for name, data in files.items():
        path = output / name
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("xb") as target:
            target.write(data)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path, help="installed game containing the stock templates")
    parser.add_argument("output", type=Path, help="new directory outside the installation")
    parser.add_argument("--calendar", metavar="LANGUAGE=GAME", action="append", default=[],
                        help="read additional local calendar files from another installation")
    parser.add_argument("--encoding", default="cp1252",
                        help="source encoding of the stock text files (default cp1252)")
    args = parser.parse_args()
    try:
        extra = {}
        for item in args.calendar:
            lang, sep, folder = item.partition("=")
            require(sep and folder and re.fullmatch(r"[a-zA-Z0-9_-]+", lang),
                    "Expected LANGUAGE=GAME")
            require(lang.lower() not in extra, "Duplicate calendar language")
            extra[lang.lower()] = Path(folder)
        output = args.output.resolve()
        require(not output.exists(), f"Output already exists: {output}")
        for root in (args.game, ROOT / "Scenarios", *extra.values()):
            require(root.resolve() not in output.parents, "Choose an output outside the source")
        # Validate all four templates and prepare every file before writing.
        files = prepare(args.game, extra, args.encoding)
        write_new(output, files)
    except (OSError, ValueError, LookupError) as error:
        parser.error(str(error))
    print(f"Wrote {len(files)} files for {len(FIELDS)} scenarios to {output}")


if __name__ == "__main__":
    main()
