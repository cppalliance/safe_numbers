#!/bin/sh
# Builds and runs one source in a local image for each flag set in OPTS (separated by ';').
# No network, tree read-only. usage: OPTS='-O0;-O2' img_run.sh <image> <src> <compiler> [extra flags]
img=$1; src=$2; cxx=$3; shift 3
root=/Users/mattborland/Documents/boost
repo=$root/libs/safe_numbers
opts=${OPTS:--O0;-O2}
docker run --rm --pull=never --network none -v "$root":"$root":ro -e OPTS="$opts" "$img" sh -c "
cd /tmp; echo \"image $img: \$(uname -m), \$($cxx --version | head -1)\"
echo \"\$OPTS\" | tr ';' '\n' | while read -r opt; do
  echo \"== $cxx \$opt $*\"
  $cxx -std=c++20 \$opt $* -ffp-contract=off -w -I $repo/include -I $repo/review/harness -I $root $src -o t 2> err.log || { head -5 err.log; continue; }
  ./t | tail -\${TAILN:-4}
done" 2>&1 | grep -v 'WARNING: The requested'
