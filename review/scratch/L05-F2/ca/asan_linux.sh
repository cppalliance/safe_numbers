#!/bin/bash
R=/work/libs/safe_numbers
I="-std=c++20 -w -I $R/include -I $R/review/harness -I /work -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT"
cd /tmp
g++ --version | head -1
try() { # name src V flags...
  n=$1; src=$2; v=$3; shift 3
  if g++ $I -DV=$v "$@" $R/review/scratch/L05-F2/ca/$src -o t_$n > t_$n.log 2>&1; then echo "$n: built; $(./t_$n | tail -1)"; else echo "$n: BUILD FAILED: $(grep -o 'attribute error: .*' t_$n.log | head -1)"; fi
}
try g3v4_asan guard3.cpp 4 -O2 -fsanitize=address
try g3v4_plain guard3.cpp 4 -O2
try g2v11_asan guard2.cpp 11 -O2 -fsanitize=address
try g2v10_asan guard2.cpp 10 -O2 -fsanitize=address
try g2v11_asan_O1 guard2.cpp 11 -O1 -fsanitize=address
try g2v11_plain guard2.cpp 11 -O2
try g3v1_asan guard3.cpp 1 -O2 -fsanitize=address
