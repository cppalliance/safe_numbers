---
id: L04-F3-02
lane: L04
framing: F3
title: rotl(x, INT_MIN) and rotr(x, INT_MIN) negate the count as an int (signed overflow, undefined behavior) for every unsigned type, so the call is not a constant expression and UBSan reports it, although std::rotl and std::rotr are defined for that count
contract: C.BIT.ROT.1
class: ub
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: core, int128
---
## Expected (per contract)

C.BIT.ROT.1: "Return `std::rotl` and `std::rotr` of the underlying value for every `int` count,
including negative counts and counts `>= N`. `noexcept`."

doc/modules/ROOT/pages/bit.adoc:77-81 and :90-94 declare both functions `constexpr` and `noexcept`,
refer to `std::rotl` and `std::rotr`, and state no precondition on `s`.

`std::rotl(x, s)` is defined for every `int s` ([bit.rotate]: with `r = s % N`, the result is `x`
when `r` is 0). `INT_MIN % N` is 0 for `N` = 8, 16, 32, 64 and 128, so `rotl(x, INT_MIN)` and
`rotr(x, INT_MIN)` must return `x`, without undefined behavior, and must be usable in a constant
expression like the `std::` functions.

PLAN 2.5: constant evaluation rejects core-language undefined behavior.

## Observed

`rotl` and `rotr` (include/boost/safe_numbers/bit.hpp:137-144, :161-168) call `boost::core::rotl`
and `boost::core::rotr` for `u8` to `u64` and, through argument-dependent lookup,
`boost::int128::rotl` and `boost::int128::rotr` for `u128`. All four compute
`static_cast<unsigned>(-s)` (Boost.Core `boost/core/bit.hpp`:658 and :667; Boost.Int128
`boost/int128/bit.hpp`:103 and :110). For `s == INT_MIN` the negation overflows `int`.

| Call | Constant evaluation, GCC 16, Apple Clang 21, Clang 23 | gcc-ubsan | clang-ubsan, clang-fuzz | other configs |
|---|---|---|---|---|
| `std::rotl(std::uint32_t{0x12}, INT_MIN)`, `std::rotr(std::uint16_t{0x12}, INT_MIN)` (reference, `static_assert` in the reproducer) | constant, value `0x12` | | | |
| `rotl` and `rotr` of `u8 u16 u32 u64` with `INT_MIN` | not constant | UBSan report, abort | UBSan report, abort | returns `x` |
| `rotl` and `rotr` of `u128` with `INT_MIN` | not constant | returns `x`, no report | UBSan report, abort | returns `x` |
| `rotl(sat_u32{0x12}, INT_MIN)`, `rotr(strict_u64{0x12}, INT_MIN)` | not constant | (not run) | (not run) | (not run) |

Diagnostics:

- GCC 16.2, `constexpr auto r {rotl(u32{0x12U}, INT_MIN)};`:
  `boost/core/bit.hpp:658:77: error: overflow in constant expression`.
- Apple Clang 21 and Clang 23, the same initializer: `boost/core/bit.hpp:658:100: note: value
  2147483648 is outside the range of representable values of type 'int'`.
- gcc-ubsan: `boost/core/bit.hpp:658:77: runtime error: negation of -2147483648 cannot be
  represented in type 'int'` (`rotl`) and the same at `:667:77` (`rotr`).
- clang-ubsan and clang-fuzz: the same report at `boost/core/bit.hpp:658:100` and `:667:100`, and
  for `u128` at `boost/int128/bit.hpp:103:81` and `:110:81`.

In the configs without a sanitizer the runtime call returned `x` for every type (gcc-O0, gcc-O2,
gcc-ca, simd-array, clang-O0, clang-O2, clang-asan).

Controls: `rotl(u32{0x12}, INT_MIN + 1)`, `rotr(u32{0x12}, INT_MIN + 1)`, `rotl(u8{0x12}, INT_MAX)`,
`rotr(u64{0x12}, -128)` and `rotl(u128{...}, INT_MIN + 1)` are constant expressions, and
`rotl(u32{0x12}, INT_MIN + 1)` equals `std::rotl` at runtime in every config with no report.

## Reproduce
review/findings/L04-F3-02/run.sh

(`run.sh` first builds `repro.cpp` with `-DSN_CONSTANT_SIDE`, one `constexpr` initializer of
`rotl(u32{0x12U}, INT_MIN)`, and prints the compiler's reason for rejecting it. It then builds and
runs `repro.cpp` without the macro: twelve
constant-evaluation probes, and each runtime call in a forked child, so that a sanitizer report
ends the child only. The reproducer calls `rotl` and `rotr` and performs no undefined operation of
its own.)
