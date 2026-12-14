---
id: L06-F1-02
lane: L06
framing: F1
title: uniform_int_distribution on a bounded type returns values outside [a, b], or throws std::domain_error on every draw of its default range, when the range holds a power of the engine's number of values
contract: C.UTIL.RANDOM.1
class: soundness
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: random
related: L02-F1-02
---
## Expected (per contract)

C.UTIL.RANDOM.1 (DOC, random.adoc:13-117): "Every generated value `v` satisfies `a() <= v <= b()`. The default
range is `[numeric_limits<SafeT>::min(), numeric_limits<SafeT>::max()]`, which for a bounded type is its
declared bounds, so a bounded result always satisfies C.BOUNDED.INVARIANT.1. Works with standard and Boost
engines."

`doc/modules/ROOT/pages/random.adoc`, section "Bounded Types": "For `bounded_uint<Min, Max>`, the default range
is the declared bounds of the type", with a default-constructed distribution drawing a value "in [0, 100]".

So a default-constructed distribution over a bounded type must return a value of that type on every draw,
with any standard engine, and a distribution over `[a, b]` must return values in `[a, b]`.

## Observed

`std::ranlux24_base eng {42};` (a standard engine with 2^24 values), 1000 draws each:

| type | range | below `a()` | above `b()` | threw `std::domain_error` |
|---|---|---|---|---|
| `bounded_uint<2^48, 2^49 - 1>` (basis `u64`) | default (declared bounds) | 0 | 0 | 1000 |
| `bounded_uint<0, 2^50>` (basis `u64`) | `[2^48, 2^49 - 1]` | 1000 | 0 | 0 |
| `bounded_int<-2^48, -1>` (basis `i64`) | default (declared bounds) | 0 | 0 | 1000 |
| `bounded_int<-2^48, 2^48>` (basis `i64`) | `[-2^48, -1]` | 0 | 1000 | 0 |

- Rows 1 and 3: the default-range distribution of the type cannot produce a single value. Every draw throws
  `std::domain_error` ("bounded_uint value out of range" / "bounded_int value out of range") out of
  `operator()`.
- Rows 2 and 4: every draw is returned with no error and lies outside `[a(), b()]`. The value is inside the
  declared domain of the type, so the bounded constructor accepts it: a silent wrong value.

In all four rows the engine output is assembled into a number in `[0, 2^48 - 1]` and the lower bound of the
range is never added.

Controls in the same TU, all in range and without exception: row 1 with `std::mt19937`, row 3 with
`std::mt19937_64`, and rows 2 and 4 with one more value in the range (`[2^48, 2^49]`, `[-2^48, 0]`) and
`std::ranlux24_base`.

Condition: the number of values `b - a + 1` is a power, with exponent 2 or more, of the number of values of
the engine, and is not the full range of the underlying type. Also observed, not in the reproducer: with
`std::mt19937` (2^32 values) the same happens for ranges of 2^64 values, which need a `u128` or `i128` basis:
`bounded_uint<2^64, 2^65 - 1>` and `bounded_int<-2^64, -1>` throw on every draw of the default range, and
`bounded_uint<0, 2^66>` with the range `[2^64, 2^65 - 1]` returns 1000 of 1000 draws below `a()`.

Root cause, shared with L02-F1-02 (which shows it on `u128`, `i128` and `u64`): `include/boost/safe_numbers/random.hpp:141`
and `:147` return `SafeT{detail::generate_uniform_int(eng, min, max)}`, and Boost.Random's
`boost/random/uniform_int_distribution.hpp:120-124` (branch "The destination range is an integer power of the
generator's range") returns the assembled number without adding `min_value`. L02-F1-02 already notes, outside
its reproducer, a `bounded_uint` distribution that throws on every draw with an 8-bit engine adaptor. What
this finding adds is a reproducer on bounded types with a standard engine: the documented default-constructed
distribution of a bounded type throwing on every draw (rows 1 and 3), and the silent rows 2 and 4, where the
range lies inside a wider domain and the bounded constructor cannot catch the value.

## Reproduce

review/findings/L06-F1-02/run.sh
