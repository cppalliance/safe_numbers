#!/bin/sh
# Builds and runs the L10-F4-03 reproducer in config $1 (default gcc-O2). Run from the repo root.
# "Rejects valid code": the safe-integer specialization of boost::random::uniform_int_distribution
# must be usable where the Boost distribution is (SPEC-GAP; random.adoc:13, C.UTIL.RANDOM.1).
# Step 1: positive control (-DSN_FORM=0, the distribution of std::uint32_t) must build and return 0.
# Step 2: one build per form (-DSN_FORM=1..6). A build rejected because a nested type is missing
#         is the violation. A form that builds must return 0.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L10-F4-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" -DSN_FORM=0 > "$out/log0" 2>&1 || { cat "$out/log0"; exit 2; }
"$out/control" || exit 2

# GCC: "'result_type' is not a member of" or "no type named 'result_type' in";
# Clang: "no member named 'result_type' in" or "no type named 'result_type' in"
pattern="(result_type|input_type|distribution_type). is not a member of|no (type|member) named .(result_type|input_type|distribution_type). in"

describe() {
    case "$1" in
        1) echo "uniform_int_distribution<u32>::result_type" ;;
        2) echo "uniform_int_distribution<u32>::input_type" ;;
        3) echo "uniform_int_distribution<u32>::param_type::distribution_type" ;;
        4) echo "boost::random::variate_generator<std::mt19937&, uniform_int_distribution<u32>>" ;;
        5) echo "a function template returning typename Dist::result_type, with uniform_int_distribution<i64>" ;;
        6) echo "boost::random::variate_generator with uniform_int_distribution<bounded_uint<1U, 6U>>" ;;
    esac
}

rc=0
form=1
while [ "$form" -le 6 ]; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe$form" -DSN_FORM=$form > "$out/log$form" 2>&1; then
        "$out/probe$form"
        case $? in
            0) ;;
            *) echo "VIOLATION: form $form ($(describe $form)) builds but returns a value outside the range"; rc=1 ;;
        esac
    elif grep -E -q "$pattern" "$out/log$form"; then
        echo "VIOLATION: form $form ($(describe $form)) does not compile: the nested type does not exist"
        rc=1
    else
        cat "$out/log$form"
        exit 2
    fi
    form=$((form + 1))
done
exit $rc
