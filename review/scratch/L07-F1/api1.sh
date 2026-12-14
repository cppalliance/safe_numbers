#!/bin/sh
# Compile-only probes: which expressions on float types compile (one TU each).
cd /Users/mattborland/Documents/boost/libs/safe_numbers
i=0
while IFS= read -r expr; do
  [ -z "$expr" ] && continue
  i=$((i+1))
  f=review/scratch/L07-F1/api_$i.cpp
  cat > $f <<EOT
#include <boost/safe_numbers.hpp>
#include <functional>
#include <unordered_set>
#include <cstdio>
using namespace boost::safe_numbers;
int main() { f32 a {1.5f}; f32 b {2.5f}; f64 c {1.5}; f64 d {2.5}; sat_f32 s {1.0f}; bounded_float<0.0f, 10.0f> bf {f32 {1.0f}}; bounded_float<0.0, 10.0> bd {f64 {1.0}};
  (void)a; (void)b; (void)c; (void)d; (void)s; (void)bf; (void)bd;
  $expr;
  return 0; }
EOT
  if review/harness/bin/sn-cxx ${CFG:-gcc-O2} $f -o review/scratch/L07-F1/api_$i.bin >/dev/null 2>&1; then r=COMPILES; else r=rejected; fi
  printf "%-10s %s\n" "$r" "$expr"
  rm -f $f review/scratch/L07-F1/api_$i.bin
done
