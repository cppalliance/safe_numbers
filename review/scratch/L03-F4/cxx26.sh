#!/bin/sh
# Runs every scouting battery under -std=c++26 on gcc-O2 and clang-fuzz (Clang 23).
run() {
    echo "## $1 c++26"
    SN_EXTRA="-std=c++26" review/scratch/L03-F4/probe.sh "review/scratch/L03-F4/$1.cpp" "$2" "$3" "gcc-O2 clang-fuzz" 2>&1 | sed 's/REJECTED\[[^]]*\]/REJECTED/g; s/\]//g'
}
run truthy 0 43
run ctor 1 82
run misc 1 32
run ctx 1 17
run s2s 0 13
run bytes 0 16
