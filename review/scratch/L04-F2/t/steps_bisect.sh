#!/bin/sh
# Smallest -fconstexpr-steps with which case $1 of one.cpp is a constant expression (Apple Clang)
cd /Users/mattborland/Documents/boost/libs/safe_numbers
c=$1
try() { /usr/bin/clang++ -std=c++20 -fsyntax-only -w -I include -I review/harness -I /Users/mattborland/Documents/boost review/scratch/L04-F2/t/one.cpp -DSN_CASE=$c -fconstexpr-steps=$1 > /dev/null 2>&1; }
if ! try 1048576; then echo "case $c: NOT constant with the default 1048576 steps"; hi=268435456; lo=1048576; if ! try $hi; then echo "case $c: not constant even with $hi steps"; exit 0; fi
else lo=1; hi=1048576; fi
while [ $((hi - lo)) -gt $((hi / 50 + 1)) ]; do mid=$(((lo + hi) / 2)); if try $mid; then hi=$mid; else lo=$mid; fi; done
echo "case $c: about $hi steps"
