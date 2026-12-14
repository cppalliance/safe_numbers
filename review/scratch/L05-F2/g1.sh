#!/bin/sh
# usage: g1.sh <case> <tag> <config> <flags...>
k=$1; tag=$2; cfg=$3; shift 3
if review/harness/bin/sn-cxx "$cfg" review/scratch/L05-F2/ca/guard1.cpp -o /tmp/l05f2_modes/g1_$k$tag -DCASE_$k -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT "$@" > /tmp/l05f2_modes/g1_$k$tag.build 2>&1; then
    echo "CASE_$k $tag: built; $(/tmp/l05f2_modes/g1_$k$tag 2>&1 | tail -1)"
else
    echo "CASE_$k $tag: BUILD FAILED: $(grep -o 'attribute error: .*\|_compile_assert_fail_[0-9]*' /tmp/l05f2_modes/g1_$k$tag.build | head -1)"
fi
