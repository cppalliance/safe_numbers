---
id: L09-F1-01
lane: L09
framing: F4
title: div_ceil and next_multiple_of do not compile for any signed safe type (i8 to i128, sat_, handler types, bounded_int), although they are declared for every integer safe type and the signed forms are part of the contract
contract: C.UTIL.DIVCEIL.1
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.UTIL.DIVCEIL.1 (ANSWERED(Q-11)), "Applies to: every integer safe type (`integral_library_type`
...)": "(d) both functions must compile for signed types and return the documented result
(`div_ceil(i32{7}, i32{2}) == i32{4}`). Rejecting signed operands is an API finding."

doc/modules/ROOT/pages/integer_utilities.adoc:300 and :330 declare both functions as
`template <integral_library_type T>`, a constraint that signed safe types and `bounded_int` satisfy.

So a translation unit that calls `div_ceil(a, b)` or `next_multiple_of(a, b)` with two operands of
the same signed safe type must compile, and for the non-negative operands used here it must return
`div_ceil(7, 2) == 4`, `div_ceil(6, 2) == 3`, `div_ceil(0, 5) == 0`, `next_multiple_of(7, 2) == 8`,
`next_multiple_of(8, 2) == 8`, `next_multiple_of(0, 2) == 0`.

## Observed

The translation unit is rejected for every signed type tried. Same result in all ten configs
(GCC 16.2, Apple Clang 21, Clang 23):

| Type | Result | Diagnostic |
|---|---|---|
| `u32` (control) | builds, all six values correct | |
| `i8`, `i16`, `i32`, `i64`, `i128` | does not compile | `detail/signed_integer_basis.hpp:132: static assertion failed: Bitwise XOR is deliberately disabled for signed safe integers (see Ada)` |
| `sat_i32` | does not compile | the same |
| `basic_i32<H>` (user handler `H`) | does not compile | the same |
| `bounded_int<-100, 100>` | does not compile | `bounded_integers.hpp:1424 (GCC), :1435 (Clang): static assertion failed: Can not perform xor between bounded_int types as the results would be non-sensical` |

Both functions fail for each type: `next_multiple_of` is `div_ceil(a, b) * b`
(include/boost/safe_numbers/integer_utilities.hpp:200).

Code: the signed branch of `div_ceil` (include/boost/safe_numbers/integer_utilities.hpp:189)
evaluates `(r ^ b) > static_cast<T>(0)` on two values of the safe type `T`. `operator^` of the signed
safe types and of `bounded_int` is a `static_assert(false)` (C.API.SIGNEDBIT.1), so the branch that
`if constexpr (std::numeric_limits<T>::is_signed)` selects for a signed `T` can never be
instantiated.

The claim is about the rejection only. It makes no statement about `next_multiple_of` with a
negative `b` (not settled in the clause) or about results that cannot be returned (L05-F2-05).

## Reproduce
review/findings/L09-F1-01/run.sh

(`run.sh` first builds and runs `repro.cpp` as the control on `u32`, which must pass. It then
builds the same checks once per signed type with `-DSN_CALL=1..8`. A build that fails on one of
the two static assertions quoted above prints a `VIOLATION` line; any other build failure exits 2.)
