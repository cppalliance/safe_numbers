#!/usr/bin/env python3
# Generates diag.cpp: one function per SN_CASE, each a form that C.CA.DIAG.1 says GCC must reject.
import sys
cases = []
def add(desc, body, pre=""):
    cases.append((desc, pre, body))

U = [("u8", "std::uint8_t", 8), ("u16", "std::uint16_t", 16), ("u32", "std::uint32_t", 32), ("u64", "std::uint64_t", 64)]
S = [("i8", "std::int8_t", 8), ("i16", "std::int16_t", 16), ("i32", "std::int32_t", 32), ("i64", "std::int64_t", 64)]

def c(T, B, v):
    return "%s{static_cast<%s>(%s)}" % (T, B, v)

for pol in ["", "strict_"]:
    for (t, B, N) in U:
        T = pol + t
        MAX = "std::numeric_limits<%s>::max()" % B
        add("%s / 0" % T, "return %s / %s;" % (c(T, B, 10), c(T, B, 0)))
        add("%s %% 0" % T, "return %s %% %s;" % (c(T, B, 10), c(T, B, 0)))
        add("%s MAX + 1" % T, "return %s + %s;" % (c(T, B, MAX), c(T, B, 1)))
        add("%s 0 - 1" % T, "return %s - %s;" % (c(T, B, 0), c(T, B, 1)))
        add("%s MAX * 2" % T, "return %s * %s;" % (c(T, B, MAX), c(T, B, 2)))
        add("%s 1 << N" % T, "return %s << %s;" % (c(T, B, 1), c(T, B, N)))
        add("%s 1 << N-1" % T, "return %s << %s;" % (c(T, B, 1), c(T, B, N - 1)))
        add("%s 1 >> N" % T, "return %s >> %s;" % (c(T, B, 1), c(T, B, N)))
        add("div_ceil(%s 10, 0)" % T, "return div_ceil(%s, %s);" % (c(T, B, 10), c(T, B, 0)))
        add("next_multiple_of(%s 10, 0)" % T, "return next_multiple_of(%s, %s);" % (c(T, B, 10), c(T, B, 0)))
        add("x / %s 0" % T, "return x / %s;" % c(T, B, 0), "X")
        add("x %% %s 0" % T, "return x %% %s;" % c(T, B, 0), "X")
        add("x << %s N" % T, "return x << %s;" % c(T, B, N), "X")
        add("x >> %s N" % T, "return x >> %s;" % c(T, B, N), "X")
        add("div_ceil(x, %s 0)" % T, "return div_ceil(x, %s);" % c(T, B, 0), "X")
        add("next_multiple_of(x, %s 0)" % T, "return next_multiple_of(x, %s);" % c(T, B, 0), "X")
        add("%s v{MAX}; v += 1" % T, "%s v {%s}; v += %s; return v;" % (T, c(T, B, MAX), c(T, B, 1)))
        add("%s v{10}; v /= 0" % T, "%s v {%s}; v /= %s; return v;" % (T, c(T, B, 10), c(T, B, 0)))
        add("%s v{1}; v <<= N" % T, "%s v {%s}; v <<= %s; return v;" % (T, c(T, B, 1), c(T, B, N)))
        add("%s const locals a / b(0)" % T, "const %s a {%s}; const %s b {%s}; return a / b;" % (T, c(T, B, 10), T, c(T, B, 0)))
        add("%s x / constexpr global zero" % T, "return x / g_zero;", "XG")
        add("%s x / zero() helper" % T, "return x / zero_fn();", "XF")
    for (t, B, N) in S:
        T = pol + t
        MAX = "std::numeric_limits<%s>::max()" % B
        MIN = "std::numeric_limits<%s>::min()" % B
        add("%s / 0" % T, "return %s / %s;" % (c(T, B, 10), c(T, B, 0)))
        add("%s %% 0" % T, "return %s %% %s;" % (c(T, B, 10), c(T, B, 0)))
        add("%s MIN / -1" % T, "return %s / %s;" % (c(T, B, MIN), c(T, B, -1)))
        add("%s MIN %% -1" % T, "return %s %% %s;" % (c(T, B, MIN), c(T, B, -1)))
        add("%s MAX + 1" % T, "return %s + %s;" % (c(T, B, MAX), c(T, B, 1)))
        add("%s MIN + -1" % T, "return %s + %s;" % (c(T, B, MIN), c(T, B, -1)))
        add("%s MIN - 1" % T, "return %s - %s;" % (c(T, B, MIN), c(T, B, 1)))
        add("%s MAX - -1" % T, "return %s - %s;" % (c(T, B, MAX), c(T, B, -1)))
        add("%s MAX * 2" % T, "return %s * %s;" % (c(T, B, MAX), c(T, B, 2)))
        add("%s MIN * -1" % T, "return %s * %s;" % (c(T, B, MIN), c(T, B, -1)))
        add("x / %s 0" % T, "return x / %s;" % c(T, B, 0), "X")
        add("x %% %s 0" % T, "return x %% %s;" % c(T, B, 0), "X")
        add("%s v{MAX}; v += 1" % T, "%s v {%s}; v += %s; return v;" % (T, c(T, B, MAX), c(T, B, 1)))
        add("%s v{10}; v /= 0" % T, "%s v {%s}; v /= %s; return v;" % (T, c(T, B, 10), c(T, B, 0)))
        add("%s v{MIN}; v /= -1" % T, "%s v {%s}; v /= %s; return v;" % (T, c(T, B, MIN), c(T, B, -1)))
        add("%s const locals MIN / -1" % T, "const %s a {%s}; const %s b {%s}; return a / b;" % (T, c(T, B, MIN), T, c(T, B, -1)))
        add("%s x / constexpr global zero" % T, "return x / g_zero;", "XG")
        add("%s x / zero() helper" % T, "return x / zero_fn();", "XF")

