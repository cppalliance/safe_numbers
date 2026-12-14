import sys

root = sys.argv[1]


def patch(path, pairs):
    p = root + '/' + path
    s = open(p).read()
    for old, new in pairs:
        assert old in s, (path, old[:60])
        s = s.replace(old, new, 1)
    open(p, 'w').write(s)


PROBE = '''# One runtime operator per family, through opaque(), so a config that cannot compile the
# library's operators is not reported as "ok".
cat > "$tmp/probe_ops.cpp" <<'PROBE_EOF'
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
using namespace boost::safe_numbers;
int main()
{
    const auto a {sn::opaque(u32 {40U}) + u32 {2U}};
    const auto b {sn::opaque(i32 {-6}) * i32 {7}};
    const auto c {sn::opaque(f64 {84.0}) / f64 {2.0}};
    const auto d {sn::opaque(sat_u8 {250}) + sat_u8 {10}};
    const bounded_uint<0U, 100U> e {u8 {sn::opaque(std::uint8_t {42})}};
    const auto ok {static_cast<std::uint32_t>(a) == 42U && static_cast<std::int32_t>(b) == -42 &&
                   static_cast<double>(c) == 42.0 && static_cast<std::uint8_t>(d) == 255 &&
                   static_cast<std::uint8_t>(e) == 42};
    return ok ? 0 : 3;
}
PROBE_EOF
'''

patch('review/harness/bin/sn-setup', [
    ("cat > \"$tmp/probe_simd.cpp\" <<'EOF'\n", PROBE + "cat > \"$tmp/probe_simd.cpp\" <<'EOF'\n"),
    ('''        elif ! "$tmp/p" >/dev/null 2>&1; then
            reason="probe binary failed to run"
        fi
    fi
    if [ -z "$reason" ]; then
        echo "$c ok" >> "$deps/configs.txt.new"
    else
        echo "$c n/a $reason" >> "$deps/configs.txt.new"
    fi''', '''        elif ! "$tmp/p" >/dev/null 2>&1; then
            reason="probe binary failed to run"
        fi
    fi
    limited=""
    if [ -z "$reason" ]; then
        if ! SN_PROBING=1 review/harness/bin/sn-cxx "$c" "$tmp/probe_ops.cpp" -o "$tmp/po" > "$tmp/log" 2>&1; then
            if [ "$c" = gcc-noexcept ] && grep -q 'exception handling disabled' "$tmp/log"; then
                limited="library operators do not compile with -fno-exceptions (raw throw in constant-evaluated branches, review/findings/HX-03); conversions, comparisons and checked_* do"
            else
                reason="operator probe build failed: $(grep -m1 -i error "$tmp/log" | cut -c1-120)"
            fi
        elif ! "$tmp/po" >/dev/null 2>&1; then
            reason="operator probe returned a wrong value or crashed"
        fi
    fi
    if [ -n "$reason" ]; then
        echo "$c n/a $reason" >> "$deps/configs.txt.new"
    elif [ -n "$limited" ]; then
        echo "$c limited $limited" >> "$deps/configs.txt.new"
    else
        echo "$c ok" >> "$deps/configs.txt.new"
    fi'''),
    ('''# Writes review/deps/<host>/env.sh (toolchains) and review/deps/<host>/configs.txt
# (one line per config: "<config> ok" or "<config> n/a <reason>").''', '''# Writes review/deps/<host>/env.sh (toolchains) and review/deps/<host>/configs.txt, one line per
# config: "<config> ok", "<config> limited <reason>" (usable, but the library cannot be fully
# exercised there; sn-matrix skips it unless named) or "<config> n/a <reason>".'''),
])

patch('review/harness/bin/sn-cxx', [
    ('''        "$cfg ok") ;;
        "$cfg n/a "*)''', '''        "$cfg ok"|"$cfg limited "*) ;;
        "$cfg n/a "*)'''),
])

patch('review/harness/bin/sn-matrix', [
    ('''if [ $# -eq 0 ]; then
    set -- $(awk '$2 == "ok" { print $1 }' "$cfgfile")
fi''', '''skipped=""
if [ $# -eq 0 ]; then
    set -- $(awk '$2 == "ok" { print $1 }' "$cfgfile")
    skipped=$(awk '$2 == "limited" { print $1 }' "$cfgfile")
fi'''),
    ('''    case "$line" in
        "$c ok") ;;''', '''    case "$line" in
        "$c ok"|"$c limited "*) ;;'''),
    ('''echo "logs: $logdir"
exit $bad''', '''for c in $skipped; do
    printf '%-13s skipped: name it to run it (limited: %s)\\n' "$c" "$(grep "^$c limited " "$cfgfile" | cut -d' ' -f3- | cut -c1-90)"
done
echo "logs: $logdir"
exit $bad'''),
    ('''# timeout, UB (a sanitizer report, any exit code), crash(rc=N) (any other exit code).''', '''# timeout, UB (a sanitizer report, any exit code), crash(rc=N) (any other exit code).
# A "limited" config (see sn-setup) runs only when named; by default it is listed as skipped.'''),
])
print("patched")
