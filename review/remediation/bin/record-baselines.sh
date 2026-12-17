#!/bin/sh
# record-baselines.sh: record the origin/develop baselines on the host compilers.
# usage: record-baselines.sh [random|core|charconv|int128|int256|decimal ...]
#   (default: random core charconv)
# Result files go to review/remediation/baseline/, logs to $WT/_runs/<stem>/.
set -u
BOOST=/Users/mattborland/Documents/boost
WT=/Users/mattborland/Documents/sn-remediation
RD=$BOOST/libs/safe_numbers/review/remediation
GXX=/opt/homebrew/bin/g++-16
CLX=/usr/bin/clang++
LIBS=${*:-random core charconv}

run_one()
{
    lib=$1; rev=$2; tc=$3; cxx=$4; fam=$5; tlib=$6; std=$7; opt=$8
    stem=$lib-$rev-$tc-cxx$std-${opt#-}
    "$RD/bin/jam-suite.sh" --lib-root "$WT/$lib-base" --boost "$BOOST" --cxx "$cxx" \
        --toolset "$fam" --std "$std" --opt "$opt" --jobs 14 --timeout 300 \
        --test-lib "$tlib" --out "$RD/baseline/$stem.txt" --log-dir "$WT/_runs/$stem" \
        > "$WT/_runs/$stem.stdout" 2>&1
    echo "$stem: $(grep '^jam-suite: pass' "$WT/_runs/$stem.stdout")"
}

for lib in $LIBS; do
    case $lib in
        random) rev=2c337ba; stds="11 14 20";;
        core) rev=172dba2; stds="03 11 20";;
        charconv) rev=e869922; stds="11 20";;
        int128) rev=683c05e; stds="14 20";;
        int256) rev=3a8be89; stds="14 20";;
        decimal) rev=a9b0e77c; stds="14 20";;
        *) echo "unknown lib $lib"; exit 2;;
    esac
    for std in $stds; do
        run_one "$lib" "$rev" gcc16 "$GXX" gcc "$WT/_deps/boost_test/gcc16/libboost_unit_test_framework.a" "$std" -O2
        run_one "$lib" "$rev" appleclang21 "$CLX" clang "$WT/_deps/boost_test/appleclang21/libboost_unit_test_framework.a" "$std" -O2
    done
done
