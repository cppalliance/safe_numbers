---
id: L02-F2-04
lane: L02
framing: F4
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, valid code that guards a u128 or i128 operation with a quotient test (a <= max / b) is a build error when the constant operands fail the guard, although the operation is never executed and the 64-bit twin builds
contract: C.CA.EXEMPT.1
class: diagnostics
proposed-severity: S3
configs-observed: [gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L05-F2-01, L06-F2-01
---
## Expected (per contract)

C.CA.EXEMPT.1: "No diagnostic for: ... operands that are not compile-time constants; operations
that are not reachable with the constant values (inferred from 'fires only where the operation
would otherwise fail at runtime', :25)."

doc/modules/ROOT/pages/compile_time_checks.adoc:

- :25 "The check fires only where the operation would otherwise fail at runtime (throw or
  terminate)."
- :14 the build stops "When an operand is a compile-time constant that provably violates a
  precondition".
- :88 the feature "never changes program behavior" (C.CA.NOCHANGE.1).
- :96 the caution covers "code that deliberately exercises a runtime error path with constant
  operands". The code below does not reach an error path.

So a function that multiplies only when the documented overflow test says the product fits
(verification.adoc:26-33: `u128` multiplication overflows exactly when `b != 0` and
`a > floor((2^128 - 1) / b)`) must build with the macro defined, whatever its constant operands:

```cpp
template <class T>
[[gnu::always_inline]] inline T mul_or_max(const T a, const T b)
{
    if (b == T {} || a <= std::numeric_limits<T>::max() / b)
    {
        return a * b;
    }
    return std::numeric_limits<T>::max();
}

u128 operation() { return mul_or_max(u128{uint128{1ULL << 40, 0U}}, u128{uint128{1ULL << 40, 0U}}); }
```

At runtime the guard is false, `a * b` is not executed, no exception is thrown and the result is
the maximum.

## Observed

Five functions, each built three ways in the same config: the 128-bit form without the macro
(runs; no exception; returns the value the guard selects), the 64-bit twin with the macro (builds
and runs), the 128-bit form with the macro.

| Case | Guard and operation (constant operands that fail the guard) | GCC 16.2 `-O2`, 128-bit form with the macro |
|---|---|---|
| 1 | `if (b == 0 \|\| a <= max / b) return a * b;` in a template helper, `u128`, `a = b = 2^104` | error: call to `_compile_assert_fail_4` declared with attribute error: unsigned multiplication overflow |
| 2 | `if (v <= max / ten) v = v * ten;`, `u128`, `v = max` | error: unsigned multiplication overflow |
| 3 | `if (a / b >= c) return a - b * c;`, `u128`, `a = 5`, `b = 2`, `c = 3` | error: unsigned subtraction underflow |
| 4 | case 1 on `i128`, `a = 2^126`, `b = 3` | error: signed multiplication overflow |
| 5 | case 1 with a non-template helper | error: unsigned multiplication overflow |

The 64-bit twins (`u64` with `2^40 * 2^40`, `u64` max times ten, `u64` with 5, 2, 3, `i64` with
`2^62 * 3`) build with the macro and return the guarded value.

Apple Clang 21 (clang-O2, clang-ubsan, clang-asan at `-O1`) and Clang 23 (clang-fuzz, `-O1`) with
the macro: case 5 is the same build error ("declared with 'error' attribute: unsigned
multiplication overflow"); cases 1 to 4 build.

GCC 14.2 on x86-64 (`-std=c++20 -O2`, local container `clion/ubuntu-x64/cpp-env:1.2`, outside
`sn-matrix`) with the macro: case 4 is the same build error ("signed multiplication overflow");
cases 1, 2, 3 and 5 and every twin build. Which cases fail follows the compiler's inlining of the
128-bit division.

At `-O0` the checks are inert and everything builds.

Not affected: a guard that needs no division (`if (a >= b) return a - b;`, a comparison with
`max - b` before an `i128` addition) builds for the 128-bit types with the macro defined, on GCC
and on Clang. `if (checked_mul(a, a)) return a * a;` with `a = 2^104` builds on GCC and is the
same build error on Clang ("unsigned multiplication overflow"): `checked_mul` on `u128` is itself
the test `lhs > max / rhs` (detail/unsigned_integer_basis.hpp:1462-1466).

The 128-bit division is the trigger, not a condition of the defect: a `u64` multiplication behind
an out-of-line guard (`[[gnu::noinline]] bool product_fits(u64 a, u64 b)` with the same test,
operands `2^40` and `2^40`) is the same build error in gcc-ca. That form is not in the reproducer.
L05-F2-01 and L06-F2-01 report the check firing on runtime operands; here the operands are
constants and the operation is unreachable.

Code: the assertion fires when the optimizer proves the overflow flag of the operation constant
(`BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(!overflowed, ...)`,
include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:1560, :1245;
detail/signed_integer_basis.hpp:1960), which it does for constant 128-bit operands. Whether the
call survives depends on the optimizer also proving the guard false. The guard's 128-bit `/` is a
call to Boost.Int128 `operator/` that is not inlined in these functions
(the `-O2` code of case 1 without the macro contains `bl boost::int128::operator/(uint128,
uint128)` followed by the compare and the overflow throw), so the guard stays a runtime test
while the multiplication behind it is already known to overflow. For `u64` the division folds
and the branch is removed.

## Reproduce
review/findings/L02-F2-04/run.sh

(`run.sh` passes `-U` / `-D` for the macro itself in every config. A case counts only when the
128-bit form runs cleanly without the macro and the 64-bit twin builds with it.)
