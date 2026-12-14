#!/bin/sh
# Usage: dk.sh <src-name-in-scratch> "<g++ flags>" [program args]
# Builds review/scratch/L08-F3/<src> in the local gcc:16 image (linux/amd64, no network) and runs it.
src=$1; flags=$2; shift 2
exec docker run --rm --network none -v /Users/mattborland/Documents/boost:/boost:ro gcc:16 bash -c "
set -e
cd /tmp
g++ $flags -w -ffp-contract=off -I /boost/libs/safe_numbers/include -I /boost/libs/safe_numbers/review/harness -I /boost /boost/libs/safe_numbers/review/scratch/L08-F3/$src -o /tmp/prog
/tmp/prog $*
"
