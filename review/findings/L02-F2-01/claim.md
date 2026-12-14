---
id: L02-F2-01
lane: L02
framing: F4
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, a constant zero divisor on u128 and i128, MIN / -1 and MIN % -1 on i128, a constant addition overflow on u128 and div_ceil(u128, 0) are not diagnosed, although the docs list u8-u128 and i8-i128 and the same constants on u64 and i64 are build errors
contract: C.CA.DIAG.1
class: diagnostics
proposed-severity: S3
configs-observed: [gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L05-F2-02
---
## Expected (per contract)

C.CA.DIAG.1 (DOC): with `BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT` and optimization, "A build
error is produced when a constant operand: (a) makes the divisor zero in `/` or `%` on U or S:
policies `throw_exception`, `saturate`, `overflow_tuple`, `strict`; (b) forms `MIN / -1` or
`MIN % -1` on S: policies `throw_exception`, `strict`; ... (d) overflows or underflows `+ - *`:
policies `throw_exception`, `strict`; (e) makes the divisor zero in `div_ceil` or
`next_multiple_of`. GCC is the reference: it reports every case as a compile error that names the
condition". `U` and `S` include `u128` and `i128` (CONTRACT.md section 0).

doc/modules/ROOT/pages/compile_time_checks.adoc:

- :32 the table row "Division, modulo (`u8`-`u128`, `i8`-`i128`) | makes the divisor zero |
  `throw_exception`, `saturate`, `overflow_tuple`, `strict`".
- :36-46 the rows for signed `INT_MIN / -1`, for addition, subtraction and multiplication, and for
  `div_ceil` and `next_multiple_of`, with no width restriction.
- :89 "*GCC* reports every case as a clean compile error that names the condition, and is the
  reference toolset for the diagnostic."

So each of these functions, built with GCC at `-O2` with the macro defined, must be a build error:

```cpp
auto f() { return u128{uint128{10U}} / u128{uint128{0U}}; }      // "unsigned division by zero"
auto f() { return i128{int128{10}} % i128{int128{0}}; }          // "signed modulo by zero"
auto f() { return i128{numeric_limits<int128>::min()} / i128{int128{-1}}; } // "signed division overflow (min / -1)"
auto f() { return u128{numeric_limits<uint128>::max()} + u128{uint128{1U}}; } // "unsigned addition overflow"
```

## Observed

Each form below was built as the only operation of a `[[gnu::noinline]]` function with constant
operands, with `-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT`. "twin" is the same expression on the
64-bit type.

GCC 16.2, `-O2` (gcc-O2 with the macro, gcc-ca, gcc-ubsan, simd-array):

| Case | 128-bit expression | 64-bit twin | 128-bit form |
|---|---|---|---|
| 1 | `u128 / 0` | error "unsigned division by zero" | builds; at runtime throws "Unsigned u128 division by zero" |
| 2 | `u128 % 0` | error "unsigned modulo by zero" | builds; throws "Unsigned u128 modulo by zero" |
| 3 | `i128 / 0` | error "signed division by zero" | builds; throws "Division by zero in i128 division" |
| 4 | `i128 % 0` | error "signed modulo by zero" | builds; throws "Division by zero in i128 modulo" |
| 5 | `i128 MIN / -1` | error "signed division overflow (min / -1)" | builds; throws "Overflow detected in i128 division" |
| 6 | `i128 MIN % -1` | error "signed modulo overflow (min % -1)" | builds; throws "Overflow detected in i128 modulo" |
| 7 | `u128 MAX + 1` | error "unsigned addition overflow" | builds; throws "Overflow detected in u128 addition" |
| 8 | `sat_u128 / 0` | error "unsigned division by zero" | builds; throws "Unsigned u128 division by zero" |
| 9 | `overflowing_div(u128, 0)` | error "unsigned division by zero" | builds; throws "Unsigned u128 division by zero" |
| 10 | `strict_u128 / 0` | error "unsigned division by zero" | builds |
| 11 | `strict_u128 MAX + 1` | error "unsigned addition overflow" | builds |
| 12 | `div_ceil(u128, 0)` | error "div_ceil divisor is zero" | builds |

Apple Clang 21 and Clang 23 with the macro: the same split for every case whose 64-bit twin the
compiler diagnoses in that config. The reproducer skips the others: cases 5 and 6 in clang-O2 and
clang-asan (10 of 12 compared), cases 5, 6 and 12 in clang-fuzz (9 of 12), cases 3 to 6 and 12 in
clang-ubsan (7 of 12). Every compared case is a violation.

At `-O0` (gcc-O0, clang-O0) the checks are inert for every width (C.CA.SCOPE.1): nothing to compare.

Not affected: with constant operands `u128 - u128` underflow, `u128 * u128` overflow, `u128 <<` and
`>>` past the width, and `i128 + - *` overflow are build errors on GCC like their 64-bit twins
(on Clang the forms tried, `u128 -`, `u128 *`, `u128 <<`, `i128 +` and `i128 *`, are build errors
too). The forms that C.CA.EXEMPT.1 exempts build for the 128-bit types.

Code: the sites that are not diagnosed guard the assertion with `__builtin_constant_p` applied to
a 128-bit class object or to a call of a Boost.Int128 comparison operator:
`BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(divisor != 0U, ...)`
(include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:1749, :1804, :1933, :1988),
`(rhs_basis != BasisType{0}, ..., rhs_basis)` and the `min / -1` conditions
(detail/signed_integer_basis.hpp:2229, :2234, :2359, :2524, :2529, :2658),
`(!overflowed, "unsigned addition overflow", lhs_basis, rhs_basis)`
(detail/unsigned_integer_basis.hpp:696, :718) and integer_utilities.hpp:180. The sites that are
diagnosed pass a plain `bool` with no operand list (`!underflowed`, `!overflowed`,
`status == signed_overflow_status::no_error`).

L05-F2-02, filed later in the same wave, reports the same root cause for the operators; this
claim adds `div_ceil` and the `strict` addition.

## Reproduce
review/findings/L02-F2-01/run.sh

(`run.sh` defines the macro itself in every config. For each case it first builds the 64-bit
twin, which must fail on `_compile_assert_fail`; then the 128-bit form, which is the violation
when it builds. A case whose twin builds in the config is skipped.)
