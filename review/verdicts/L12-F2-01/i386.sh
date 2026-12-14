#!/bin/sh
# Validator's own i686 runs of min.cpp and bare.cpp (inside clion/alpine-i386/cpp-env:1.0).
# Usage (in the container, cwd = repo root): sh review/verdicts/L12-F2-01/i386.sh <boost-root>
root=$1
v=review/verdicts/L12-F2-01
echo "uname -m: $(uname -m)"
g++ --version | head -n 1
clang++ --version | head -n 1
echo "gcc configure: $(g++ -v 2>&1 | grep -o -- '--with-arch=[^ ]*\|--with-fpmath=[^ ]*\|--with-tune=[^ ]*' | tr '\n' ' ')"
echo "gcc default fpmath: $(g++ -Q --help=target 2>/dev/null | grep -- '-mfpmath' | tr -s ' ')"

run() {
    label=$1; src=$2; shift 2
    if "$@" -std=c++20 -ffp-contract=off -w -I include -I "$root" "$v/$src" -o /tmp/t 2> /tmp/err; then
        /tmp/t > /tmp/out 2>&1; rc=$?
        echo "[$label] rc=$rc"
        sed 's/^/    /' /tmp/out
    else
        echo "[$label] BUILD ERROR"; head -n 5 /tmp/err
    fi
}

for cxx in g++ clang++; do
    run "$cxx bare -O0 sse" bare.cpp $cxx -O0 -msse2 -mfpmath=sse
    run "$cxx bare -O2 sse" bare.cpp $cxx -O2 -msse2 -mfpmath=sse
    run "$cxx min -O0 sse"  min.cpp  $cxx -O0 -msse2 -mfpmath=sse
    run "$cxx min -O1 sse"  min.cpp  $cxx -O1 -msse2 -mfpmath=sse
    run "$cxx min -O2 sse"  min.cpp  $cxx -O2 -msse2 -mfpmath=sse
    run "$cxx min -O2 -fno-inline sse" min.cpp $cxx -O2 -fno-inline -msse2 -mfpmath=sse
    run "$cxx min -O0 (image default flags)" min.cpp $cxx -O0
    run "$cxx min -O2 (image default flags)" min.cpp $cxx -O2
done
run "g++ min -O0 x87 math" min.cpp g++ -O0 -mfpmath=387
run "g++ min -O2 x87 math" min.cpp g++ -O2 -mfpmath=387
run "g++ bare -O2 x87 math" bare.cpp g++ -O2 -mfpmath=387
