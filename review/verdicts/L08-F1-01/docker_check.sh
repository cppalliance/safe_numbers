#!/bin/sh
# L08-F1-01 validator: builds one source in the local gcc:16 image (linux/amd64, GCC 16.2.0).
#   docker_check.sh <label> <src relative to the repo root> <g++ flags...>
# Run from the repo root. No network, trees mounted read-only, outputs stay in the container.
# Prints "<label>: BUILD-FAIL(n errors)" or "<label>: built, exit <rc>" and the program output.
label=$1; src=$2; shift 2
host="$(uname -s | tr 'A-Z' 'a-z')-$(uname -m)"
. "./review/deps/$host/env.sh"
root=$(pwd -P)
log=$(mktemp "${TMPDIR:-/tmp}/sn-L08-F1-01-v.XXXXXX") || exit 2

docker run --rm --pull=never --network none --platform linux/amd64 \
    -v "$BOOST_ROOT":"$BOOST_ROOT":ro -v "$root":"$root":ro -w "$root" gcc:16 \
    sh -c "g++ $* -I include -I '$BOOST_ROOT' '$src' -o /tmp/a.out && { /tmp/a.out; echo \"exit=\$?\"; }" \
    > "$log" 2>&1

if grep -q "error:" "$log"; then
    echo "$label: BUILD-FAIL ($(grep -c 'error:' "$log") error line(s))"
    grep "error:" "$log" | cut -c1-230
else
    echo "$label: built"
    grep -E "^backend:|^exit=|VIOLATION" "$log"
fi
rm -f "$log"
