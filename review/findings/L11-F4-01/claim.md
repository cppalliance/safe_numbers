---
id: L11-F4-01
lane: L11
framing: F4
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT on Clang, a constant MIN / -1 or MIN % -1 is never diagnosed for any signed type (the page's own example i32{INT32_MIN} / i32{-1} builds), because the condition of that check calls numeric_limits::min() and Clang answers 0 to __builtin_constant_p for it
contract: C.CA.DIAG.1
class: diagnostics
proposed-severity: S3
configs-observed: [clang-O2, clang-asan]
upstream: none
related: L05-F2-02
---
## Expected (per contract)

C.CA.DIAG.1 (DOC): with the macro defined and optimization on, "A build error is produced when a
constant operand: ... (b) forms `MIN / -1` or `MIN % -1` on S: policies `throw_exception`,
`strict`". About Clang the clause says: "Clang 14 or later catches the common cases and may report
through a link error against `_compile_assert_fail`."

doc/modules/ROOT/pages/compile_time_checks.adoc:

- :36-38 the table row "Signed division, modulo | forms `INT_MIN / -1` or `INT_MIN % -1` |
  `throw_exception`, `strict`".
- :69 one of the four examples of the page:
  `i32 bad_min()  { return i32{INT32_MIN} / i32{-1};} // build error: signed division overflow (min / -1)`.
- :90 "*Clang* (14 or later) catches the common cases (for example the default `throw_exception`
  operators), but is more conservative through deep call chains and may report a caught violation
  as a link error".
- :92 "*Divide-by-zero and shift-past-width are the most portable.*"; the Jamfile comment
  (test/Jamfile:183-186) puts the `min / -1` check in the same group: "Divide-by-zero,
  shift-past-width and min/-1 assert on direct constant comparisons and fire on every gcc/arch."

`i32 / i32` is a default `throw_exception` operator, and the expression is the page's own example.
So with Clang 14 or later, in an optimized build with the macro, `i32{INT32_MIN} / i32{-1}` in a
function with no call depth of its own must be a build error (compile or link), as the zero
divisor `i32{10} / i32{0}` in the same function is.

The clause hedges Clang ("the common cases", "more conservative through deep call chains"). The
validator has to weigh that hedge. What is observed is not a call-depth effect: see form 7 and the
cause below.

## Observed

`run.sh` defines the macro in every config and first builds the control, `i32{10} / i32{0}`. Then
it builds eight forms of C.CA.DIAG.1 (b), each as the only statement of a `[[gnu::noinline]]`
function with constant operands.

Apple Clang 21, `-O2` (clang-O2) and `-O1` with ASan (clang-asan):

| Form | Expression | Result with the macro |
|---|---|---|
| 0 (control) | `i32{10} / i32{0}` | build error: "call to '..._compile_assert_fail_18()' declared with 'error' attribute: signed division by zero" |
| 1 | `i32{INT32_MIN} / i32{-1}` (compile_time_checks.adoc:69) | builds; throws `std::overflow_error` "Overflow detected in i32 division" |
| 2 | `i32{INT32_MIN} % i32{-1}` | builds; throws "Overflow detected in i32 modulo" |
| 3 | `i8{INT8_MIN} / i8{-1}` | builds; throws "Overflow detected in i8 division" |
| 4 | `i16{INT16_MIN} % i16{-1}` | builds; throws "Overflow detected in i16 modulo" |
| 5 | `i64{INT64_MIN} / i64{-1}` | builds; throws "Overflow detected in i64 division" |
| 6 | `i32 v{INT32_MIN}; v /= i32{-1};` | builds; throws "Overflow detected in i32 division" |
| 7 | form 1 in a `[[gnu::flatten]]` function (the whole call chain is inlined into it) | builds; throws "Overflow detected in i32 division" |
| 8 | `div<overflow_policy::throw_exception>(i32{INT32_MIN}, i32{-1})` | builds; throws "Overflow detected in i32 division" |

