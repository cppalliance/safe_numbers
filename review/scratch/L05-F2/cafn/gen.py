#!/usr/bin/env python3
# Generates one TU per (type, form) for the C.CA.DIAG.1 matrix: constant operands, runtime code.
import os, sys
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
U = ['u8', 'u16', 'u32', 'u64', 'u128']
S = ['i8', 'i16', 'i32', 'i64', 'i128']
HDR = '''#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <cstdint>
#include <limits>
using namespace boost::safe_numbers;
template <typename T> T mk(long long v) { return T {static_cast<typename T::basis_type>(v)}; }
template <typename T> T mx() { return T {std::numeric_limits<typename T::basis_type>::max()}; }
template <typename T> T mn() { return T {std::numeric_limits<typename T::basis_type>::min()}; }
template <typename V> void sink(const V&) {}
int main()
{
    try
    {
        %s
    }
    catch (...)
    {
    }
    std::puts("built");
    return 0;
}
'''
cases = []
def add(name, body):
    cases.append((name, body))

for t in U + S:
    for pref in ['', 'sat_', 'strict_']:
        T = pref + t
        add(f'divzero_op_{T}', f'const auto a {{mk<{T}>(10)}}; const auto b {{mk<{T}>(0)}}; sink(a / b);')
        add(f'modzero_op_{T}', f'const auto a {{mk<{T}>(10)}}; const auto b {{mk<{T}>(0)}}; sink(a % b);')
    add(f'divzero_compound_{t}', f'auto a {{mk<{t}>(10)}}; const auto b {{mk<{t}>(0)}}; a /= b; sink(a);')
    for fn in ['saturating_div', 'saturating_mod', 'overflowing_div', 'overflowing_mod', 'strict_div', 'strict_mod']:
        add(f'{fn}_{t}', f'const auto a {{mk<{t}>(10)}}; const auto b {{mk<{t}>(0)}}; sink({fn}(a, b));')
    for pol in ['throw_exception', 'saturate', 'overflow_tuple', 'strict']:
        add(f'div_generic_{pol}_{t}', f'const auto a {{mk<{t}>(10)}}; const auto b {{mk<{t}>(0)}}; sink(div<overflow_policy::{pol}>(a, b));')
        add(f'mod_generic_{pol}_{t}', f'const auto a {{mk<{t}>(10)}}; const auto b {{mk<{t}>(0)}}; sink(mod<overflow_policy::{pol}>(a, b));')
    # add, sub, mul
    for pref in ['', 'strict_']:
        T = pref + t
        add(f'add_op_{T}', f'const auto a {{mx<{T}>()}}; const auto b {{mk<{T}>(1)}}; sink(a + b);')
        add(f'sub_op_{T}', f'const auto a {{mn<{T}>()}}; const auto b {{mk<{T}>(1)}}; sink(a - b);')
        add(f'mul_op_{T}', f'const auto a {{mx<{T}>()}}; const auto b {{mk<{T}>(2)}}; sink(a * b);')
    add(f'add_compound_{t}', f'auto a {{mx<{t}>()}}; const auto b {{mk<{t}>(1)}}; a += b; sink(a);')
    for fn, e in [('strict_add', 'mx<%s>(), mk<%s>(1)'), ('strict_sub', 'mn<%s>(), mk<%s>(1)'), ('strict_mul', 'mx<%s>(), mk<%s>(2)')]:
        add(f'{fn}_{t}', f'sink({fn}({e % (t, t)}));')
    for pol in ['throw_exception', 'strict']:
        add(f'add_generic_{pol}_{t}', f'sink(add<overflow_policy::{pol}>(mx<{t}>(), mk<{t}>(1)));')
        add(f'sub_generic_{pol}_{t}', f'sink(sub<overflow_policy::{pol}>(mn<{t}>(), mk<{t}>(1)));')
        add(f'mul_generic_{pol}_{t}', f'sink(mul<overflow_policy::{pol}>(mx<{t}>(), mk<{t}>(2)));')
    add(f'add_generic_throw_on_sat_{t}', f'sink(add<overflow_policy::throw_exception>(mx<sat_{t}>(), mk<sat_{t}>(1)));')

for t in S:
    for pref in ['', 'strict_']:
        T = pref + t
        add(f'mindiv_op_{T}', f'const auto a {{mn<{T}>()}}; const auto b {{mk<{T}>(-1)}}; sink(a / b);')
        add(f'minmod_op_{T}', f'const auto a {{mn<{T}>()}}; const auto b {{mk<{T}>(-1)}}; sink(a % b);')
    add(f'mindiv_strict_fn_{t}', f'sink(strict_div(mn<{t}>(), mk<{t}>(-1)));')
    add(f'minmod_strict_fn_{t}', f'sink(strict_mod(mn<{t}>(), mk<{t}>(-1)));')
    add(f'mindiv_generic_throw_{t}', f'sink(div<overflow_policy::throw_exception>(mn<{t}>(), mk<{t}>(-1)));')
    add(f'mul_under_{t}', f'const auto a {{mn<{t}>()}}; const auto b {{mk<{t}>(2)}}; sink(a * b);')
    add(f'sub_over_{t}', f'const auto a {{mx<{t}>()}}; const auto b {{mk<{t}>(-1)}}; sink(a - b);')
    add(f'add_under_{t}', f'const auto a {{mn<{t}>()}}; const auto b {{mk<{t}>(-1)}}; sink(a + b);')

for t in U:
    bits = int(t[1:])
    for pref in ['', 'strict_']:
        T = pref + t
        add(f'shl_op_{T}', f'const auto a {{mk<{T}>(1)}}; const auto b {{mk<{T}>({bits})}}; sink(a << b);')
        add(f'shr_op_{T}', f'const auto a {{mk<{T}>(1)}}; const auto b {{mk<{T}>({bits})}}; sink(a >> b);')
        add(f'shl_frontier_{T}', f'const auto a {{mk<{T}>(1)}}; const auto b {{mk<{T}>({bits - 1})}}; sink(a << b);')
    add(f'strict_shl_{t}', f'sink(strict_shl(mk<{t}>(1), mk<{t}>({bits})));')
    add(f'strict_shr_{t}', f'sink(strict_shr(mk<{t}>(1), mk<{t}>({bits})));')
    add(f'shl_generic_throw_{t}', f'sink(shl<overflow_policy::throw_exception>(mk<{t}>(1), mk<{t}>({bits})));')
    add(f'shr_generic_strict_{t}', f'sink(shr<overflow_policy::strict>(mk<{t}>(1), mk<{t}>({bits})));')

for name, body in cases:
    with open(os.path.join(out, name + '.cpp'), 'w') as f:
        f.write(HDR % body)
print(len(cases))
