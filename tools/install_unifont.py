#!/usr/bin/env python3
"""Install an optional, unmodified GNU Unifont next to the game's regular fonts.

Supply the two release archives in --archives, or opt in to --download.
The game itself never needs network access. No files are replaced.
"""
import argparse
import gzip
import hashlib
from pathlib import Path
import tarfile
import urllib.request
from io import BytesIO

VERSION = "16.0.04"
BASE = f"https://ftp.gnu.org/gnu/unifont/unifont-{VERSION}/"
FONT = f"unifont_all-{VERSION}.hex.gz"
SOURCE = f"unifont-{VERSION}.tar.gz"
DIGESTS = {
    FONT: "20e8b505f602488697979eefc69857f7f6106bceab702f5ac559f4f84e0e7494",
    SOURCE: "2bd4e4679757126f48e1bf2c1be40b09aa92162bfedda4683ce5fbc70a2a5972",
}


def get_archive(name, directory):
    if directory:
        data = (directory / name).read_bytes()
    else:
        with urllib.request.urlopen(BASE + name, timeout=90) as response:
            data = response.read(40 * 1024 * 1024)
    if hashlib.sha256(data).hexdigest() != DIGESTS[name]:
        raise SystemExit(f"Unexpected SHA-256 for {name}")
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path, help="directory containing ctp2_data")
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--archives", type=Path, help=f"directory with {FONT} and {SOURCE}")
    source.add_argument("--download", action="store_true", help=f"fetch both from {BASE}")
    args = parser.parse_args()
    fonts = args.game / "ctp2_data/default/uidata/fonts"
    if not fonts.is_dir() or fonts.resolve() != args.game.resolve() / "ctp2_data/default/uidata/fonts":
        raise SystemExit("Expected the game's existing local fonts directory")

    data = get_archive(SOURCE, args.archives)
    with tarfile.open(fileobj=BytesIO(data), mode="r:gz") as archive:
        def read(name):
            return archive.extractfile(f"unifont-{VERSION}/" + name).read()

        makefile = read("font/Makefile").decode("utf-8")
        copyright_text = makefile.split('COPYRIGHT = "', 1)[1].split('"', 1)[0].replace("\\\n", "")
        notice = f"GNU Unifont {VERSION}\n{copyright_text}\n\n{BASE + FONT}\n{BASE + SOURCE}\n"
        files = {
            "Unifont-COPYING.txt": read("COPYING"),
            "Unifont-OFL-1.1.txt": read("OFL-1.1.txt"),
            "Unifont-NOTICE.txt": notice.encode("utf-8"),
        }
    files["unifont.hex"] = gzip.decompress(get_archive(FONT, args.archives))

    pending = []
    for name, contents in files.items():
        dest = fonts / name
        if dest.is_symlink() or (dest.exists() and dest.read_bytes() != contents):
            raise SystemExit(f"Will not replace {dest}")
        if not dest.exists():
            pending.append((dest, contents))
    for dest, contents in pending:
        with dest.open("xb") as out:
            out.write(contents)
    print(fonts, len(pending), "files installed", hashlib.sha256(files["unifont.hex"]).hexdigest())


if __name__ == "__main__":
    main()
