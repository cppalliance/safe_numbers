#!/bin/sh
cd /Users/mattborland/Documents/boost/libs/safe_numbers
. review/deps/darwin-arm64/env.sh
I="-std=c++20 -O2 -w -I include -I $BOOST_ROOT"
D=/tmp/l05f2_so
$SN_CLANG $I $D/host.cpp -o $D/host || exit 2
echo "--- macro off, dylib"
$SN_CLANG $I -shared -fPIC $D/plugin.cpp -o $D/plugin_off.dylib && $D/host $D/plugin_off.dylib; echo "rc=$?"
echo "--- macro on, plain dylib"
$SN_CLANG $I -shared -fPIC -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT $D/plugin.cpp -o $D/plugin_on.dylib 2>&1 | head -6
echo "--- macro on, -undefined dynamic_lookup"
$SN_CLANG $I -shared -fPIC -undefined dynamic_lookup -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT $D/plugin.cpp -o $D/plugin_dl.dylib 2>&1 | head -6
$D/host $D/plugin_dl.dylib; echo "rc=$?"
$D/host $D/plugin_dl.dylib now; echo "rc(now)=$?"
