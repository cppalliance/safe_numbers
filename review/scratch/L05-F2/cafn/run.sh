#!/bin/sh
# usage: run.sh <dir> <config> [extra flags]: builds every TU; prints the ones that BUILD (false negatives)
dir=$1; cfg=$2; shift 2
ls "$dir"/*.cpp | xargs -P 12 -I{} sh -c 'f={}; b=$(basename $f .cpp); if review/harness/bin/sn-cxx '"$cfg"' $f -o '"$dir"'/$b.bin '"$*"' > '"$dir"'/$b.log 2>&1; then echo "BUILT $b"; else if grep -q "_compile_assert_fail" '"$dir"'/$b.log; then echo "diag $b"; else echo "OTHER $b"; fi; fi; rm -f '"$dir"'/$b.bin'
