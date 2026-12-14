#!/bin/sh
# usage: run.sh <config> ; one TU per expression, prints build result per case.
cfg=${1:-gcc-ca}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L02F2-ca.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
n=0
while IFS='|' read -r name ret expr; do
    [ -z "$name" ] && continue
    case "$name" in \#*) continue;; esac
    n=$((n+1))
    cat > "$out/t$n.cpp" <<EOT
#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
using U = boost::int128::uint128;
using I = boost::int128::int128;
struct wrap_handler
{
    template <class T>
    constexpr auto on_error(error_kind, const T value, const char*) const noexcept -> T { return value; }
};
using hu128 = basic_u128<wrap_handler>;
using hi128 = basic_i128<wrap_handler>;
[[gnu::noinline]] $ret f() { return $expr; }
int main()
{
    try { auto r {f()}; static_cast<void>(r); std::puts("returned"); }
    catch (const std::exception& e) { std::printf("threw %s\n", e.what()); }
    return 0;
}
EOT
    if review/harness/bin/sn-cxx "$cfg" "$out/t$n.cpp" -o "$out/t$n" $SN_EXTRA > "$out/t$n.log" 2>&1; then
        res="BUILD-OK  run: $("$out/t$n" 2>&1 | head -1)"
    else
        res="BUILD-FAIL $(grep -m1 -o "error: .*\|Undefined symbols.*\|_compile_assert_fail.*" "$out/t$n.log" | cut -c1-150)"
    fi
    printf '%-34s %s\n' "$name" "$res"
done < "$dir/cases.txt"
