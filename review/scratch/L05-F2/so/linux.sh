#!/bin/bash
I="-std=c++20 -O2 -w -I /work/libs/safe_numbers/include -I /work"
cd /tmp
clang++ --version | head -1
clang++ $I /t/host.cpp -o host -ldl || exit 2
echo "--- clang, macro off, .so"
clang++ $I -shared -fPIC /t/plugin.cpp -o plugin_off.so && ./host ./plugin_off.so; echo "rc=$?"
echo "--- clang, macro on, .so (default link)"
clang++ $I -shared -fPIC -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT /t/plugin.cpp -o plugin_on.so 2>&1 | head -5; echo "link rc=${PIPESTATUS[0]}"
nm -D --undefined-only plugin_on.so | grep compile_assert | c++filt
./host ./plugin_on.so; echo "rc(lazy)=$?"
./host ./plugin_on.so now; echo "rc(now)=$?"
echo "--- clang, macro on, executable linked against the .so"
cat > main2.cpp <<'EOT'
#include <cstdio>
extern "C" int plugin_ratio(int, int);
int main(int argc, char**) { std::printf("%d\n", plugin_ratio(10, argc - 1)); return 0; }
EOT
clang++ -O2 main2.cpp ./plugin_on.so -o main2 2>&1 | head -4; echo "link rc=${PIPESTATUS[0]}"
[ -x main2 ] && { LD_LIBRARY_PATH=. ./main2; echo "rc=$?"; }
echo "--- clang, macro on, executable (static link of the same TU)"
cat > main3.cpp <<'EOT'
#include <cstdio>
extern "C" int plugin_ratio(int, int);
int main(int argc, char**) { std::printf("%d\n", plugin_ratio(10, argc - 1)); return 0; }
EOT
clang++ $I -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT main3.cpp /t/plugin.cpp -o main3 2>&1 | grep -m2 'undefined\|error'; echo "link rc=${PIPESTATUS[0]}"
echo "--- gcc, macro on, .so"
g++ $I -shared -fPIC -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT /t/plugin.cpp -o plugin_gcc.so 2>&1 | grep -m2 'error'; echo "rc=${PIPESTATUS[0]}"
