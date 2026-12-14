#!/bin/sh
# Runs inside a Linux container. /v = this directory (read-only), /inc/<lib> = Boost include dirs.
# Default ELF shared-library link: no -undefined flag, no -z defs.
cxx=${1:-clang++}
inc=""
for d in /inc/*; do inc="$inc -I $d"; done
base="$cxx -std=c++20 -O2 -w $inc"
ca=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
o=/tmp/o; mkdir -p $o; cd $o
echo "### $($cxx --version | head -1), $(uname -m), $(ld --version | head -1)"

for src in min variants; do
    echo "## $src.cpp"
    $base /v/$src.cpp -o $src.host -ldl || exit 2
    $base /v/$src.cpp -o $src.off.so -DSN_PLUGIN -shared -fPIC || exit 2
    echo "macro off:"; ./$src.host ./$src.off.so; echo "  host rc=$?"
    if $base /v/$src.cpp -o $src.on.so -DSN_PLUGIN -shared -fPIC $ca > $src.on.log 2>&1; then
        echo "macro on: shared library BUILT, exit 0, no diagnostic ($(wc -c < $src.on.log) bytes of compiler output)"
        echo "  undefined: $(nm -D --undefined-only $src.on.so | grep compile_assert | tr -s ' ' | tr '\n' ';')"
        echo "macro on, RTLD_LAZY:"; ./$src.host ./$src.on.so 2>&1; echo "  host rc=$?"
    else
        echo "macro on: build stopped: $(grep -m2 -E 'error' $src.on.log | cut -c1-220)"
    fi
done

if [ -f min.on.so ]; then
    echo "## min.cpp extra link modes (macro on)"
    echo "RTLD_NOW:"; ./min.host ./min.on.so now 2>&1; echo "  host rc=$?"
    echo "LD_BIND_NOW=1:"; LD_BIND_NOW=1 ./min.host ./min.on.so 2>&1; echo "  host rc=$?"
    printf -- '-Wl,-z,defs: '
    if $base /v/min.cpp -o min.defs.so -DSN_PLUGIN -shared -fPIC $ca -Wl,-z,defs > defs.log 2>&1; then echo "BUILT"; else echo "link stopped: $(grep -m1 -E 'undefined' defs.log | cut -c1-200)"; fi
    cat > exe.cpp <<'EOT'
extern "C" int plugin_div_by_zero();
int main() { return plugin_div_by_zero() == -1 ? 0 : 1; }
EOT
    cp min.on.so libminon.so
    printf 'executable linked against the library by name: '
    if $cxx -O2 exe.cpp -o exe -L. -lminon -Wl,-rpath,$o > exe.log 2>&1; then echo "BUILT"; ./exe; echo "  exe rc=$?"; else echo "link stopped: $(grep -m1 -E 'undefined' exe.log | cut -c1-200)"; fi
fi
