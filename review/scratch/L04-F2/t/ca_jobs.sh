#!/bin/sh
# gcc-ca rebuilds of the differentials (C.CA.NOCHANGE.1 in constant evaluation)
cd /Users/mattborland/Documents/boost/libs/safe_numbers
name=$1; shift
src=$1; shift
out=/tmp/l04f2/ca_$name
if ! review/harness/bin/sn-cxx gcc-ca "$src" -o "$out" -fconstexpr-ops-limit=4000000000 -fconstexpr-loop-limit=100000000 "$@" > "$out.build.log" 2>&1; then
  echo "BUILD-FAIL gcc-ca $name: $(grep -m2 error "$out.build.log" | cut -c1-240)"
  exit 0
fi
"$out" > "$out.run.log" 2>&1
echo "gcc-ca $name rc=$? $(tail -1 "$out.run.log")"