# value policies whose zero divisor is still an error (a)
for (t, B, N) in U + S:
    T = "sat_" + t
    add("%s / 0" % T, "return %s / %s;" % (c(T, B, 10), c(T, B, 0)))
    add("%s %% 0" % T, "return %s %% %s;" % (c(T, B, 10), c(T, B, 0)))
    add("x / %s 0" % T, "return x / %s;" % c(T, B, 0), "X")
    add("saturating_div(%s 10, 0)" % t, "return saturating_div(%s, %s);" % (c(t, B, 10), c(t, B, 0)))
    add("saturating_mod(%s 10, 0)" % t, "return saturating_mod(%s, %s);" % (c(t, B, 10), c(t, B, 0)))
    add("overflowing_div(%s 10, 0)" % t, "return overflowing_div(%s, %s).first;" % (c(t, B, 10), c(t, B, 0)))
    add("overflowing_mod(%s 10, 0)" % t, "return overflowing_mod(%s, %s).first;" % (c(t, B, 10), c(t, B, 0)))
    add("strict_div(%s 10, 0)" % t, "return strict_div(%s, %s);" % (c(t, B, 10), c(t, B, 0)))
    add("strict_add(%s MAX, 1)" % t, "return strict_add(%s, %s);" % (c(t, B, "std::numeric_limits<%s>::max()" % B), c(t, B, 1)))

out = []
out.append("#include <boost/safe_numbers.hpp>\n#include <cstdint>\n#include <limits>\nusing namespace boost::safe_numbers;\n")
desc = []
for i, (d, pre, body) in enumerate(cases, 1):
    out.append("#if SN_CASE == %d\n" % i)
    # deduce T from description is fragile; the function returns auto and takes x of the type used in body
    import re
    m = re.search(r"((?:strict_|sat_)?[ui](?:8|16|32|64))\{", body) or re.search(r"((?:strict_|sat_)?[ui](?:8|16|32|64))", d)
    T = m.group(1)
    Bm = {"8": "int8_t", "16": "int16_t", "32": "int32_t", "64": "int64_t"}
    w = re.search(r"(\d+)$", T).group(1)
    Bt = "std::" + ("u" if "u" in T.replace("strict_", "").replace("sat_", "")[0] else "") + Bm[w]
    if pre == "XG":
        out.append("constexpr %s g_zero {static_cast<%s>(0)};\n" % (T, Bt))
    if pre == "XF":
        out.append("inline %s zero_fn() { return %s{static_cast<%s>(0)}; }\n" % (T, T, Bt))
    if pre:
        out.append("auto f(%s x) { %s }\n" % (T, body))
    else:
        out.append("auto f() { %s }\n" % body)
    out.append("#endif\n")
    desc.append("%d\t%s" % (i, d))
out.append("int main() { return 0; }\n")
open(sys.argv[1], "w").write("".join(out))
open(sys.argv[2], "w").write("\n".join(desc) + "\n")
print(len(cases))
