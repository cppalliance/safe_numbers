# Validator scope sweep for L05-F2-02: one TU per (form, width), compile-only, macro defined.
# Usage: python3 -I sweep.py <config> <outdir>. Run from the repo root.
# Prints, per form, whether the 64-bit and the 128-bit TU are diagnosed.
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

cfg, out = sys.argv[1], sys.argv[2]

P = "overflow_policy::"
forms = []

def zero_div(kind, t, sat, strict, ten, zero):
    for op, name in (("/", "div"), ("%", "mod")):
        forms.append((f"{kind} zero divisor: {t} {op} {t}", f"return {t}{{{ten}}} {op} {t}{{{zero}}};"))
        forms.append((f"{kind} zero divisor: {sat} {op} {sat}", f"return {sat}{{{ten}}} {op} {sat}{{{zero}}};"))
        forms.append((f"{kind} zero divisor: {strict} {op} {strict}", f"return {strict}{{{ten}}} {op} {strict}{{{zero}}};"))
        forms.append((f"{kind} zero divisor: {t} {op}= {t}", f"auto x {{{t}{{{ten}}}}}; x {op}= {t}{{{zero}}}; return x;"))
        forms.append((f"{kind} zero divisor: saturating_{name}", f"return saturating_{name}({t}{{{ten}}}, {t}{{{zero}}});"))
        forms.append((f"{kind} zero divisor: overflowing_{name}", f"return overflowing_{name}({t}{{{ten}}}, {t}{{{zero}}}).first;"))
        forms.append((f"{kind} zero divisor: strict_{name}", f"return strict_{name}({t}{{{ten}}}, {t}{{{zero}}});"))
        forms.append((f"{kind} zero divisor: {name}<throw_exception>", f"return {name}<{P}throw_exception>({t}{{{ten}}}, {t}{{{zero}}});"))
        forms.append((f"{kind} zero divisor: {name}<saturate>", f"return {name}<{P}saturate>({t}{{{ten}}}, {t}{{{zero}}});"))
        forms.append((f"{kind} zero divisor: {name}<overflow_tuple>", f"return {name}<{P}overflow_tuple>({t}{{{ten}}}, {t}{{{zero}}}).first;"))
        forms.append((f"{kind} zero divisor: {name}<strict>", f"return {name}<{P}strict>({t}{{{ten}}}, {t}{{{zero}}});"))

zero_div("unsigned", "U", "sat_U", "strict_U", "ub{10U}", "ub{0U}")
zero_div("signed", "S", "sat_S", "strict_S", "sb{10}", "sb{0}")

smin, m1 = "std::numeric_limits<sb>::min()", "sb{-1}"
for op, name in (("/", "div"), ("%", "mod")):
    forms.append((f"MIN {op} -1: S {op} S", f"return S{{{smin}}} {op} S{{{m1}}};"))
    forms.append((f"MIN {op} -1: strict_S {op} strict_S", f"return strict_S{{{smin}}} {op} strict_S{{{m1}}};"))
    forms.append((f"MIN {op} -1: S {op}= S", f"auto x {{S{{{smin}}}}}; x {op}= S{{{m1}}}; return x;"))
    forms.append((f"MIN {op} -1: strict_{name}", f"return strict_{name}(S{{{smin}}}, S{{{m1}}});"))
    forms.append((f"MIN {op} -1: {name}<throw_exception>", f"return {name}<{P}throw_exception>(S{{{smin}}}, S{{{m1}}});"))
    forms.append((f"MIN {op} -1: {name}<strict>", f"return {name}<{P}strict>(S{{{smin}}}, S{{{m1}}});"))

umax, one = "std::numeric_limits<ub>::max()", "ub{1U}"
forms.append(("unsigned add overflow: U + U", f"return U{{{umax}}} + U{{{one}}};"))
forms.append(("unsigned add overflow: U += U", f"auto x {{U{{{umax}}}}}; x += U{{{one}}}; return x;"))
forms.append(("unsigned add overflow: strict_U + strict_U", f"return strict_U{{{umax}}} + strict_U{{{one}}};"))
forms.append(("unsigned add overflow: strict_add", f"return strict_add(U{{{umax}}}, U{{{one}}});"))
forms.append(("unsigned add overflow: add<throw_exception>", f"return add<{P}throw_exception>(U{{{umax}}}, U{{{one}}});"))
forms.append(("unsigned add overflow: add<strict>", f"return add<{P}strict>(U{{{umax}}}, U{{{one}}});"))

smax = "std::numeric_limits<sb>::max()"
forms.append(("other: U - U underflow", "return U{ub{0U}} - U{ub{1U}};"))
forms.append(("other: U * U overflow", f"return U{{{umax}}} * U{{ub{{2U}}}};"))
forms.append(("other: U << past width", "return U{ub{1U}} << U{ub{200U}};"))
forms.append(("other: U >> past width", "return U{ub{1U}} >> U{ub{200U}};"))
forms.append(("other: S + S overflow", f"return S{{{smax}}} + S{{sb{{1}}}};"))
forms.append(("other: S - S overflow", f"return S{{{smin}}} - S{{sb{{1}}}};"))
forms.append(("other: S * S overflow", f"return S{{{smax}}} * S{{sb{{2}}}};"))

HEAD = """#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <limits>
using namespace boost::safe_numbers;
"""
TYPES = {
    64: "using ub = std::uint64_t; using sb = std::int64_t; using U = u64; using S = i64;"
        " using sat_U = sat_u64; using sat_S = sat_i64; using strict_U = strict_u64; using strict_S = strict_i64;",
    128: "using ub = boost::int128::uint128; using sb = boost::int128::int128; using U = u128; using S = i128;"
         " using sat_U = sat_u128; using sat_S = sat_i128; using strict_U = strict_u128; using strict_S = strict_i128;",
}

def build(job):
    i, w = job
    src = f"{out}/f{i}_{w}.cpp"
    with open(src, "w") as f:
        f.write(HEAD + TYPES[w] + "\nauto bad() { " + forms[i][1] + " }\n")
    r = subprocess.run(["review/harness/bin/sn-cxx", cfg, src, "-c", "-o", f"{out}/f{i}_{w}.o",
                        "-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT"], capture_output=True, text=True)
    if r.returncode == 0:
        return "builds"
    if "_compile_assert_fail" in r.stderr:
        return "diagnosed"
    return "OTHER: " + r.stderr.strip().splitlines()[0][:120]

jobs = [(i, w) for i in range(len(forms)) for w in (64, 128)]
with ThreadPoolExecutor(max_workers=6) as ex:
    res = dict(zip(jobs, ex.map(build, jobs)))

tally = {}
for i, (name, _) in enumerate(forms):
    a, b = res[(i, 64)], res[(i, 128)]
    print(f"{name:55s} 64-bit: {a:10s} 128-bit: {b}")
    key = (name.split(":")[0], a, b)
    tally[key] = tally.get(key, 0) + 1
print()
for (grp, a, b), n in sorted(tally.items()):
    print(f"{n:3d} forms  [{grp}]  64-bit {a}, 128-bit {b}")
