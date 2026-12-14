#!/bin/sh
# Sets the harness up in a local Linux image (copy under /tmp, tree read-only, no network) and runs
# the L02-F3 probes there. usage: linux_run.sh <image> <tag>
img=$1; tag=$2
root=/Users/mattborland/Documents/boost
repo=$root/libs/safe_numbers
out=$repo/review/scratch/L02-F3/linux-$tag
mkdir -p "$out"
docker run --rm --network none -v "$root":"$root":ro -v "$out":/out "$img" bash -lc "
  mkdir -p /tmp/sn/review/scratch && cd /tmp/sn &&
  ln -s $repo/include include &&
  cp -r $repo/review/harness review/harness &&
  mkdir -p review/scratch/L02-F3 && cp $repo/review/scratch/L02-F3/*.cpp review/scratch/L02-F3/ &&
  export BOOST_ROOT=$root &&
  { sh review/harness/bin/sn-setup > /out/setup.log 2>&1 || { echo 'sn-setup failed'; exit 2; }; } &&
  echo \"host: \$(uname -s)-\$(uname -m); \$(g++ --version | head -n 1); \$(clang++ --version | head -n 1)\" &&
  S=review/scratch/L02-F3 &&
  one() { cfg=\$1; src=\$2; args=\$3; shift 3; if review/harness/bin/sn-cxx \$cfg \$S/\$src.cpp -o /tmp/bin \"\$@\" > /tmp/build.log 2>&1; then ASAN_OPTIONS=detect_leaks=0 /tmp/bin \$args > /tmp/run.log 2>&1; rc=\$?; echo \"\$cfg \$src \$* rc=\$rc: \$(tail -n 1 /tmp/run.log | cut -c1-160) san=\$(grep -c -E 'runtime error|AddressSanitizer|Assertion' /tmp/run.log)\"; if [ \$rc -ne 0 ]; then head -n 12 /tmp/run.log; fi; else echo \"\$cfg \$src \$* BUILD FAILED: \$(grep -m 1 -E 'error|undefined' /tmp/build.log | cut -c1-200)\"; fi; return 0; } &&
  one gcc-ubsan fz128_drv '60 32' -fsanitize=address &&
  one clang-ubsan fz128_drv '90 33' -rtlib=compiler-rt &&
  one clang-asan fz128_drv '60 34' -rtlib=compiler-rt &&
  one gcc-ubsan fz128_drv '60 35' -DBOOST_INT128_NO_BUILTIN_INT128 &&
  one clang-ubsan fz128_drv '60 36' -DBOOST_INT128_NO_BUILTIN_INT128 &&
  one gcc-O0 h5_surface '' &&
  one gcc-ubsan h5_surface '' -D_GLIBCXX_ASSERTIONS &&
  one clang-asan h5_surface '' -rtlib=compiler-rt &&
  one clang-ubsan h5_surface '' -rtlib=compiler-rt &&
  one gcc-ubsan h3_rand '200' &&
  one clang-ubsan h3_rand '200' -rtlib=compiler-rt &&
  one gcc-ubsan h6_widen '' &&
  one clang-ubsan h6_widen '' -rtlib=compiler-rt
  echo DONE" > "$out/result2.txt" 2>&1
