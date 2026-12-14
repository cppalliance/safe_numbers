#!/bin/sh
# Validator's build of min.cpp for L08-F3-01. Run from the repo root.
#   Step 1: host controls through sn-cxx (gcc-O2, clang-O2): both parts get the same flags.
#   Step 2: Docker image gcc:16 (x86-64, GCC 16.2.0, no network, tree read-only):
#           controls and the two mixes at -O0, -O1 and -O2, both link orders.
# Prints one line per program. Exit 1 if a mix violates, 2 on a build or control problem, else 0.
dir=review/verdicts/L08-F3-01
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-min-L08-F3-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

for cfg in gcc-O2 clang-O2; do
    review/harness/bin/sn-cxx "$cfg" -DPART=1 -c "$dir/min.cpp" -o "$out/p1.o" 2> "$out/b.log" || { cat "$out/b.log"; exit 2; }
    review/harness/bin/sn-cxx "$cfg" -DPART=2 -c "$dir/min.cpp" -o "$out/p2.o" 2> "$out/b.log" || { cat "$out/b.log"; exit 2; }
    review/harness/bin/sn-cxx "$cfg" "$out/p1.o" "$out/p2.o" -o "$out/prog" 2> "$out/b.log" || { cat "$out/b.log"; exit 2; }
    printf '== host %s (same flags in both parts): ' "$cfg"
    "$out/prog" | tr '\n' ' '
    echo
done

host="$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)"
. "./review/deps/$host/env.sh"
root=$(pwd -P)

cat > "$out/inner.sh" <<'EOF'
boost=$1; src=$2
g++ --version | head -n 1
W="-Wno-template-body"
status=0
for opt in -O0 -O1 -O2; do
    base="$opt -w -I include -I $boost"
    g++ -std=c++26 $W $base -DPART=1 -c "$src" -o /tmp/s26_1.o || exit 2
    g++ -std=c++26 $W $base -DPART=2 -c "$src" -o /tmp/s26_2.o || exit 2
    g++ -std=c++26 $W -mavx2 $base -DPART=2 -c "$src" -o /tmp/avx_2.o || exit 2
    g++ -std=c++23 $base -DPART=1 -c "$src" -o /tmp/a23_1.o || exit 2
    g++ -std=c++23 $base -DPART=2 -c "$src" -o /tmp/a23_2.o || exit 2
    # kind | title | objects in link order
    one() {
        g++ $3 -o /tmp/prog || exit 2
        /tmp/prog > /tmp/run.log 2>&1
        rc=$?
        printf '== %s %s [%s]: rc=%s ' "$opt" "$2" "$3" "$rc"
        tr '\n' ' ' < /tmp/run.log
        echo
        if [ $rc -ne 0 ]; then
            [ "$1" = control ] && { echo "control failed"; exit 2; }
            status=1
        fi
    }
    one control "control c++26 + c++26" "/tmp/s26_1.o /tmp/s26_2.o"
    one control "control c++23 + c++23" "/tmp/a23_1.o /tmp/a23_2.o"
    one mix "mix 1 c++26 + c++26 -mavx2" "/tmp/s26_1.o /tmp/avx_2.o"
    one mix "mix 1 c++26 + c++26 -mavx2" "/tmp/avx_2.o /tmp/s26_1.o"
    one mix "mix 2 c++23 + c++26" "/tmp/a23_1.o /tmp/s26_2.o"
    one mix "mix 2 c++23 + c++26" "/tmp/s26_2.o /tmp/a23_1.o"
done
exit $status
EOF

docker run --rm -i --pull=never --network none --platform linux/amd64 \
    -v "$BOOST_ROOT":"$BOOST_ROOT":ro -v "$root":"$root":ro -w "$root" gcc:16 \
    sh -s -- "$BOOST_ROOT" "$dir/min.cpp" < "$out/inner.sh" > "$out/docker.log" 2>&1
rc=$?
grep -v "^WARNING: The requested image's platform" "$out/docker.log"
exit $rc
