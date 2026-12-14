#!/bin/sh
# Validator probe: big.cpp (no simd::vec in any user signature) at plain -O2 and -O3, with 16
# steps and with 128 steps (-DBIG). Baseline unit plus -mavx2 unit, both -std=c++26.
# Run from the repo root.
. ./review/deps/$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)/env.sh
root=$(pwd -P)
docker run --rm -i --pull=never --network none --platform linux/amd64 \
    -v "$BOOST_ROOT":"$BOOST_ROOT":ro -v "$root":"$root":ro -w "$root" gcc:16 \
    sh -s -- "$BOOST_ROOT" review/verdicts/L08-F3-01/big.cpp <<'INNER' 2>&1 | grep -v "^WARNING: The requested image's platform"
boost=$1; src=$2
W="-Wno-template-body"
run() {
    /tmp/prog > /tmp/run.log 2>&1
    rc=$?
    printf '   [%s] rc=%s: ' "$1" "$rc"
    tr '\n' '|' < /tmp/run.log
    echo
}
for size in "-DSMALL" "-DBIG"; do
    for opt in "-O2" "-O3"; do
        # -Wno-psabi: the multiplication check widens into 64-bit lanes (simd.adoc:78-79)
        base="$opt $size -w -Wno-psabi -std=c++26 $W -I include -I $boost"
        g++ $base -DPART=1 -c "$src" -o /tmp/base_1.o 2> /dev/null || exit 2
        g++ $base -DPART=2 -c "$src" -o /tmp/base_2.o 2> /dev/null || exit 2
        g++ $base -mavx2 -DPART=2 -c "$src" -o /tmp/avx_2.o 2> /dev/null || exit 2
        nm --defined-only /tmp/base_1.o | awk '$2 == "W" { print $3 }' | sort -u > /tmp/w1
        nm --defined-only /tmp/avx_2.o | awk '$2 == "W" { print $3 }' | sort -u > /tmp/w2
        echo "== $opt $size: weak functions with simd::vec in the signature, defined in both objects: $(comm -12 /tmp/w1 /tmp/w2 | c++filt | grep -c 'simd::vec<')"
        comm -12 /tmp/w1 /tmp/w2 | c++filt | grep 'simd::vec<' | sed 's/boost::safe_numbers:://g; s/detail:://g' | cut -c1-150 | head -6
        g++ /tmp/base_1.o /tmp/base_2.o -o /tmp/prog || exit 2
        run "control: both baseline"
        g++ /tmp/base_1.o /tmp/avx_2.o -o /tmp/prog || exit 2
        run "mix: baseline, avx2"
        g++ /tmp/avx_2.o /tmp/base_1.o -o /tmp/prog || exit 2
        run "mix: avx2, baseline"
    done
done
INNER
