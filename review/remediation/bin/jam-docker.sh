#!/bin/sh
# jam-docker.sh: run jam-suite.sh inside a container image.
# usage: jam-docker.sh IMAGE JAM_SUITE_OPTIONS...
# The plan is made on the host (python3) and the container runs it with plain sh.
# --lib-root, --boost, --toolset and --out are required. Everything is mounted at
# the same absolute path as on the host, so no path is rewritten. The directories
# of --out and --log-dir must be under WT/_runs (the only writable mount).
# Do not pass --platform: the cpp-env images pick their architecture.
set -u
WT=${WT:-/Users/mattborland/Documents/sn-remediation}
BIN=$(cd "$(dirname "$0")" && pwd)

if [ $# -lt 2 ]; then
    sed -n '2,8p' "$0"
    exit 2
fi
IMAGE=$1
shift

LIB=
BOOST=
TOOLSET=
OUT=
prev=
for a in "$@"; do
    case $prev in
        --lib-root) LIB=$a;;
        --boost) BOOST=$a;;
        --toolset) TOOLSET=$a;;
        --out) OUT=$a;;
    esac
    prev=$a
done
if [ -z "$LIB" ] || [ -z "$BOOST" ] || [ -z "$TOOLSET" ] || [ -z "$OUT" ]; then
    echo "jam-docker: need --lib-root, --boost, --toolset and --out" >&2
    exit 2
fi

PLAN=$OUT.plan
"$BIN/jam-suite.sh" --lib-root "$LIB" --boost "$BOOST" --toolset "$TOOLSET" \
    --target-os linux --plan-only --out "$PLAN" || exit 2

REV=$(git -C "$LIB" rev-parse --short HEAD 2>&1 || echo unknown)
# The container cannot run git on the read-only mounts, so record the revisions here.
for d in config core assert throw_exception type_traits test charconv random int128 math multiprecision; do
    if [ -d "$BOOST/libs/$d" ]; then
        r=$(git -C "$BOOST/libs/$d" rev-parse --short HEAD 2>&1 || echo unknown)
        m=$(git -C "$BOOST/libs/$d" status --porcelain --untracked-files=no 2>&1 | wc -l | tr -d ' ')
        set -- "$@" --note "dep: $d $r modified-files=$m"
    fi
done

exec docker run --rm \
    -v "$BOOST:$BOOST:ro" -v "$WT:$WT:ro" -v "$WT/_runs:$WT/_runs" \
    "$IMAGE" sh "$BIN/jam-suite.sh" --plan "$PLAN" \
    --note "image: $IMAGE" --note "host lib-rev: $REV" "$@"
