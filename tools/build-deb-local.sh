#!/bin/bash

## builds the .deb package locally, the same way .gitlab-ci.yml does it, without
## needing GitLab CI itself. Only covers the builder stage (compiling ctp2 and
## packing /opt/ctp2/ into a .deb) - the install stage's ctp2CD/ overlay needs a
## private artifact and is not reproducible locally.
## usage: tools/build-deb-local.sh [BTYP]   (BTYP defaults to plain; e.g. debug)

set -e

BTYP=${1:-plain}
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)

docker build --target builder --build-arg BTYP="$BTYP" -t ctp2-builder:"$BTYP" "$root"

## dpkg-deb needs real Unix permission bits on the control directory; chmod is
## a no-op on an NTFS-3G bind mount, so stage debian/ on a native filesystem
## instead of bind-mounting it straight from the (possibly NTFS-hosted) repo
staging=$(mktemp -d)
trap 'rm -rf "$staging"' EXIT
cp -r "$root/debian" "$staging/debian"

mkdir -p "$root/deb"
docker run --rm \
    --volume "$staging/debian/":/debian/ \
    --volume "$root/deb/":/deb/ \
    --volume "$root/tools/build-deb.sh":/tools/build-deb.sh:ro \
    ctp2-builder:"$BTYP" \
    tools/build-deb.sh "$BTYP"

echo "Built $root/deb/ctp2-$BTYP.deb"
