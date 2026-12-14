#!/bin/sh
# scale.sh <nf> <nops> <where> <bad> <config> <flags...>
nf=$1; nops=$2; where=$3; bad=$4; cfg=$5; shift 5
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11h6.XXXXXX") || exit 2
python3 review/scratch/L11-F4/h6/genscale.py "$nf" "$nops" "$where" > "$tmp/s.cpp"
review/harness/bin/sn-cxx "$cfg" "$tmp/s.cpp" -DSN_BAD="$bad" -c -o "$tmp/x.o" "$@" 2>"$tmp/err.txt"
rc=$?
if [ $rc -ne 0 ]; then
    if grep -q '_compile_assert_fail' "$tmp/err.txt"; then echo "nf=$nf nops=$nops $where bad=$bad: diag"; else echo "nf=$nf nops=$nops $where bad=$bad: OTHER $(grep -m1 error "$tmp/err.txt" | cut -c1-200)"; fi
else
    if nm -u "$tmp/x.o" | grep -q _compile_assert_fail; then echo "nf=$nf nops=$nops $where bad=$bad: linkdiag"; else echo "nf=$nf nops=$nops $where bad=$bad: BUILDS"; fi
fi
rm -rf "$tmp"
