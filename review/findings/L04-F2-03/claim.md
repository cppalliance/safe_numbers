---
id: L04-F2-03
lane: L04
framing: F3
title: shl<overflow_policy::widen> reaches BOOST_SAFE_NUMBERS_UNREACHABLE (undefined behavior) for every operand pair in the left-shift error set, for example shl<overflow_policy::widen>(u8{1}, u8{7})
contract: C.POLICY.WIDEN.2
class: ub
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, clang-O0, clang-O2, clang-ubsan, clang-asan, gcc-ca, simd-array, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.POLICY.WIDEN.2 (b), Answer (Q-14): "`shl<overflow_policy::widen>` is meant to be supported. It must
compile, no call to it may have undefined behavior".

This claim rests on that sentence only. It makes no statement about the result type of
`shl<widen>`, its error condition or its response, which the clause lists as not settled.

PLAN 2.5: constant evaluation rejects core-language undefined behavior, and UBSan traps
`__builtin_unreachable()`.

This is lead D-14 of `review/spec/DISCREPANCIES.md` (suggested lane L09), seen here from the
constant-evaluation side.

## Observed

`shl<overflow_policy::widen>(lhs, rhs)` forwards to the primary `shl_helper` template
(include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:3035-3041, :2230-2287). When
`rhs >= N` or `bit_width(lhs) + rhs >= N` (the C.UINT.SHL.1 condition), the helper's policy chain
has no branch for `widen` and ends in `BOOST_SAFE_NUMBERS_UNREACHABLE` (:2280-2283), which is
`__builtin_unreachable()` on GCC and Clang (detail/config.hpp:54).

- Constant evaluation, GCC 16.2 and Apple Clang 21 and Clang 23:
  `constexpr auto r {shl<overflow_policy::widen>(u8{1}, u8{7})};` is rejected with
  "'__builtin_unreachable()' is not a constant expression" (GCC) or "subexpression not valid in a
  constant expression" at `BOOST_SAFE_NUMBERS_UNREACHABLE`, unsigned_integer_basis.hpp:2282 (Clang).
  The same for `(u8{3}, u8{7})`, `(u8{128}, u8{0})`, `(u8{1}, u8{200})`, `(u16{1}, u16{15})`,
  `(u32{1}, u32{31})`, `(u64{1}, u64{63})`.
- Runtime operands, `gcc-ubsan`, `clang-ubsan` and `clang-fuzz`:
  `unsigned_integer_basis.hpp:2282:17: runtime error: execution reached an unreachable program point`,
  and the process aborts.

Controls: outside that condition the call completes in constant evaluation
(`shl<widen>(u8{1}, u8{1})`, `(u8{1}, u8{6})`, `(u32{1}, u32{30})`, `(u64{0}, u64{63})`).

## Reproduce
review/findings/L04-F2-03/run.sh

(`run.sh` first builds `repro.cpp` with `-DSN_CONSTANT_SIDE` and requires the compiler diagnostic
to name `BOOST_SAFE_NUMBERS_UNREACHABLE`; it then runs the probe program, which prints `VIOLATION`
for each call that is not a constant expression. In `gcc-ubsan`, `clang-ubsan` and `clang-fuzz` it
also runs the call with runtime operands, so that the reproducer executes the undefined behavior
only under a sanitizer.)
