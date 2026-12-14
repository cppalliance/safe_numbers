#!/bin/sh
# Validator probes: layout table, raw std::simd link, warnings, LTO. Run from the repo root.
. ./review/deps/$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)/env.sh
root=$(pwd -P)
docker run --rm -i --pull=never --network none --platform linux/amd64 \
    -v "$BOOST_ROOT":"$BOOST_ROOT":ro -v "$root":"$root":ro -w "$root" gcc:16 \
    sh -s -- "$BOOST_ROOT" review/verdicts/L08-F3-01 <<'INNER' 2>&1 | grep -v "^WARNING: The requested image's platform"
boost=$1; d=$2
W="-Wno-template-body"
inc="-I include -I $boost"

echo "#### 1. layout per build"
for f in "-std=c++23" "-std=c++26 $W" "-std=c++26 $W -mavx2" "-std=c++26 $W -DBOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND"; do
    echo "== $f"
    g++ $f -O2 -w $inc "$d/layout.cpp" -o /tmp/layout && /tmp/layout
done

echo "#### 2. raw std::simd::vec<unsigned, 8> across a baseline unit and an -mavx2 unit"
g++ -std=c++26 -O2 -w -DPART=1 -c "$d/raw.cpp" -o /tmp/r1.o
g++ -std=c++26 -O2 -w -mavx2 -DPART=2 -c "$d/raw.cpp" -o /tmp/r2.o
g++ /tmp/r1.o /tmp/r2.o -o /tmp/raw 2>&1 | grep -v '^collect2\|^/usr/bin/ld: /tmp' | cut -c1-200
echo "link status of the raw program: $?  (binary exists: $([ -x /tmp/raw ] && echo yes || echo no))"
echo "control, both units baseline:"
g++ -std=c++26 -O2 -w -DPART=2 -c "$d/raw.cpp" -o /tmp/r2b.o && g++ /tmp/r1.o /tmp/r2b.o -o /tmp/rawc && /tmp/rawc

echo "#### 3. diagnostics of the wrapper mix with warnings on (-Wall -Wextra, no -w), -O1"
g++ -std=c++26 $W -O1 -Wall -Wextra $inc -DPART=1 -c "$d/min.cpp" -o /tmp/m1.o > /tmp/d1.log 2>&1; echo "part 1 c++26:        rc=$? lines=$(wc -l < /tmp/d1.log)"
g++ -std=c++26 $W -O1 -Wall -Wextra -mavx2 $inc -DPART=2 -c "$d/min.cpp" -o /tmp/m2.o > /tmp/d2.log 2>&1; echo "part 2 c++26 -mavx2: rc=$? lines=$(wc -l < /tmp/d2.log)"
g++ -std=c++23 -O1 -Wall -Wextra $inc -DPART=1 -c "$d/min.cpp" -o /tmp/m3.o > /tmp/d3.log 2>&1; echo "part 1 c++23:        rc=$? lines=$(wc -l < /tmp/d3.log)"
g++ -std=c++26 $W -O1 -Wall -Wextra $inc -DPART=2 -c "$d/min.cpp" -o /tmp/m4.o > /tmp/d4.log 2>&1; echo "part 2 c++26:        rc=$? lines=$(wc -l < /tmp/d4.log)"
cat /tmp/d1.log /tmp/d2.log /tmp/d3.log /tmp/d4.log | grep -E 'warning|note|error' | sort | uniq -c | cut -c1-220 | head -20
g++ /tmp/m1.o /tmp/m2.o -o /tmp/mix1 > /tmp/l.log 2>&1; echo "link mix 1: rc=$? lines=$(wc -l < /tmp/l.log)"; /tmp/mix1; echo "run mix 1: rc=$?"
g++ /tmp/m3.o /tmp/m4.o -o /tmp/mix2 > /tmp/l.log 2>&1; echo "link mix 2: rc=$? lines=$(wc -l < /tmp/l.log)"; /tmp/mix2; echo "run mix 2: rc=$?"

echo "#### 4. -flto (GCC reports ODR type mismatches at link time under LTO): does it catch the mix?"
g++ -std=c++26 $W -O2 -flto $inc -DPART=1 -c "$d/min.cpp" -o /tmp/t1.o > /tmp/t1.log 2>&1; echo "compile of the c++26 unit with -flto: rc=$?"
grep -m 1 'internal compiler error' /tmp/t1.log | cut -c1-200
g++ -std=c++23 -O2 -flto $inc -DPART=1 -c "$d/min.cpp" -o /tmp/t3.o > /tmp/t3.log 2>&1; echo "compile of the c++23 unit with -flto: rc=$?"
INNER
