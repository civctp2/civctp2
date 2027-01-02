#!/usr/bin/env python3
"""Check translation tables and the engine's UTF-8 resource reader."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]


def ids(path):
    return set(re.findall(rb'(?m)^([A-Za-z0-9_]+)[ \t]+"', path.read_bytes()))


# Console strings are appended by playtest builds after the shared game
# strings are indexed. Loading them earlier can change IDs in saved messages.
data = root / "ctp2_data"
for console in data.glob("*/gamedata/console_str.txt"):
    duplicates = ids(console) & ids(console.with_name("add_str.txt"))
    assert not duplicates, (console, sorted(duplicates))

# Complete translations disable default imports. Every save error needs
# a local entry even if this language was added after the UTF-8 conversion.
save_errors = {key for key in ids(data / "english/gamedata/err_str.txt")
               if key.startswith(b"SAVE_")}
for errors in data.glob("*/gamedata/err_str.txt"):
    missing = save_errors - ids(errors)
    assert not missing, (errors, sorted(missing))


binary = Path(sys.argv[1]).resolve()
subprocess.run([str(binary)], check=True)
examples = [(b"", 1), ("Białystok Київ Δίκη\r\n".encode(), 2),
            (b"\xef\xbb\xbftext", -1), (b"# comment\n\n\xff", -3),
            (b"valid\n\0", -2), (b"ok\r\n\x1aignored", -2)]
for count in range(16380, 16389):
    prefix = b"x\n" + b"a" * (count - 2)
    for symbol in ("Ő", "雨", "😺"):
        encoded = symbol.encode()
        examples.append((prefix + encoded, 2))
        examples.append((prefix + encoded[:-1], -2))
        examples.append((prefix + encoded + b"\n\xc0\xaf", -3))

with tempfile.TemporaryDirectory() as directory:
    path = Path(directory) / "translation.txt"
    for data, line in examples:
        path.write_bytes(data)
        result = subprocess.run([str(binary), path.name], cwd=directory,
                                text=True, capture_output=True)
        assert result.returncode == int(line < 0), (result, line)
        assert int(result.stdout.split()[0]) == abs(line), (result, line)
print(f"{len(examples)} resources checked by the engine reader")
