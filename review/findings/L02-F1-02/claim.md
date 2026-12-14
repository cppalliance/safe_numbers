---
id: L02-F1-02
lane: L02
framing: F1
title: uniform_int_distribution<u128> and <i128> with std::mt19937 return values outside [a, b] when the range holds exactly 2^64 or 2^96 values (the lower bound is not added)
contract: C.UTIL.RANDOM.1
class: soundness
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: random
---
## Expected (per contract)

C.UTIL.RANDOM.1: "Every generated value `v` satisfies `a() <= v <= b()`", and the distribution
"Works with standard and Boost engines".
doc/modules/ROOT/pages/random.adoc:13-16: the specialization enables "uniform random number
generation that returns safe integers directly", "works with any standard or Boost random engine
(`std::mt19937`, `std::mt19937_64`, `boost::random::mt19937`, etc.)", and supports `u128` and `i128`.

So `boost::random::uniform_int_distribution<u128> {u128{2^64}, u128{2^65 - 1}}` drawn with a
`std::mt19937` must return values in `[18446744073709551616, 36893488147419103231]`, and
`boost::random::uniform_int_distribution<i128> {i128{-2^63}, i128{2^63 - 1}}` must return values in
`[-9223372036854775808, 9223372036854775807]`.

## Observed

`std::mt19937 eng {42};`, 1000 draws each, no exception, no error:

- `uniform_int_distribution<u128>(2^64, 2^65 - 1)`: 1000 of 1000 draws are below `a()`. First draw:
  `14693624574866742374` (high word 0, low word `0xcbea3db35fe1dc66`). Every draw is a 64-bit
  number in `[0, 2^64 - 1]`: the lower bound `2^64` is never added.
- `uniform_int_distribution<i128>(-2^63, 2^63 - 1)`: 507 of 1000 draws are above `b()`. First draw:
  `14693624574866742374`. Every draw is in `[0, 2^64 - 1]` instead of `[-2^63, 2^63 - 1]`.
- Same defect on a narrower type with an engine of matching width:
  `uniform_int_distribution<u64>(2^48, 2^49 - 1)` with `std::ranlux24_base`: 1000 of 1000 draws are
  below `a()` (first draw `102780315736991`).

Controls in the same TU that stay in range: `uniform_int_distribution<u128>(2^64, 2^65)` (one more
value) with `std::mt19937`, and the failing range `(2^64, 2^65 - 1)` with `std::mt19937_64`.

Condition: the number of values `b - a + 1` is a power (exponent 2 or more) of the number of values
of the engine. For a 32-bit engine (`std::mt19937`, `boost::random::mt19937`) that is `2^64` and
`2^96` values, which only a 128-bit type can hold without being the full range of the type; for the
24-bit `std::ranlux24_base` it is `2^48`, and `2^96` for the 128-bit types (observed:
`[2^96, 2^97 - 1]`). When `a` is small the draws stay inside `[a, b]` by chance, but are still drawn
from `[0, b - a]` instead of `[a, b]`.
Also observed (not in the reproducer): `boost::random::mt19937` gives the same result as
`std::mt19937`; the ranges `[2^96, 2^97 - 1]` and `[MAX - 2^64 + 1, MAX]` fail the same way for
`u128` and `i128`; and a `bounded_uint<65536U, 131071U>` distribution drawn with an 8-bit engine
(`std::independent_bits_engine<std::mt19937, 8, std::uint8_t>`) throws `std::domain_error` on every
draw, because the out-of-range number reaches the bounded constructor.

Where the value comes from: `include/boost/safe_numbers/random.hpp:141` returns
`SafeT{detail::generate_uniform_int(eng, _min, _max)}`; in Boost.Random
`boost/random/uniform_int_distribution.hpp:120-124` the branch "The destination range is an integer
power of the generator's range" returns `static_cast<result_type>(result)` without adding
`min_value`. The same call on builtin types shows the same values
(`boost::random::uniform_int_distribution<std::uint32_t>(65536, 131071)` with an 8-bit engine), so
the defect is upstream; safe_numbers relies on that function for the range guarantee of
C.UTIL.RANDOM.1.

## Reproduce
review/findings/L02-F1-02/run.sh
