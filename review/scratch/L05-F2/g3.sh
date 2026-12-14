#!/bin/sh
v=$1; tag=$2; cfg=$3; shift 3
if review/harness/bin/sn-cxx "$cfg" review/scratch/L05-F2/ca/guard3.cpp -o /tmp/l05f2_modes/g3_$v$tag -DV=$v -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT "$@" > /tmp/l05f2_modes/g3_$v$tag.build 2>&1; then
    echo "V=$v $tag: built; $(/tmp/l05f2_modes/g3_$v$tag 2>&1 | tail -1)"
else
    echo "V=$v $tag: BUILD FAILED: $(grep -o 'attribute error: .*\|_compile_assert_fail_[0-9]*' /tmp/l05f2_modes/g3_$v$tag.build | head -1)"
fi
