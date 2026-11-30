#!/bin/sh
# Builds one saved version from versions/ in a scratch copy of the repository,
# so the final design/ and software/ are left untouched.
#
#   sh scripts/build-version.sh <version folder> [make targets and variables]
#
# Examples:
#   sh scripts/build-version.sh versions/00-baseline verify
#   sh scripts/build-version.sh versions/04-write-only-sent-orders verify verify-rtl
#   sh scripts/build-version.sh versions/06-decode-from-message verify-rtl HLS_CLOCK_PERIOD=20
#
# With no targets it runs `make verify`. The scratch copy is
# $TMPDIR/a3-<version name> (or /tmp/a3-<version name>); it reuses this
# repository's tools/ folder if there is one (see `make tools`).
set -eu

repo=$(cd "$(dirname "$0")/.." && pwd)
version=${1:?usage: sh scripts/build-version.sh <version folder> [make targets]}
shift
version=${version%/}
if [ ! -d "$repo/$version/design" ] || [ ! -d "$repo/$version/software" ]; then
    echo "error: $version has no design/ and software/ of its own. (For the experiments that only change a Bambu option, see that folder's README.md.)" >&2
    exit 1
fi

work=${TMPDIR:-/tmp}
work=${work%/}/a3-$(basename "$version")
rm -rf "$work"
mkdir -p "$work"

# Everything except the parts that differ between versions...
rsync -a --exclude /.git --exclude /tools --exclude /build --exclude /versions \
      --exclude /results --exclude /design --exclude /software "$repo/" "$work/"
# ...then this version's design/ and software/.
cp -R "$repo/$version/design" "$repo/$version/software" "$work/"
if [ -d "$repo/tools" ]; then
    ln -s "$repo/tools" "$work/tools"
fi

echo "Building $(basename "$version") in $work"
cd "$work"
[ $# -gt 0 ] || set -- verify
make "$@"
