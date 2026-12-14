---
id: L04-F1-03
lane: L04
framing: F4
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, division or modulo of a signed handler type by a constant zero is a build error, although handler types are exempt and the handler defines the result
contract: C.CA.EXEMPT.1
class: diagnostics
proposed-severity: S3
configs-observed: [gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.CA.EXEMPT.1: with the macro defined there is "No diagnostic for: ... user handler types"
(doc/modules/ROOT/pages/policies.adoc:195: "the compile-time overflow checks ... do not fire for
handler types since their results are defined by the handler"; compile_time_checks.adoc:25-26).

C.CA.NOCHANGE.1: the feature "never changes program behavior"; results are identical with the macro
on and off (PLAN 2.4, last differential).

C.HANDLER.RESULT.1 and C.HANDLER.FALLBACK.1 (b): for integer division or modulo by zero `on_error`
receives the dividend and its return value is the result. C.POLICY.CONSTEXPR.1: "A handler that
returns a value works in constant expressions".

So for `using wrap_i32 = basic_i32<wrapping_handler>;` (the documented handler that returns its
argument), `wrap_i32{10} / wrap_i32{0}` and `wrap_i32{10} % wrap_i32{0}` must build with the macro
defined, in runtime code and in constant expressions, and yield 10.

## Observed

With `-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT` and optimization:

- GCC 16.2 (`-O2`), runtime code with constant operands
  (`const wrap_i32 a {10}; const wrap_i32 b {0}; const auto q {a / b};`):
  `error: call to 'boost::safe_numbers::detail::impl::_compile_assert_fail_18' declared with attribute error: signed division by zero`;
  for `%`: `... signed modulo by zero`.
- GCC, constant expression (`constexpr auto r {wrap_i32{10} / wrap_i32{0}};`):
  `error: call to non-'constexpr' function '... _compile_assert_fail_18()'`. The probe reports the
  expression as not constant for `basic_i8`, `basic_i32` and `basic_i128` handler types.
- Apple Clang 21 and Clang 23 (`-O1`, `-O2`): the runtime form fails at link time on the undefined
  `_compile_assert_fail_18`, and the constant expression is rejected for `basic_i8` and `basic_i32`.

Without the macro, or at `-O0` (where the checks are inert), the same code builds and yields 10 in
both forms. With runtime (non-constant) operands the handler result is 10 with the macro on and off.

The unsigned counterpart builds and yields 10 with the macro defined: `basic_u32<wrapping_handler>{10U} / {0U}`
and `% {0U}` (control in the reproducer). So do `wrap_i32{INT32_MIN} / wrap_i32{-1}` and
`wrap_i32{INT32_MAX} + wrap_i32{1}`.

Code: the unsigned helper guards the assertion with `if constexpr (!is_user_handler_v<Policy>)`
(include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:1746-1751); the signed helpers assert
unconditionally (include/boost/safe_numbers/detail/signed_integer_basis.hpp:2229 for `/`, :2524 for
`%`), under a comment that names only `throw_exception`, `saturate` and `strict` as the policies
that reach the template.

## Reproduce
review/findings/L04-F1-03/run.sh

(`run.sh` defines the macro itself in every config. Step 1 runs the constant-expression probes;
step 2 rebuilds the same TU with `-DSN_RUNTIME_FORM` and reports the failed build.)
