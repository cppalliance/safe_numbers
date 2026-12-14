---
id: L03-F4-04
lane: L03
framing: F4
title: With -std=c++23 or later std::numeric_limits of every safe type (integer, float and bounded) has no has_denorm and no has_denorm_loss member, although the docs list both and the specialization of the basis type still has them
contract: C.LIMITS.INT.1
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.LIMITS.INT.1 (DOC; ANSWERED(Q-16)), applies to `std::numeric_limits<T>` for U and S: "Every static
constant equals the same member of `std::numeric_limits<basis_type>`."

C.LIMITS.FLOAT.1 (DOC): "Every member delegates to `float` or `double`".

C.LIMITS.BOUNDED.1 (DOC): "Constants delegate to the underlying builtin type."

doc/modules/ROOT/pages/limits.adoc:

- :68-70, in the synopsis of every specialization, with no condition on the language version:
  `// Deprecated in C++23`,
  `static constexpr std::float_denorm_style has_denorm = std::numeric_limits<basis_type>::has_denorm;`,
  `static constexpr bool has_denorm_loss = std::numeric_limits<basis_type>::has_denorm_loss;`
- :116-117, in the table of values for the unsigned types: "`has_denorm` | `std::denorm_absent`" and
  "`has_denorm_loss` | `false`".

In C++23 and C++26 `std::numeric_limits<B>::has_denorm` and `has_denorm_loss` are deprecated, not
removed: the control of the reproducer reads them for `std::uint8_t`, `std::int32_t` and `double`
with libstdc++ 16 and with libc++ (Apple Clang 21, Clang 23), and
`std::numeric_limits<boost::int128::uint128>` has them too. So "the same member of
`std::numeric_limits<basis_type>`" exists in these modes.

The library is built above C++20 by its own workflows: `.github/workflows/amalgamate.yml:130` builds
the single header with `-std=c++20` and `-std=c++23`, and `.github/workflows/ci.yml:47-49` keeps "the
oldest and the newest standard of each compiler". doc/modules/ROOT/pages/simd.adoc:17-18 describes
the C++26 `std::simd` backend.

## Observed

`include/boost/safe_numbers/limits.hpp:37-40` declares the two members only under
`#if ((!defined(_MSC_VER) && (__cplusplus <= 202002L)) || (defined(_MSC_VER) && (_MSVC_LANG <= 202002L)))`.
The same guard is repeated in the `bounded_uint`, `bounded_int` and `bounded_float` specializations
(`:104`, `:150`, `:198`). test/test_limits.cpp:31 and :75 guard the checks of the two members with
the same condition, so no test reads them above C++20.

`run.sh` builds `repro.cpp` with `-std=c++23` added after the source. Each row is a separate build
(`-DSN_FORM=n`) and each fails to compile, in all ten configs:

| form | expression | basis member it must equal |
|---|---|---|
| 1 | `std::numeric_limits<u8>::has_denorm` | `std::numeric_limits<std::uint8_t>::has_denorm` |
| 2 | `std::numeric_limits<i32>::has_denorm_loss` | `std::numeric_limits<std::int32_t>::has_denorm_loss` |
| 3 | `std::numeric_limits<f64>::has_denorm` | `std::numeric_limits<double>::has_denorm` (`std::denorm_present`) |
| 4 | `std::numeric_limits<sat_u128>::has_denorm` | `std::numeric_limits<boost::int128::uint128>::has_denorm` |
| 5 | `std::numeric_limits<bounded_uint<0U, 100U>>::has_denorm` | `std::numeric_limits<std::uint8_t>::has_denorm` |

Diagnostics (form 1):

- GCC 16.2: `error: 'has_denorm' is not a member of
  'std::numeric_limits<boost::safe_numbers::detail::unsigned_integer_basis<unsigned char> >'`
- Apple Clang 21: `error: no member named 'has_denorm' in
  'std::numeric_limits<boost::safe_numbers::detail::unsigned_integer_basis<unsigned char>>'`

Control, checked by `run.sh` in every config with the same `-std=c++23`: the TU without `SN_FORM`
reads `has_denorm` and `has_denorm_loss` of `std::uint8_t`, `std::int32_t` and `double`, and `digits`
and `has_infinity` of the safe types; it builds and passes.

Other language modes:

- `SN_STD=-std=c++26 review/findings/L03-F4-04/run.sh gcc-O2` gives the same five violations.
- With `-std=c++20` (the default of the harness configs) the five expressions compile and equal
  the basis members; the reproducer refuses to run in that mode (exit 2).

A program that reads `std::numeric_limits<T>::has_denorm` for a generic `T` therefore builds for
`std::uint8_t`, `double` and `boost::int128::uint128` in C++23 and stops building when `T` is a safe
type.

## Reproduce

review/findings/L03-F4-04/run.sh
