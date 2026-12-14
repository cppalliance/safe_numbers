#!/bin/sh
# Syntax-check every example and a few extra snippets with GCC 16.
BR=/Users/mattborland/Documents/boost
LIB=$BR/libs/safe_numbers
OUT=$LIB/review/scratch/contract/ex
: > $OUT/results.txt
for f in $LIB/examples/*.cpp; do
  n=$(basename $f .cpp)
  if /opt/homebrew/bin/g++-16 -std=c++20 -fsyntax-only -I $LIB/include -I $BR $f >/dev/null 2>$OUT/$n.err; then
    echo "$n: OK" >> $OUT/results.txt
  else
    echo "$n: FAIL: $(grep -m1 'error' $OUT/$n.err | cut -c1-160)" >> $OUT/results.txt
  fi
done
echo "examples done" >> $OUT/results.txt
