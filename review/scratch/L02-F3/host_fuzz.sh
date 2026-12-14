#!/bin/sh
S=review/scratch/L02-F3
{
review/harness/bin/sn-cxx clang-fuzz $S/fz128_drv.cpp -o $S/fz128.cf 2>&1 | grep -m3 error
$S/fz128.cf 100 21 2>&1 | tail -3
review/harness/bin/sn-cxx clang-fuzz $S/fz128_drv.cpp -o $S/fz128.cf.nb -DBOOST_INT128_NO_BUILTIN_INT128 2>&1 | grep -m3 error
$S/fz128.cf.nb 100 22 2>&1 | tail -3
SN_FUZZ_SKIP=C.BOUNDED.CONV.2 sh review/harness/fuzz/run.sh conversions 120 2>&1 | tail -6
echo DONE
} > $S/host_fuzz.log 2>&1
