#!/bin/sh
# modes.sh <config> <flags...>: all 22 path cases built and run through one.sh; one summary line
cfg=$1; shift
res=$(seq 1 22 | xargs -P 6 -I{} review/scratch/L11-F4/h3/one.sh review/scratch/L11-F4/h3/paths.cpp {} "$cfg" "$@" | sort -n | grep -v 'builds run-rc=0 $' | cut -c1-140 | tr '\n' ';')
echo "$cfg [$*]: ${res:-all 22 build and return 0}"
