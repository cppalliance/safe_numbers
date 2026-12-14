#!/bin/sh
# Builds and runs the L03-F4-03 reproducer in config $1 (default gcc-O2). Run from the repo root.
# "Rejects valid code": from_X_bytes(to_X_bytes(x)) == x (C.CONV.BYTES.3), and from_*_bytes of a
# span of bytes with a fixed extent of sizeof(T) or a dynamic extent.
# Step 1: the control build (std::span<const std::byte, N> arguments) must build and pass.
# Step 2: one build per call (-DSN_FORM=1..7): the round trip written as the composition of the
#         two functions (1..3), and a std::span<std::byte, N> argument (4..7). A build that fails
#         because no from_*_bytes overload matches is the violation. A build that succeeds is run,
#         and must return the value and reject a wrong dynamic size.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L03-F4-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" > "$out/log0" 2>&1 || { cat "$out/log0"; exit 2; }
"$out/control" || exit 2
rc=0
for form in 1 2 3 4 5 6 7; do
    case $form in
        1) name="from_be_bytes<u32>(to_be_bytes(x))" ;;
        2) name="from_le_bytes<u32>(to_le_bytes(x))" ;;
        3) name="from_ne_bytes<u32>(to_ne_bytes(x))" ;;
        4) name="from_be_bytes<u32>(std::span<std::byte, 4>)" ;;
        5) name="from_be_bytes<u32>(std::span<std::byte>)" ;;
        6) name="from_le_bytes<u32>(std::span<std::byte, 4>)" ;;
        *) name="from_ne_bytes<u32>(std::span<std::byte>)" ;;
    esac
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe$form" -DSN_FORM=$form > "$out/log$form" 2>&1; then
        "$out/probe$form" || rc=1
    elif grep -E -q "no matching function for call to '?from_(be|le|ne)_bytes" "$out/log$form"; then
        echo "VIOLATION: $name does not compile: no matching function for the call"
        rc=1
    else
        cat "$out/log$form"
        exit 2
    fi
done
exit $rc
