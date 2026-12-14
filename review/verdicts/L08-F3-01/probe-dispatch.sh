#!/bin/sh
# Validator probe: dispatch.cpp (no simd::vec in any user signature) built as a baseline unit
# plus an -mavx2 unit, at several optimization settings, both link orders. Run from the repo root.
. ./review/deps/$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)/env.sh
root=$(pwd -P)
docker run --rm -i --pull=never --network none --platform linux/amd64 \
    -v "$BOOST_ROOT":"$BOOST_ROOT":ro -v "$root":"$root":ro -w "$root" gcc:16 \
    sh -s -- "$BOOST_ROOT" review/verdicts/L08-F3-01/dispatch.cpp <<'INNER' 2>&1 | grep -v "^WARNING: The requested image's platform"
boost=$1; src=$2
W="-Wno-template-body"
run() {
    /tmp/prog > /tmp/run.log 2>&1
    rc=$?
    printf '   [%s] rc=%s: ' "$1" "$rc"
    tr '\n' '|' < /tmp/run.log
    echo
}
for opt in "-O0" "-Og" "-O1" "-Os" "-O2" "-O2 -fPIC" "-O2 -fno-ipa-sra -fno-ipa-cp" "-O3"; do
    base="$opt -w -I include -I $boost -std=c++26 $W"
    g++ $base -DPART=1 -c "$src" -o /tmp/base_1.o || exit 2
    g++ $base -DPART=2 -c "$src" -o /tmp/base_2.o || exit 2
    g++ $base -mavx2 -DPART=2 -c "$src" -o /tmp/avx_2.o || exit 2
    nm --defined-only /tmp/base_1.o | awk '$2 == "W" { print $3 }' | sort -u > /tmp/w1
    nm --defined-only /tmp/avx_2.o | awk '$2 == "W" { print $3 }' | sort -u > /tmp/w2
    n=$(comm -12 /tmp/w1 /tmp/w2 | c++filt | grep -c 'simd::vec<')
    echo "== $opt: weak functions with simd::vec in the signature, defined in both objects: $n"
    comm -12 /tmp/w1 /tmp/w2 | c++filt | grep 'simd::vec<' | sed 's/boost::safe_numbers:://g; s/detail:://g' | cut -c1-150 | head -4
    g++ /tmp/base_1.o /tmp/base_2.o -o /tmp/prog || exit 2
    run "control: both baseline"
    g++ /tmp/base_1.o /tmp/avx_2.o -o /tmp/prog || exit 2
    run "mix: baseline, avx2"
    g++ /tmp/avx_2.o /tmp/base_1.o -o /tmp/prog || exit 2
    run "mix: avx2, baseline"
done
INNER
