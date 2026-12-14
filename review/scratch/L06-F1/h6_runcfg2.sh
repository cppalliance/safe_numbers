#!/bin/sh
# builds and runs all 16 parts for config $1 with extra flags $3.., tag $2
cfg=$1; tag=$2; shift; shift
R=/Users/mattborland/Documents/boost/libs/safe_numbers
for k in 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do
  (cd $R && review/harness/bin/sn-cxx $cfg /tmp/sn-L06F1-h6/h6_part$k.cpp -o /tmp/sn-L06F1-h6/${tag}_$k -I review/scratch/L06-F1 "$@" > /tmp/sn-L06F1-h6/build_${tag}_$k.log 2>&1 && /tmp/sn-L06F1-h6/${tag}_$k > /tmp/sn-L06F1-h6/run_${tag}_$k.log 2>&1; echo "rc=$?" >> /tmp/sn-L06F1-h6/run_${tag}_$k.log) &
done
wait
cat /tmp/sn-L06F1-h6/run_${tag}_*.log | grep VIOLATION | head -20
cat /tmp/sn-L06F1-h6/run_${tag}_*.log | grep -v 'rc=0' | grep -v '^cases' | head -20
cat /tmp/sn-L06F1-h6/run_${tag}_*.log | grep cases | awk -F'[= ]' -v c=$tag '{n+=$2; f+=$4} END {print c, "total cases", n, "failures", f}'
