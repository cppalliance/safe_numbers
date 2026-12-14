#!/bin/sh
# Validator probe: weak symbols defined under the same name in both objects of min.cpp.
# Run from the repo root.
. ./review/deps/$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)/env.sh
root=$(pwd -P)
docker run --rm -i --pull=never --network none --platform linux/amd64 \
    -v "$BOOST_ROOT":"$BOOST_ROOT":ro -v "$root":"$root":ro -w "$root" gcc:16 \
    sh -s -- "$BOOST_ROOT" review/verdicts/L08-F3-01/min.cpp <<'INNER' 2>&1 | grep -v "^WARNING: The requested image's platform"
boost=$1; src=$2
W="-Wno-template-body"
for opt in -O0 -O1 -O2; do
    base="$opt -w -I include -I $boost"
    g++ -std=c++26 $W $base -DPART=1 -c "$src" -o /tmp/s26_1.o || exit 2
    g++ -std=c++26 $W -mavx2 $base -DPART=2 -c "$src" -o /tmp/avx_2.o || exit 2
    g++ -std=c++23 $base -DPART=1 -c "$src" -o /tmp/a23_1.o || exit 2
    g++ -std=c++26 $W $base -DPART=2 -c "$src" -o /tmp/s26_2.o || exit 2
    for pair in "s26_1 avx_2" "a23_1 s26_2"; do
        set -- $pair
        nm --defined-only /tmp/$1.o | awk '$2 == "W" || $2 == "V" || $2 == "u" { print $3 }' | sort -u > /tmp/w1
        nm --defined-only /tmp/$2.o | awk '$2 == "W" || $2 == "V" || $2 == "u" { print $3 }' | sort -u > /tmp/w2
        comm -12 /tmp/w1 /tmp/w2 > /tmp/common
        echo "== $opt $1 + $2: weak symbols defined in both objects: $(wc -l < /tmp/common)"
        short='s/boost::safe_numbers:://g; s/detail:://g; s/unsigned_integer_basis<unsigned int, (overflow_policy)0>/u32/g'
        c++filt < /tmp/common | grep -c 'safe_numbers' | sed 's/^/   of which mention safe_numbers: /'
        # Layout-dependent library functions on the 8 lane vector (lambda instantiations dropped at -O0)
        if [ "$opt" = "-O0" ]; then
            c++filt < /tmp/common | grep 'simd::vec<' | sed "$short" | grep 'vec<u32, 8>' | grep -v 'lambda' | cut -c1-140 | sort -u | head -30
        else
            c++filt < /tmp/common | grep 'simd::vec<' | sed "$short" | cut -c1-140 | sort -u
        fi
    done
done
INNER
