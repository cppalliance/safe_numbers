#!/bin/sh
# sn-g3.sh: gate G3 for safe_numbers. Runs the whole test/Jamfile with b2 on g++-16 and Apple Clang
# at the same time (fresh build directories), then the compile-fail diagnostics, and diffs both
# against a base. About 1.5 minutes.
#   [CXXSTD=20] sn-g3.sh STEM BASE_GCC BASE_CLANG
# Results: $WT/_runs/STEM-{gcc16,appleclang21}.{b2log,txt} and STEM-cf-{gcc,clang}.txt
set -u
B=/Users/mattborland/Documents/boost
SN=$B/libs/safe_numbers
BIN=$SN/review/remediation/bin
WT=/Users/mattborland/Documents/sn-remediation
stem=$1; base_gcc=$2; base_clang=$3
R=$WT/_runs
std=${CXXSTD:-20}

one()
{
    toolset=$1; id=$2; cxx=$3; fam=$4; base=$5
    bd=$WT/_b2/$stem-$id
    [ -e "$bd" ] && { echo "sn-g3: $bd exists, pick another stem" >&2; return 2; }
    "$BIN/jam-suite.sh" --lib-root "$SN" --boost "$B" --cxx "$cxx" --toolset "$fam" --std "$std" \
        --plan-only --out "$R/$stem-$id.plan" > "$R/$stem-$id.planlog" 2>&1
    (cd "$B" && ./b2 libs/safe_numbers/test toolset="$toolset" cxxstd="$std" -j7 --build-dir="$bd" \
        > "$R/$stem-$id.b2log" 2>&1)
    {
        echo "# safe_numbers b2 G3 $stem, rev $(git -C "$SN" rev-parse --short HEAD) dirty=$(git -C "$SN" status --porcelain -- include test | wc -l | tr -d ' '), $id, cxxstd=$std"
        /usr/bin/python3 -I "$BIN/b2-results.py" "$R/$stem-$id.b2log" --expect "$R/$stem-$id.plan"
    } > "$R/$stem-$id.txt"
    /usr/bin/python3 -I "$BIN/jam-diff.py" "$base" "$R/$stem-$id.txt" > "$R/$stem-$id.diff"
}

one gcc-16 gcc16 /opt/homebrew/bin/g++-16 gcc "$base_gcc" &
one clang appleclang21 /usr/bin/clang++ clang "$base_clang" &
wait
/usr/bin/python3 -I "$BIN/cf-diag.py" "$SN/include" gcc --ca > "$R/$stem-cf-gcc.txt" &
/usr/bin/python3 -I "$BIN/cf-diag.py" "$SN/include" clang > "$R/$stem-cf-clang.txt" &
wait
for id in gcc16 appleclang21; do
    echo "== $id: $(/usr/bin/python3 -I "$BIN/jam-diff.py" --counts "$R/$stem-$id.txt" | tr '\n' ' ')"
    cat "$R/$stem-$id.diff"
done
echo "== compile-fail entries that compile"
grep COMPILES "$R/$stem"-cf-*.txt || echo none
