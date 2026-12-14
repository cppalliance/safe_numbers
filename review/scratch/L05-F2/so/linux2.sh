#!/bin/bash
R=/work/libs/safe_numbers
I="-std=c++20 -O2 -w -I $R/include -I $R/review/harness -I /work"
cd /tmp
for cxx in clang++ g++; do
  echo "== $($cxx --version | head -1)"
  $cxx $I $R/review/findings/L05-F2-03/repro.cpp -o host -ldl || exit 2
  $cxx $I -DSN_PLUGIN -shared -fPIC $R/review/findings/L05-F2-03/repro.cpp -o plugin_off.so || exit 2
  echo "macro off: $(./host ./plugin_off.so)"
  if $cxx $I -DSN_PLUGIN -shared -fPIC -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT $R/review/findings/L05-F2-03/repro.cpp -o plugin_on.so > on.log 2>&1; then
     echo "macro on: shared library links (rc 0); undefined: $(nm -D --undefined-only plugin_on.so | grep -c compile_assert)"
     ./host ./plugin_on.so; echo "host rc=$?"
  else
     echo "macro on: build stopped: $(grep -c 'declared with attribute error' on.log) compile errors"
  fi
done
