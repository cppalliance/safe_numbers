---
id: L05-F2-02
lane: L05
framing: F4
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, a constant zero divisor, MIN / -1 and MIN % -1 on i128, and u128 addition overflow are not diagnosed for the 128-bit types under any policy form, although the docs list u128 and i128 and the same operations on 8 to 64 bit types are build errors
contract: C.CA.DIAG.1
class: diagnostics
proposed-severity: S3
configs-observed: [gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.CA.DIAG.1: with the macro defined and optimization on, "A build error is produced when a constant
operand: (a) makes the divisor zero in `/` or `%` on U or S: policies `throw_exception`, `saturate`,
`overflow_tuple`, `strict`; (b) forms `MIN / -1` or `MIN % -1` on S: policies `throw_exception`,
`strict`; ... (d) overflows or underflows `+ - *`: policies `throw_exception`, `strict`". `U` and `S`
include `u128` and `i128` (CONTRACT section 0). "GCC is the reference: it reports every case as a
compile error that names the condition".

Doc lines (doc/modules/ROOT/pages/compile_time_checks.adoc):

- :32 table row "Division, modulo (`u8`-`u128`, `i8`-`i128`) | makes the divisor zero |
  `throw_exception`, `saturate`, `overflow_tuple`, `strict`".
- :36 "Signed division, modulo | forms `INT_MIN / -1` or `INT_MIN % -1` | `throw_exception`, `strict`".
- :44 "Addition, subtraction, multiplication | overflows or underflows | `throw_exception`, `strict`".
- :89 "*GCC* reports every case as a clean compile error that names the condition, and is the
  reference toolset for the diagnostic."
- :92 "*Divide-by-zero and shift-past-width are the most portable.* They rest on direct constant
  comparisons that the optimizer folds on every supported compiler and architecture."
- :85 calls the feature "a best-effort diagnostic layered on top of the existing runtime safety",
  and :92 allows that "a few niche toolchains, for example Cygwin's gcc" miss the add, subtract
  and multiply overflow diagnostic. Neither sentence names a type that is left out.

So each of the following, written with constant operands as in the page's examples (:66-69), must
be a build error: `u128 / 0`, `u128 % 0`, `i128 / 0`, `i128 % 0`, `i128 MIN / -1`, `i128 MIN % -1`,
`u128 MAX + 1`, and the zero-divisor forms of `strict_u128`, `saturating_div` and `overflowing_mod`.

## Observed

`run.sh` builds each operation twice with `-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT`: on the
64-bit type (control) and on the 128-bit type. GCC 16.2 `-O2` (darwin-arm64):

| Operation (constant operands) | `u64` / `i64` | `u128` / `i128` | At runtime the 128-bit form |
|---|---|---|---|
| `U{10} / U{0}` | error: "unsigned division by zero" | builds | throws "Unsigned u128 division by zero" |
| `U{10} % U{0}` | error: "unsigned modulo by zero" | builds | throws "Unsigned u128 modulo by zero" |
| `S{10} / S{0}` | error: "signed division by zero" | builds | throws "Division by zero in i128 division" |
| `S{10} % S{0}` | error: "signed modulo by zero" | builds | throws "Division by zero in i128 modulo" |
| `S{MIN} / S{-1}` | error: "signed division overflow (min / -1)" | builds | throws "Overflow detected in i128 division" |
| `S{MIN} % S{-1}` | error: "signed modulo overflow (min % -1)" | builds | throws "Overflow detected in i128 modulo" |
| `U{MAX} + U{1}` | error: "unsigned addition overflow" | builds | throws "Overflow detected in u128 addition" |
| `strict_U{10} / strict_U{0}` | error | builds | ends the process through `std::exit` |
| `saturating_div(S{10}, S{0})` | error | builds | throws "Division by zero in i128 division" |
| `overflowing_mod(U{10}, U{0})` | error | builds | throws "Unsigned u128 modulo by zero" |

Same result with GCC 14.2 on x86-64 (local container, outside `sn-matrix`) for the first, third,
fourth, fifth and seventh row. Apple Clang 21 `-O2` gives the same result for every row whose
64-bit control it diagnoses (all but the two `MIN` rows, which Clang does not diagnose for `i64`
either; `run.sh` skips a pair whose control is not diagnosed).

At `-O0` no control is diagnosed (the checks are inert), and `run.sh` returns 0.

A wider sweep on GCC 16.2 (480 translation units, one per type and form, kept in the hunter's
scratch directory): 424 are diagnosed and 56 build. Every form of C.CA.DIAG.1 (a) to (d) is
diagnosed for the 8, 16, 32 and 64 bit types (384 of 384). Of the 96 forms of the 128-bit types 40
are diagnosed and 56 build: every zero-divisor form of `u128` and
`i128` (the operators of the throwing, `sat_` and `strict_` types, `/=`, `saturating_div/mod`,
`overflowing_div/mod`, `strict_div/mod`, `div<P>` and `mod<P>` for the four policies), every
`MIN / -1` and `MIN % -1` form of `i128`, and every addition-overflow form of `u128` (`+`, `+=`,
`strict_u128 +`, `strict_add`, `add<throw_exception>`, `add<strict>`). Diagnosed for the 128-bit
types: `u128` subtraction, multiplication and both shifts, `i128` addition, subtraction and
multiplication.

Code: the sites that are missed pass an expression with a 128-bit class-type operand to
`__builtin_constant_p`, either a comparison (`divisor != 0U`,
include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:1749, :1804, :1933, :1988;
`rhs_basis != BasisType{0}` and the `min`/`-1` test,
detail/signed_integer_basis.hpp:2234, :2359, :2524, :2529, :2658) or the operand itself
(`lhs_basis, rhs_basis` at unsigned_integer_basis.hpp:696 and :718; `rhs_basis` at
signed_integer_basis.hpp:2229). The sites that work for 128 bits pass a `bool` computed
beforehand (`!underflowed`, `!overflowed`, `status == no_error`). A standalone probe shows the
difference: with a constant `uint128 d`, `__builtin_constant_p(d != 0U)` is 0 on GCC 16.2, while
`const bool z {d == 0U}; __builtin_constant_p(z)` is 1.

## Reproduce
review/findings/L05-F2-02/run.sh

(`run.sh` defines the macro itself in every config. A pair counts only when its 64-bit control is
diagnosed in that config, so a compiler or optimization level that does not run the check for an
operation is skipped and not reported.)
