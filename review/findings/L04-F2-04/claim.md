---
id: L04-F2-04
lane: L04
framing: F3
title: shr<overflow_policy::widen> compiles, although it must be a compile error, and reaches BOOST_SAFE_NUMBERS_UNREACHABLE (undefined behavior) when the shift count is at least the width
contract: C.POLICY.WIDEN.2
class: ub
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, clang-O0, clang-O2, clang-ubsan, clang-asan, gcc-ca, simd-array, clang-fuzz]
upstream: none
related: L04-F2-03
---
## Expected (per contract)

C.POLICY.WIDEN.2 (a), Answer (Q-14): "`shr<overflow_policy::widen>` must be a compile error as well: a
widening right shift makes no sense." The clause's oracle for it is "TU fails to compile", as for
`sub<widen>`, `div<widen>` and `mod<widen>`.

doc/modules/ROOT/pages/policies.adoc:485: "The `widen` policy is not supported for `shl` or `shr`."

PLAN 2.5: constant evaluation rejects core-language undefined behavior, and UBSan traps
`__builtin_unreachable()`.

Clause (a) by itself covers only the first observation below (the call compiles: class `api`,
S3). The proposed S1 rests on PLAN 3: undefined behavior reachable from code that the library
accepts. The "no call to it may have undefined behavior" sentence of clause (b) is about `shl`
and is not relied on here.

## Observed

- `shr<overflow_policy::widen>(u8{64}, u8{3})` compiles on GCC 16.2, Apple Clang 21 and Clang 23 and
  returns `u8{8}`. For comparison, `sub<overflow_policy::widen>`, `div<overflow_policy::widen>` and
  `mod<overflow_policy::widen>` are rejected with "static assertion failed: Policy is not supported
  for subtraction" (division, modulo).
- `shr<Policy>` forwards any policy to the primary `shr_helper` template
  (include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:3043-3049). When `rhs >= N` the
  helper's policy chain has no branch for `widen` and ends in `BOOST_SAFE_NUMBERS_UNREACHABLE`
  (:2406-2409), which is `__builtin_unreachable()` on GCC and Clang (detail/config.hpp:54).
  - Constant evaluation: `constexpr auto r {shr<overflow_policy::widen>(u8{1}, u8{8})};` is
    rejected with "'__builtin_unreachable()' is not a constant expression" (GCC) or "subexpression
    not valid in a constant expression" at unsigned_integer_basis.hpp:2408 (Clang). The same for
    `(u8{255}, u8{200})`, `(u16{1}, u16{16})`, `(u32{1}, u32{32})`, `(u64{1}, u64{64})` and
    `(u128{1}, u128{128})`. Counts below the width are constant expressions.
  - Runtime operands, `gcc-ubsan`, `clang-ubsan` and `clang-fuzz`:
    `unsigned_integer_basis.hpp:2408:17: runtime error: execution reached an unreachable program point`,
    and the process aborts.

The sibling `shl<overflow_policy::widen>`, which the same answer says must be supported, is
L04-F2-03.

## Reproduce
review/findings/L04-F2-04/run.sh

(`run.sh` builds `repro.cpp`, which calls `shr<overflow_policy::widen>`. A failed build with a
static assertion about the policy is the conforming outcome and gives exit 0. When it builds, the
program prints `VIOLATION` for the call that compiled and for each call that is not a constant
expression, and `run.sh` requires the compiler diagnostic of the `-DSN_CONSTANT_SIDE` build to name
`BOOST_SAFE_NUMBERS_UNREACHABLE`. In `gcc-ubsan`, `clang-ubsan` and `clang-fuzz` it also runs the
call with runtime operands, so that the undefined behavior is executed only under a sanitizer.)
