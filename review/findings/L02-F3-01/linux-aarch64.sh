#!/bin/sh
# Runs the L02-F3-01 reproducer through the review harness on Linux aarch64, inside a local
# container image. Run from the repo root of a checkout at <boost-root>/libs/safe_numbers.
#
#   sh review/findings/L02-F3-01/linux-aarch64.sh [image]
#
# The image (default clion/ubuntu-arm64/cpp-env:1.0: Ubuntu 24.04.1 aarch64, g++ 13.3.0,
# Ubuntu clang 18.1.3) needs g++ >= 13 and clang++. The Boost tree is mounted read-only and the
# container has no network. The harness and this finding are copied to /tmp inside the
# container, the harness's own sn-setup detects the toolchains there, and sn-matrix runs run.sh
# in every config. The controls then run in clang-O2 through run.sh with SN_REPRO_FLAGS.
img=${1:-clion/ubuntu-arm64/cpp-env:1.0}
[ -f include/boost/safe_numbers.hpp ] || { echo "run from the safe_numbers repo root" >&2; exit 2; }
repo=$(pwd -P)
root=$(cd ../.. && pwd -P)
docker run --rm --network none -v "$root":"$root":ro "$img" bash -lc "
  mkdir -p /tmp/sn/review/findings && cd /tmp/sn &&
  ln -s $repo/include include &&
  cp -r $repo/review/harness review/harness &&
  cp -r $repo/review/findings/L02-F3-01 review/findings/L02-F3-01 &&
  export BOOST_ROOT=$root &&
  { sh review/harness/bin/sn-setup > /tmp/setup.log 2>&1 || { echo 'sn-setup failed'; tail -30 /tmp/setup.log; exit 2; }; } &&
  echo \"host: \$(uname -s)-\$(uname -m); \$(g++ --version | head -n 1); \$(clang++ --version | head -n 1)\" &&
  sh review/harness/bin/sn-matrix review/findings/L02-F3-01/run.sh
  echo \"sn-matrix exit \$?\"
  for flags in -DSN_CONTROL_U128 -DSN_CONTROL_I64 -DSN_CONTROL_CHECKED -rtlib=compiler-rt -DBOOST_INT128_NO_BUILTIN_INT128; do
      res=\$(SN_REPRO_FLAGS=\$flags sh review/findings/L02-F3-01/run.sh clang-O2 2>&1); rc=\$?
      echo \"control clang-O2 \$flags: exit \$rc: \$(echo \"\$res\" | tail -n 1 | cut -c1-120)\"
  done"