Other compilers and levels (outside `sn-matrix` unless a config is named):

- Apple Clang 21 at `-O1` and `-O3`: the control is rejected, form 1 builds. (At `-Os` the
  control builds as well, so that level compares nothing.)
- Clang 23.1.7 (the clang-fuzz compiler) at `-O2` without sanitizers: the control is rejected,
  forms 1 and 2 build.
- Clang 18.1.3 on Linux aarch64 (local container `clion/ubuntu-arm64/cpp-env:1.0`), `-O2`: the
  control is rejected, forms 1, 2 and 7 build. With the harness set up inside that container
  (`sn-setup`, `sn-matrix`): `VIOLATION` in clang-O2 and clang-asan, pass in the GCC 13.3 configs.
- A sweep of 392 forms of C.CA.DIAG.1 (a) to (e) on the 8 to 64 bit types with Apple Clang 21 `-O2`
  (kept in the hunter's scratch directory): the 32 forms that build without any reference to
  `_compile_assert_fail` and are not `next_multiple_of` are exactly the 32 `MIN / -1` and
  `MIN % -1` forms (4 widths, throwing and `strict_`, `/`, `%`, `/=`, operands held in `const`
  locals). Every other operator form is rejected at compile or link time.
- GCC 16.2 (gcc-O2 with the macro, gcc-ca, gcc-ubsan, simd-array) and GCC 13.3 on Linux: every
  form is a compile error "signed division overflow (min / -1)" or "signed modulo overflow
  (min % -1)". GCC 16.2 rejects all 392 forms of the sweep at `-O1`, `-O2`, `-O3`, `-Os` and `-Oz`.
- clang-ubsan and clang-fuzz (sanitizer builds) do not reject the control either, so nothing is
  compared there. At `-O0` the checks are inert (C.CA.SCOPE.1).

Cause. The two checks are written with the condition as the guard and a function call inside the
condition (include/boost/safe_numbers/detail/signed_integer_basis.hpp:2234 for `/`, :2529 for `%`):

```cpp
BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(!(lhs_basis == std::numeric_limits<BasisType>::min() && rhs_basis == static_cast<BasisType>(-1)), "signed division overflow (min / -1)");
```

The guard is `__builtin_constant_p(<that condition>)` (detail/compile_assert.hpp:123). Clang
answers 0 to `__builtin_constant_p` in the front end for an argument that is not already a
constant expression and contains a call it can not rule out side effects for, so the guard is 0
before any inlining and the check is removed whatever the operands are. A standalone probe with no
library code (kept in the hunter's scratch directory; `always_inline` templates called with
`INT_MIN` and `-1`, `-O2`) prints:

| Guard argument | GCC 16.2, GCC 13.3 | Apple Clang 21, Clang 18.1.3, Clang 23.1.7 |
|---|---|---|
| `!(lhs == std::numeric_limits<B>::min() && rhs == static_cast<B>(-1))` (the library's form) | 1 | 0 |
| the same with `min()` held in a local `constexpr` variable | 1 | 1 |
| `__builtin_constant_p(lhs) && __builtin_constant_p(rhs)` (operands named, as at :2229) | 1 | 1 |
| `rhs != B{0}` (the zero-divisor form) | 1 | 1 |

The zero-divisor check five lines above (:2229) names its operand and its condition has no call,
which is why the control is rejected in the same function at the same call depth.

L05-F2-02 and L02-F2-01 skipped the `MIN` rows on Clang because their 64-bit control was not
diagnosed there; they report the 128-bit types, where the argument is a class object. This claim
is about the 8 to 64 bit types on Clang.

## Reproduce
review/findings/L11-F4-01/run.sh

(`run.sh` defines the macro itself. It exits 0 without comparing when the config does not reject
the control. A form that builds is run; it prints the `VIOLATION` line and the exception the
operation ends in.)
