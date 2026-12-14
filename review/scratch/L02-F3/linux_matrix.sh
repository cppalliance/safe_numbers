#!/bin/sh
# Sets the review harness up inside a local Linux image (on a copy under /tmp; the mounted tree is
# read-only, no network) and runs sn-matrix on one finding there.
# usage: linux_matrix.sh <image> <finding dir relative to the repo root> [config...]
img=$1; finding=$2; shift 2
root=/Users/mattborland/Documents/boost
repo=$root/libs/safe_numbers
docker run --rm --network none -v "$root":"$root":ro "$img" bash -lc "
  mkdir -p /tmp/sn/review/findings && cd /tmp/sn &&
  ln -s $repo/include include &&
  cp -r $repo/review/harness review/harness &&
  cp -r $repo/$finding review/findings/f &&
  export BOOST_ROOT=$root &&
  { sh review/harness/bin/sn-setup > /tmp/setup.log 2>&1 || { echo 'sn-setup failed'; tail -30 /tmp/setup.log; exit 2; }; } &&
  echo \"host: \$(uname -s)-\$(uname -m); \$(g++ --version | head -1); \$(clang++ --version | head -1)\" &&
  cat review/deps/*/configs.txt | cut -c1-150 &&
  sh review/harness/bin/sn-matrix review/findings/f/run.sh $*; echo \"sn-matrix exit \$?\"" 2>&1 | grep -v "WARNING: The requested"
