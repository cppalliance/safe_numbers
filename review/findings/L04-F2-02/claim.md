---
id: L04-F2-02
lane: L04
framing: F2
title: A cmath wrapper that errors in constant evaluation throws "<Category> detected in fN <cmath> function", while the same call at runtime throws "<Category> detected in fN <function name>"
contract: C.CMATH.VALUE.1
class: diagnostics
proposed-severity: S4
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array]
upstream: none
related: L04-F2-01
---
## Expected (per contract)

C.CMATH.VALUE.1, message: "<Category> detected in fN <function>", for example
"Domain error detected in f64 sqrt" (DERIVED from `cmath_error_msg`,
include/boost/safe_numbers/detail/float_basis.hpp:569-573; the docs do not state a text).

C.CMATH.CONSTEXPR.1: "Where a call is usable in constant evaluation, an exceptional result must be a
compile error, and the error outcome must match the runtime call." doc/modules/ROOT/pages/cmath.adoc:74:
the exceptional result "reaches the throwing branch and is reported as a compile-time error, exactly
as for the arithmetic operators". The arithmetic operators of `f32` and `f64` throw the same text in
both contexts (controls in the reproducer).

## Observed

`throw_cmath_overflow`, `throw_cmath_underflow` and `throw_cmath_domain`
(float_basis.hpp:577-646) throw a fixed literal when `std::is_constant_evaluated()` is true and the
composed runtime text otherwise:

| Call | Constant evaluation | Runtime |
|---|---|---|
| `fabs(f64{+inf})` | "Overflow detected in f64 <cmath> function" | "Overflow detected in f64 fabs" |
| `floor(f64{-inf})` | "Underflow detected in f64 <cmath> function" | "Underflow detected in f64 floor" |
| `ceil(f32{NaN})` | "Domain error detected in f32 <cmath> function" | "Domain error detected in f32 ceil" |
| `copysign(f32{+inf}, f32{-1})` | "Underflow detected in f32 <cmath> function" | "Underflow detected in f32 copysign" |

The exception type is the same in both contexts. The text in constant evaluation does not name the
function.

Reach: the constant-evaluation text can be read by a program only where an exception can be caught
inside a constant expression, which is GCC 16 with `-std=c++26` (constexpr exceptions). There the
wrappers `fabs abs floor ceil trunc round copysign` are constant up to the `throw` for a non-finite
argument (22 of the 26 compared calls differ; the 4 that agree are the operator controls). Other
wrappers (`sqrt log nearbyint rint fmax fmin fdim` on the probed arguments) are not folded by GCC for
these arguments and cannot be compared. In C++20 the `throw` only fails the build, and GCC's
diagnostic does not print the literal; Apple Clang 21 does not evaluate the `std::` functions in
constant expressions at all (C.CMATH.CONSTEXPR.1, Q-13), so the reproducer reports the comparison
as not available there and returns 0.

## Reproduce
review/findings/L04-F2-02/run.sh

(`run.sh` adds `-std=c++26` in the GCC configs. The program catches the exception of each call
inside a constant expression and at runtime, with operands through `sn::opaque`, and prints
`VIOLATION` for each call whose two `what()` strings differ.)
