#!/bin/sh
# Clang 23 (clang-fuzz config) rebuilds of the light differentials
cd /Users/mattborland/Documents/boost/libs/safe_numbers
name=$1; shift
src=$1; shift
out=/tmp/l04f2/c23_$name
if ! review/harness/bin/sn-cxx clang-fuzz "$src" -o "$out" -fconstexpr-steps=2000000000 "$@" > "$out.build.log" 2>&1; then
  echo "BUILD-FAIL clang-fuzz $name: $(grep -m3 -E 'error|note' "$out.build.log" | cut -c1-300)"
  exit 0
fi
"$out" > "$out.run.log" 2>&1
echo "clang-fuzz $name rc=$? $(tail -1 "$out.run.log")"
