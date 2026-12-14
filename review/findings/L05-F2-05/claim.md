---
id: L05-F2-05
lane: L05
framing: F2
title: abs_diff, div_ceil and next_multiple_of call std::terminate on the default types and on sat_ and handler types when the result cannot be returned or the divisor is zero, instead of letting the type's error (an exception, or the exception a user handler throws) reach the caller
contract: C.UTIL.ABSDIFF.1
class: completeness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L06-F3-05
---
## Expected (per contract)

C.UTIL.ABSDIFF.1 (ANSWERED(Q-11)), "Applies to: every integer safe type": "(a) when `|a - b|` cannot
be returned (a signed type with `|a - b| > MAX`, ...), the error must reach the caller through the
type's policy: an exception for the default types, the policy's response for `sat_*`, `strict_*` and
handler types; (b) ending in `std::terminate` is a finding (S2); (c) the `noexcept` of the synopsis
and of the code is to be removed. It is not a promise, and `noexcept(abs_diff(a, b))` being true for
a type whose subtraction can throw is part of the same defect."

C.UTIL.DIVCEIL.1 (ANSWERED(Q-11)): "(a) `b == 0`, and a result that cannot be returned
(`next_multiple_of(u8{255}, u8{2})`, ...), must reach the caller as an error through the type's
policy: an exception for the default types. ... (b) ending in `std::terminate` is a finding (S2)".

The policy's response where the clauses say "through the type's policy":

- `sat_*`, zero divisor: `std::domain_error` (C.UINT.TABLE.1, C.POLICY.EQUIV.1: "division and modulo
  by zero throw `std::domain_error` under `saturate`").
- handler type: C.HANDLER.RESULT.1, "If `on_error` throws or terminates, that is what the operation
  does" (doc/modules/ROOT/pages/policies.adoc:167: "Throwing or terminating instead is equally
  valid").

## Observed

Each call runs in a forked child (`sn::run_in_child`). Same result in all ten configs:

| Call | Required | Observed |
|---|---|---|
| `abs_diff(i8{127}, i8{-128})` (exact result 255) | an exception at the caller | `std::terminate` (SIGABRT) |
| `abs_diff(basic_i8<throwing_handler>{127}, {-128})` | the handler's exception at the caller | `std::terminate` |
| `div_ceil(u32{10}, u32{0})` | an exception at the caller | `std::terminate` |
| `div_ceil(sat_u32{10}, sat_u32{0})` | `std::domain_error` at the caller | `std::terminate` |
| `div_ceil(basic_u32<throwing_handler>{10}, {0})` | the handler's exception at the caller | `std::terminate` |
| `next_multiple_of(u8{255}, u8{2})` (exact result 256) | an exception at the caller | `std::terminate` |
| `next_multiple_of(sat_u32{10}, sat_u32{0})` | `std::domain_error` at the caller | `std::terminate` |

`throwing_handler` is a user handler whose `on_error` throws an exception derived from
`std::runtime_error`. `noexcept(abs_diff(i8{}, i8{}))` is `true` while `noexcept(i8{} - i8{})` is
`false`.

Controls that return as required: `abs_diff(i8{100}, i8{-27}) == 127`,
`div_ceil(u32{10}, u32{3}) == 4`, `abs_diff(sat_i8{127}, sat_i8{-128}) == 127` (the saturating
subtraction clamps, which is the policy's response).

Code: the three functions are declared `noexcept` and are written with the operators of `T`
(`a - b`, `a / b`, `a % b`, `d + ...`, `* b`; include/boost/safe_numbers/integer_utilities.hpp:167-170,
:173-195, :198-201), so whatever the type's subtraction, division or multiplication throws, or
its handler throws, ends the process.

Relation to L06-F3-05: that finding shows the same `noexcept` on `bounded_uint`, together with
intermediate values that leave `[Min, Max]`. This one covers the default types and the policy
forms, where no intermediate value is involved and the caller is owed the type's own error.

## Reproduce
review/findings/L05-F2-05/run.sh
