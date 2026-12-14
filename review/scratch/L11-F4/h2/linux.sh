#!/bin/sh
# Runs inside a container with the boost tree mounted read-only at /boost.
# Prints, for each compiler found, the probe result and the outcome of forms 0, 1, 7 of the reproducer.
cd /boost/libs/safe_numbers || exit 2
for cxx in clang++ clang++-18 clang++-17 clang++-14 clang++-15 clang++-16 clang++-19 clang++-20 g++; do
    command -v $cxx >/dev/null 2>&1 || continue
    echo "== $cxx: $($cxx --version | head -n 1)"
    $cxx -std=c++20 -O2 review/scratch/L11-F4/h2/bcp.cpp -o /tmp/bcp 2>/tmp/bcp.err && /tmp/bcp || head -n 3 /tmp/bcp.err
    for form in 0 1 2 7; do
        if $cxx -std=c++20 -O2 -w -I include -I /boost -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DSN_FORM=$form review/findings/L11-F4-01/repro.cpp -o /tmp/repro$form 2>/tmp/err$form.txt; then
            echo "form $form: builds; $(/tmp/repro$form)"
        else
            echo "form $form: build fails: $(grep -o "attribute error: .*\|'error' attribute: .*\|undefined reference.*\|undefined symbol.*" /tmp/err$form.txt | head -n 1) $(grep -c _compile_assert_fail /tmp/err$form.txt) lines name _compile_assert_fail; first error: $(grep -m1 'error' /tmp/err$form.txt | cut -c1-160)"
        fi
    done
done
