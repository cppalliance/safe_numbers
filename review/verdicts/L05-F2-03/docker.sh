#!/bin/sh
# Validator helper: run linux.sh in a local container image. No network. Read-only mounts of
# the Boost include directories and of this directory only.
# Usage: docker.sh <image> <compiler>
img=$1; cxx=${2:-clang++}
dir=$(cd "$(dirname "$0")" && pwd)
libs=$(cd "$dir/../../../.." && pwd)
m=""
for l in safe_numbers int128 charconv core throw_exception config assert static_assert; do
    [ -d "$libs/$l/include" ] && m="$m -v $libs/$l/include:/inc/$l:ro"
done
# shellcheck disable=SC2086
docker run --rm --network none $m -v "$dir":/v:ro "$img" sh /v/linux.sh "$cxx"
