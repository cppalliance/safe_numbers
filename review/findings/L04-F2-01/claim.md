---
id: L04-F2-01
lane: L04
framing: F2
title: Unsigned division and modulo by zero throw a different message in constant evaluation ("Unsigned division by zero") than at runtime ("Unsigned uN division by zero")
contract: C.UINT.TABLE.1
class: diagnostics
proposed-severity: S4
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, clang-O0, clang-O2, clang-ubsan, clang-asan, gcc-ca, simd-array, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.UINT.TABLE.1, rows `/` and `%`, column `throw_exception` (the `saturate` and `overflow_tuple`
columns throw the same exception): `std::domain_error` with the message
"Unsigned uN division by zero" and "Unsigned uN modulo by zero". The message part of the clause is
DERIVED from `div_by_zero_msg` and `mod_by_zero_msg`
(include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:305-357).

doc/modules/ROOT/pages/design.adoc:104-108, on the compile-time diagnostic of a constant-evaluated
error: "In the second line, we have added error paths that will tell you the type and operation
that caused the problem. Here it is overflow with `u8`."

C.UINT.CONSTEXPR.1 and PLAN 2.4: the same operation on the same operands behaves the same in
constant evaluation and at runtime. For an erroring operation that is the same exception type and
the same text.

This is lead D-26 of `review/spec/DISCREPANCIES.md`.

## Observed

For `u8 u16 u32 u64 u128` and the `sat_u*` types, operators `/` and `%` with a zero divisor
(the reproducer runs the five throwing types, `sat_u8 /` and `sat_u32 %`):

- Runtime: `std::domain_error`, `what()` is "Unsigned u8 division by zero" (u16, u32, u64, u128
  alike) and "Unsigned u8 modulo by zero".
- Constant evaluation: the branch taken is
  `throw std::domain_error("Unsigned division by zero");`
  (unsigned_integer_basis.hpp:1878) and `throw std::domain_error("Unsigned modulo by zero");`
  (:2062). The text has no type name and is the same for all five widths.
  - C++20 (GCC 16.2, Apple Clang 21, Clang 23): the compiler diagnostic for
    `constexpr auto r {u8{0} / u8{0}};` shows that `throw` line, so it does not tell the type.
  - C++26 on GCC 16.2 (constexpr exceptions): the exception can be caught inside the constant
    expression, and `e.what()` is "Unsigned division by zero" where the same lambda at runtime gives
    "Unsigned u8 division by zero". The two contexts return different strings to the program.

The exception type is `std::domain_error` in both contexts.

Controls in the reproducer, where both contexts use one text: `i8{0} / i8{0}`
("Division by zero in i8 division"), `i64{0} % i64{0}` ("Division by zero in i64 modulo"),
`u8{0} - u8{1}` ("Underflow detected in u8 subtraction"). With
`BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT` (`gcc-ca`) the two signed controls stop at the
compile-time assertion before the `throw`, so the reproducer skips them there; the unsigned forms
still reach the `throw` line.

Observed with the same method but not part of the reproducer:

- `/=`, `%=`, `div<overflow_policy::throw_exception>` and `mod<overflow_policy::throw_exception>` on
  the same types show the same two texts (GCC, `-std=c++26`).
- Of 404 erroring integer, float, cmath and bounded forms whose exception could be caught in a
  constant expression (GCC, `-std=c++26`), the type never differs, and the text differs only for
  these unsigned forms and for the cmath wrappers (L04-F2-02).
- A user handler receives "Unsigned uN division by zero" in both contexts.

## Reproduce
review/findings/L04-F2-01/run.sh

(`run.sh` builds `repro.cpp` 15 times with `-DSN_CONSTANT_SIDE=<case>`; each build must fail and its
diagnostic is saved. It then builds the runtime side, which prints `VIOLATION` for every case whose
runtime `what()` does not appear in the saved diagnostic. In `gcc-O0`, `gcc-O2` and `gcc-ubsan` it
also builds the TU with `-std=c++26 -DSN_CXX26_SIDE` and compares `what()` inside the program.)
