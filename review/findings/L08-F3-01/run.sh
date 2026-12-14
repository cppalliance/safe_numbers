#!/bin/sh
# Builds and runs the L08-F3-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
#
# repro.cpp is one source that is built twice (-DPART=1 and -DPART=2) and linked into one program.
#
# Step 1 (every config): both parts are built on the host through sn-cxx with the flags of the
#   config. Both then select the same lane storage (the array backend on an arm64 host, ENV.md),
#   so this step is the control and must pass.
# Step 2 (gcc-O0 and gcc-O2 only): the same source in the local Docker image gcc:16 (linux/amd64,
#   GCC 16.2.0; no network, the Boost tree is mounted read-only, outputs stay in the container),
#   because no host config can select the std::simd backend (harness config gcc16-cxx26 is n/a
#   on an arm64 host). Units that select the std::simd backend are built with -Wno-template-body,
#   without which that backend does not compile at all (finding L08-F1-01). Programs:
#     control A: both parts -std=c++26                        (same storage: must pass, else exit 2)
#     control B: part 1 -std=c++23, part 2 -std=c++26, the array backend forced in both
#                                                              (same storage: must pass, else exit 2)
#     mix 1:     part 1 -std=c++26, part 2 -std=c++26 -mavx2  (std::simd backend in both; skipped
#                                                              when the CPU has no AVX2)
#     mix 2:     part 1 -std=c++23, part 2 -std=c++26         (array backend, std::simd backend)
#   Each program is linked in both object orders. A VIOLATION line of mix 1 or mix 2 is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L08-F3-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

# With -c the driver reports the unused Charconv archive that sn-cxx appends: shown only on failure
review/harness/bin/sn-cxx "$cfg" -DPART=1 -c "$dir/repro.cpp" -o "$out/p1.o" 2> "$out/build.log" || { cat "$out/build.log"; exit 2; }
review/harness/bin/sn-cxx "$cfg" -DPART=2 -c "$dir/repro.cpp" -o "$out/p2.o" 2> "$out/build.log" || { cat "$out/build.log"; exit 2; }
review/harness/bin/sn-cxx "$cfg" "$out/p1.o" "$out/p2.o" -o "$out/repro" || exit 2
echo "== host control ($cfg): both parts built with the same flags"
"$out/repro" || exit 1

case "$cfg" in
    gcc-O0) opt="-O0 -g" ;;
    gcc-O2) opt="-O2" ;;
    *) exit 0 ;;
esac

host="$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)"
[ -f "review/deps/$host/env.sh" ] || { echo "setup: harness not set up on $host"; exit 2; }
. "./review/deps/$host/env.sh"
root=$(pwd -P)
command -v docker > /dev/null 2>&1 || { echo "setup: docker not found (needed to reach an x86 GCC 16 for the std::simd backend)"; exit 2; }
docker image inspect gcc:16 > /dev/null 2>&1 || { echo "setup: local Docker image gcc:16 not found"; exit 2; }

cat > "$out/inner.sh" <<'EOF'
#!/bin/sh
# Runs inside the container. $1: optimization flags, $2: Boost root, $3: path of repro.cpp.
opt=$1; boost=$2; src=$3
uname -m
g++ --version | head -n 1
base="-ffp-contract=off -w -I include -I $boost"
W="-Wno-template-body"
A="-DBOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND"
# name | flags
build() { g++ $2 $opt $base -c "$src" -o "/tmp/$1.o" > "/tmp/$1.log" 2>&1 || echo "$1" >> /tmp/failed; }
rm -f /tmp/failed
build std26_1   "-std=c++26 $W -DPART=1" &
build std26_2   "-std=c++26 $W -DPART=2" &
build avx2_2    "-std=c++26 $W -mavx2 -DPART=2" &
build arr23_1   "-std=c++23 -DPART=1" &
build farr23_1  "-std=c++23 $A -DPART=1" &
build farr26_2  "-std=c++26 $W $A -DPART=2" &
wait
if [ -f /tmp/failed ]; then
    for f in $(cat /tmp/failed); do echo "build failed: $f"; head -n 20 "/tmp/$f.log"; done
    exit 2
fi

status=0
# run_pair <kind: control|mix> <title> <object of part 1> <object of part 2>
run_pair() {
    for order in "$3 $4" "$4 $3"; do
        g++ $order -o /tmp/prog > /tmp/link.log 2>&1 || { echo "link failed: $2"; cat /tmp/link.log; exit 2; }
        echo "== $2 | objects linked in the order: $order"
        /tmp/prog > /tmp/run.log 2>&1
        rc=$?
        cat /tmp/run.log
        if [ $rc -ne 0 ] && ! grep -q "VIOLATION" /tmp/run.log; then
            echo "VIOLATION: the program ended with status $rc and no result"
        fi
        if [ $rc -ne 0 ]; then
            if [ "$1" = control ]; then
                echo "setup: a control program failed"
                exit 2
            fi
            status=1
        fi
    done
}

run_pair control "control A: both parts -std=c++26 $opt (std::simd backend in both)" /tmp/std26_1.o /tmp/std26_2.o
run_pair control "control B: part 1 -std=c++23, part 2 -std=c++26, $opt, array backend forced in both" /tmp/farr23_1.o /tmp/farr26_2.o
if grep -q -w avx2 /proc/cpuinfo; then
    run_pair mix "mix 1: part 1 -std=c++26 $opt, part 2 -std=c++26 $opt -mavx2 (std::simd backend in both)" /tmp/std26_1.o /tmp/avx2_2.o
else
    echo "== mix 1 skipped: the CPU has no AVX2"
fi
run_pair mix "mix 2: part 1 -std=c++23 $opt (array backend), part 2 -std=c++26 $opt (std::simd backend)" /tmp/arr23_1.o /tmp/std26_2.o
exit $status
EOF

docker run --rm -i --pull=never --network none --platform linux/amd64 \
    -v "$BOOST_ROOT":"$BOOST_ROOT":ro -v "$root":"$root":ro -w "$root" gcc:16 \
    sh -s -- "$opt" "$BOOST_ROOT" "$dir/repro.cpp" < "$out/inner.sh" > "$out/std.log" 2>&1
rc=$?
grep -v "^WARNING: The requested image's platform" "$out/std.log"

case $rc in
    0) exit 0 ;;
    1) grep -q "VIOLATION" "$out/std.log" && exit 1; exit 2 ;;
    *) exit 2 ;;
esac
