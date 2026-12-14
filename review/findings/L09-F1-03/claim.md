---
id: L09-F1-03
lane: L09
framing: F4
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, div_ceil and next_multiple_of of a user handler type with a constant zero divisor are a build error, although handler types are exempt from the compile-time checks, the same operands build with / and %, and without the macro the call returns a value
contract: C.CA.EXEMPT.1
class: diagnostics
proposed-severity: S3
configs-observed: [gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L04-F1-03, L09-F1-02
---
## Expected (per contract)

C.CA.EXEMPT.1: with the macro defined there is "No diagnostic for: ... user handler types"
(doc/modules/ROOT/pages/policies.adoc:195: "the compile-time overflow checks ... do not fire for
handler types since their results are defined by the handler").

doc/modules/ROOT/pages/compile_time_checks.adoc:25: "The check fires only where the operation would
otherwise fail at runtime (throw or terminate)."

C.POLICY.CONSTEXPR.1 / policies.adoc:194: "A handler that returns a value works in constant
expressions".

So for `using wrap_u32 = basic_u32<wrapping_handler>;` (the documented handler, which returns its
argument and is `noexcept`), `div_ceil(wrap_u32{10U}, wrap_u32{0U})` and
`next_multiple_of(wrap_u32{10U}, wrap_u32{0U})` must build with the macro defined, as
`wrap_u32{10U} / wrap_u32{0U}` does: at runtime the calls neither throw nor terminate.

One clause points the other way and is quoted for the validator: C.CA.DIAG.1 (e) lists "makes the
divisor zero in `div_ceil` or `next_multiple_of`" without naming policies, from the table row
"`div_ceil`, `next_multiple_of` | makes the divisor zero | n/a (these are always error-on-zero)"
(compile_time_checks.adoc:48-50). For a handler type the premise of that row does not hold: the
calls return (see Observed), so the page's rule at :25 and policies.adoc:195 exclude them.

## Observed

`run.sh` builds four variants per config. Runtime code uses constant operands
(`const wrap_u32 ten {10U}; const wrap_u32 zero {0U};`); the constant-expression variant is
`constexpr auto cd {div_ceil(wrap_u32 {10U}, wrap_u32 {0U})};` next to
`constexpr auto cq {wrap_u32 {10U} / wrap_u32 {0U}};`.

| Build | control: `ten / zero`, `ten % zero`, `div_ceil(ten, three)` | `div_ceil(ten, zero)` | `next_multiple_of(ten, zero)` | `constexpr` `div_ceil(10, 0)` |
|---|---|---|---|---|
| without the macro, every config | build; 10, 10, 4 | builds, returns 11 | builds, returns 0 | builds; `cq` is 10, `cd` is 11 |
| macro, GCC 16.2 `-O2` (gcc-O2, gcc-ca, simd-array) | build; 10, 10, 4 | `error: call to 'boost::safe_numbers::_compile_assert_fail_24' declared with attribute error: div_ceil divisor is zero` | the same error | `error: call to non-'constexpr' function 'void boost::safe_numbers::_compile_assert_fail_24()'` |
| macro, gcc-ubsan (`-O2 -fsanitize=undefined`) | build; 10, 10, 4 | builds, returns 11 | builds, returns 0 | the same `constexpr` error |
| macro, Apple Clang 21 `-O2`, `-O1` and Clang 23 (clang-O2, clang-ubsan, clang-asan, clang-fuzz) | build; 10, 10, 4 | link error: undefined symbol `_compile_assert_fail_24` | the same link error | `non-constexpr function '_compile_assert_fail_24' cannot be used in a constant expression` (integer_utilities.hpp:180) |
| macro, `-O0` (gcc-O0, clang-O0; checks inert) | build; 10, 10, 4 | builds, returns 11 | builds, returns 0 | builds; 10 and 11 |

Code: `div_ceil` asserts `divisor != 0` for every `T` when the macro is defined
(include/boost/safe_numbers/integer_utilities.hpp:177-182, under the comment "div_ceil divides by b
and is noexcept, so a constant zero divisor is always a bug"), with no test for a handler policy.
The unsigned division helper guards the same assertion with `if constexpr (!is_user_handler_v<Policy>)`
(include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:1746-1751), which is why `/` and `%` build.

The values the calls return without the macro (11 and 0) are the subject of L09-F1-02. L04-F1-03
is the same kind of false positive in the signed division helpers.

## Reproduce
review/findings/L09-F1-03/run.sh

(`run.sh` defines or undefines the macro itself in every config. It first builds and runs the three
variants without the macro, then the control with the macro, then each variant with the macro; a
build that fails on `div_ceil divisor is zero` or on `_compile_assert_fail` is reported.)
