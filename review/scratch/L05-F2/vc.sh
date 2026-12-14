#!/bin/sh
# usage: vc.sh <name> <config> <flags...>
name=$1; cfg=$2; shift 2
if review/harness/bin/sn-cxx "$cfg" review/scratch/L05-F2/ca/valid_const.cpp -o /tmp/l05f2_modes/vc_$name -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT "$@" > /tmp/l05f2_modes/vc_$name.build 2>&1; then
    echo "$name: built; $(/tmp/l05f2_modes/vc_$name 2>&1 | tail -1) rc=$?"
else
    echo "$name: BUILD FAILED: $(grep -c 'declared with attribute error\|_compile_assert_fail' /tmp/l05f2_modes/vc_$name.build) assert hits; $(grep -m2 'error' /tmp/l05f2_modes/vc_$name.build | cut -c1-240)"
fi
