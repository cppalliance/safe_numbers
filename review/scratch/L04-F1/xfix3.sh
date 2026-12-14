#!/bin/sh
# Runs inside the x86-64 container: the two set2 TUs lost to the memory limit, one at a time.
X=/Users/mattborland/Documents/boost/libs/safe_numbers/review/scratch/L04-F1/xrun.sh
SN_SET2=1 sh $X x64gccS2 g++ i128 128 1 9 diff
SN_SET2=1 sh $X x64gccS2 g++ i128 128 1 3 diff
echo "xfix3 done"
