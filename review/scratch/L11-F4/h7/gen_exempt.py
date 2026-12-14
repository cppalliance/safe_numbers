#!/usr/bin/env python3
# One TU: every form that C.CA.EXEMPT.1 exempts, with constant erroring operands. Must build.
U = [("u8", "std::uint8_t", 8), ("u16", "std::uint16_t", 16), ("u32", "std::uint32_t", 32), ("u64", "std::uint64_t", 64)]
S = [("i8", "std::int8_t", 8), ("i16", "std::int16_t", 16), ("i32", "std::int32_t", 32), ("i64", "std::int64_t", 64)]
out = ['#include <boost/safe_numbers.hpp>\n#include <cstdint>\n#include <cstdio>\n#include <limits>\n#include <string_view>\nusing namespace boost::safe_numbers;\n',
       'struct wrap_handler { template <class T> constexpr T on_error(error_kind, T v, std::string_view) const noexcept { return v; } };\n',
       'static unsigned long long g_sink {0};\ntemplate <class T> [[gnu::noinline]] void sink(const T&) { ++g_sink; }\n']
n = 0
def fn(body):
    global n
    n += 1
    out.append("[[gnu::noinline]] void fn_%d() { %s }\n" % (n, body))
def c(T, B, v): return "%s{static_cast<%s>(%s)}" % (T, B, v)
for (t, B, N) in U:
    MAX = "std::numeric_limits<%s>::max()" % B
    a, one, two, zero, w = c(t, B, MAX), c(t, B, 1), c(t, B, 2), c(t, B, 0), c(t, B, N)
    for f in ["saturating_add(%s, %s)" % (a, one), "saturating_sub(%s, %s)" % (zero, one), "saturating_mul(%s, %s)" % (a, two),
              "saturating_shl(%s, %s)" % (one, w), "saturating_shr(%s, %s)" % (one, w),
              "overflowing_add(%s, %s)" % (a, one), "overflowing_sub(%s, %s)" % (zero, one), "overflowing_mul(%s, %s)" % (a, two),
              "overflowing_shl(%s, %s)" % (one, w), "overflowing_shr(%s, %s)" % (one, w),
              "checked_add(%s, %s)" % (a, one), "checked_sub(%s, %s)" % (zero, one), "checked_mul(%s, %s)" % (a, two),
              "checked_div(%s, %s)" % (a, zero), "checked_mod(%s, %s)" % (a, zero), "checked_shl(%s, %s)" % (one, w), "checked_shr(%s, %s)" % (one, w),
              "widening_add(%s, %s)" % (a, one) if N < 128 else None, "widening_mul(%s, %s)" % (a, two) if N < 128 else None]:
        if f: fn("sink(%s);" % f)
    st = "sat_" + t
    sa, sone, stwo, szero, sw = c(st, B, MAX), c(st, B, 1), c(st, B, 2), c(st, B, 0), c(st, B, N)
    for e in ["%s + %s" % (sa, sone), "%s - %s" % (szero, sone), "%s * %s" % (sa, stwo), "%s << %s" % (sone, sw), "%s >> %s" % (sone, sw)]:
        fn("sink(%s);" % e)
    ht = "basic_%s<wrap_handler>" % t
    out.append("using h_%s = %s;\n" % (t, ht))
    h = "h_" + t
    ha, hone, htwo, hzero, hw = c(h, B, MAX), c(h, B, 1), c(h, B, 2), c(h, B, 0), c(h, B, N)
    for e in ["%s + %s" % (ha, hone), "%s - %s" % (hzero, hone), "%s * %s" % (ha, htwo), "%s / %s" % (ha, hzero), "%s %% %s" % (ha, hzero), "%s << %s" % (hone, hw), "%s >> %s" % (hone, hw)]:
        fn("sink(%s);" % e)
for (t, B, N) in S:
    MAX = "std::numeric_limits<%s>::max()" % B
    MIN = "std::numeric_limits<%s>::min()" % B
    a, m, one, neg, two, zero = c(t, B, MAX), c(t, B, MIN), c(t, B, 1), c(t, B, -1), c(t, B, 2), c(t, B, 0)
    for f in ["saturating_add(%s, %s)" % (a, one), "saturating_sub(%s, %s)" % (m, one), "saturating_mul(%s, %s)" % (a, two),
              "saturating_div(%s, %s)" % (m, neg), "saturating_mod(%s, %s)" % (m, neg),
              "overflowing_add(%s, %s)" % (a, one), "overflowing_sub(%s, %s)" % (m, one), "overflowing_mul(%s, %s)" % (a, two),
              "overflowing_div(%s, %s)" % (m, neg), "overflowing_mod(%s, %s)" % (m, neg),
              "checked_add(%s, %s)" % (a, one), "checked_sub(%s, %s)" % (m, one), "checked_mul(%s, %s)" % (a, two),
              "checked_div(%s, %s)" % (a, zero), "checked_mod(%s, %s)" % (a, zero), "checked_div(%s, %s)" % (m, neg), "checked_mod(%s, %s)" % (m, neg)]:
        fn("sink(%s);" % f)
    st = "sat_" + t
    sa, sm, sone, sneg, stwo = c(st, B, MAX), c(st, B, MIN), c(st, B, 1), c(st, B, -1), c(st, B, 2)
    for e in ["%s + %s" % (sa, sone), "%s - %s" % (sm, sone), "%s * %s" % (sa, stwo), "%s / %s" % (sm, sneg), "%s %% %s" % (sm, sneg)]:
        fn("sink(%s);" % e)
    ht = "basic_%s<wrap_handler>" % t
    out.append("using h_%s = %s;\n" % (t, ht))
    h = "h_" + t
    ha, hm, hone, hneg, htwo = c(h, B, MAX), c(h, B, MIN), c(h, B, 1), c(h, B, -1), c(h, B, 2)
    # signed handler / and % by zero are L04-F1-03 and left out
    for e in ["%s + %s" % (ha, hone), "%s - %s" % (hm, hone), "%s * %s" % (ha, htwo), "%s / %s" % (hm, hneg), "%s %% %s" % (hm, hneg)]:
        fn("sink(%s);" % e)
out.append("int main()\n{\n")
for i in range(1, n + 1):
    out.append("    fn_%d();\n" % i)
out.append('    std::printf("%%llu of %d forms ran\\n", g_sink);\n    return g_sink == %dULL ? 0 : 1;\n}\n' % (n, n))
open("review/scratch/L11-F4/h7/exempt.cpp", "w").write("".join(out))
print(n)
