#!/usr/bin/env python3
# Table-driven compile battery: one TU per case, -fsyntax-only, through sn-cxx.
# usage: battery.py <casefile.py> <config> [jobs] [filter-substring]
import sys, os, subprocess, re, importlib.util, concurrent.futures, hashlib

ROOT = "/Users/mattborland/Documents/boost/libs/safe_numbers"
HERE = os.path.dirname(os.path.abspath(__file__))

PRELUDE = r'''
#include <boost/safe_numbers.hpp>
#include <algorithm>
#include <array>
#include <atomic>
#include <compare>
#include <concepts>
#include <cstdint>
#include <functional>
#include <map>
#include <numeric>
#include <optional>
#include <ranges>
#include <set>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>
using namespace boost::safe_numbers;
struct wh
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; }
};
struct wh2
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; }
};
using hu8 = basic_u8<wh>;
using h2u8 = basic_u8<wh2>;
using hi32 = basic_i32<wh>;
using hf32 = basic_f32<wh>;
using bu10 = bounded_uint<0U, 10U>;
using bu20 = bounded_uint<0U, 20U>;
using bul10 = bounded_uint<0UL, 10UL>;
using bi5 = bounded_int<-5, 5>;
using bi6 = bounded_int<-5, 6>;
using bf1 = bounded_float<0.0F, 1.0F>;
using bf2 = bounded_float<0.0F, 2.0F>;
using bd1 = bounded_float<0.0, 1.0>;
'''

def classify(log):
    m = re.search(r'error: (.*)', log)
    first = m.group(1).strip() if m else ''
    if re.search(r'static assertion failed|static_assert failed|static assertion', log):
        sm = re.search(r'(?:static assertion failed|static_assert failed)[^\n]*', log)
        return 'static_assert', (sm.group(0) if sm else first)[:200]
    if re.search(r'ambiguous', first):
        return 'ambiguous', first[:200]
    if re.search(r'no match for|invalid operands|no viable|no matching|cannot convert|could not convert|no member named|has no member|deleted|not declared|undeclared|constraint|cannot increment|cannot decrement|invalid argument type|wrong type argument|no type named|template argument deduction|does not name', first):
        return 'no-match', first[:200]
    return 'other', first[:200]

def run_case(args):
    cfg, name, expect, code, extra_inc = args
    h = hashlib.md5((name + code).encode()).hexdigest()[:10]
    d = os.path.join(HERE, 'bat')
    src = os.path.join(d, 'c_%s.cpp' % h)
    with open(src, 'w') as f:
        f.write(PRELUDE + extra_inc + '\n' + code + '\n')
    p = subprocess.run(['review/harness/bin/sn-cxx', cfg, src, '-fsyntax-only'], cwd=ROOT, capture_output=True, text=True)
    log = p.stdout + p.stderr
    ok = (p.returncode == 0)
    kind, first = ('', '')
    if not ok:
        kind, first = classify(log)
    return name, expect, ok, kind, first, src

def main():
    casefile, cfg = sys.argv[1], sys.argv[2]
    jobs = int(sys.argv[3]) if len(sys.argv) > 3 else 6
    filt = sys.argv[4] if len(sys.argv) > 4 else ''
    spec = importlib.util.spec_from_file_location('cases', casefile)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    cases = [c for c in mod.cases() if filt in c[0]]
    extra = getattr(mod, 'EXTRA_INC', '')
    work = [(cfg, n, e, c, extra) for (n, e, c) in cases]
    res = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
        for r in ex.map(run_case, work):
            res.append(r)
    stats = {}
    out = []
    for name, expect, ok, kind, first, src in res:
        if expect == 'R':
            verdict = 'ok-rejected' if not ok else 'LEAD-ACCEPTED'
        else:
            verdict = 'ok-accepted' if ok else 'LEAD-REJECTED'
        key = verdict + ('/' + kind if kind else '')
        stats[key] = stats.get(key, 0) + 1
        out.append('%s\t%s\t%s\t%s\t%s' % (verdict, name, kind, first, os.path.basename(src)))
    tag = os.path.splitext(os.path.basename(casefile))[0]
    with open(os.path.join(HERE, 'res_%s_%s%s.txt' % (tag, cfg, ('_' + re.sub(r'\W', '_', filt)) if filt else '')), 'w') as f:
        f.write('\n'.join(out) + '\n')
    for k in sorted(stats):
        print(cfg, k, stats[k])
    for line in out:
        if line.startswith('LEAD') or '\tother\t' in line or '\tambiguous\t' in line:
            print(line)

main()
