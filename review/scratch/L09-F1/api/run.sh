#!/bin/sh
# Each snippet must be rejected by the compiler (whole-TU oracle). Prints what compiles.
cd /Users/mattborland/Documents/boost/libs/safe_numbers || exit 2
dir=review/scratch/L09-F1/api
n=0
while IFS= read -r line; do
  [ -z "$line" ] && continue
  n=$((n+1))
  cat > /tmp/l09f1/api_$n.cpp <<EOT
#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;
int main()
{
    $line
    return 0;
}
EOT
  for c in gcc-O2 clang-O2; do
    if review/harness/bin/sn-cxx $c /tmp/l09f1/api_$n.cpp -o /tmp/l09f1/api_$n.bin > /tmp/l09f1/api_$n.$c.log 2>&1; then
      echo "COMPILES [$c]: $line"
    else
      echo "rejected [$c]: $line  -- $(grep -m1 -E 'error' /tmp/l09f1/api_$n.$c.log | sed 's/.*error: //' | cut -c1-110)"
    fi
  done
done < "$1"
