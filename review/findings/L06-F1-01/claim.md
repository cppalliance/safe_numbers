---
id: L06-F1-01
lane: L06
framing: F4
title: bounded_uint and bounded_int reject the library's safe integer types as bounds, although the docs and the contract say they are valid bounds
contract: C.BOUNDED.BOUNDTYPES.1
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.BOUNDED.BOUNDTYPES.1 (ANSWERED, Q-15, "both a and b should work"), part (b): the library's own safe
integer types are valid bounds. "Such a declaration must compile and has the domain `[Min, Max]` given by
the values of the bounds. Rejecting it is an API finding (rejects valid code)."

The docs state it in three places:

- `doc/modules/ROOT/pages/bounded_uint.adoc:28`: "The template parameters `Min` and `Max` can be any
  non-`bool` unsigned type, including the library's own safe unsigned types (`u8`, `u16`, etc.) or built-in
  unsigned types".
- `doc/modules/ROOT/pages/bounded_int.adoc:14`: "non-type template parameters of any signed integer type
  (including the library's `i8`, `i16`, etc.)".
- `doc/modules/ROOT/pages/random.adoc:113`, a code example: `using percent = bounded_uint<u8{0}, u8{100}>;`.

## Observed

Both declarations are compile errors on every available compiler:

| declaration | GCC 16.2 | Apple Clang 21, Clang 23 |
|---|---|---|
| `bounded_uint<u8{0}, u8{100}>` | "`unsigned_integer_basis<unsigned char>` is not a valid type for a template non-type parameter because it is not structural" | "type `u8` ... of non-type template parameter is not a structural type" |
| `bounded_int<i8{-40}, i8{85}>` | the same for `signed_integer_basis<signed char>` | the same for `i8` |

The same declarations with builtin bounds (`std::uint8_t{0}, std::uint8_t{100}` and
`std::int8_t{-40}, std::int8_t{85}`) compile and work (`repro.cpp` built with `-DSN_L06_F1_01_CONTROL`).

The safe integer types have a private data member (`include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:55-57`,
`detail/signed_integer_basis.hpp`), so they are not structural types and cannot be non-type template
arguments. The traits that the bounded templates use for such bounds (`valid_bound`, `valid_signed_bound`,
`raw_value`, `signed_raw_value` in `include/boost/safe_numbers/detail/type_traits.hpp:281-316`) accept the
safe types, but no declaration can reach them.

This is the lead D-11 of `review/spec/DISCREPANCIES.md`.

Not claimed: `sat_*`, `strict_*` or handler types as bounds, a safe-type bound mixed with a builtin bound,
and whether `bounded_uint<u8{0}, u8{100}>` and `bounded_uint<0U, 100U>` are the same type (the clause lists
these as not settled).

## Reproduce

review/findings/L06-F1-01/run.sh

`repro.cpp` holds the two documented declarations and, for the day they compile, checks `basis_type`, the
accepted and rejected values at both bounds and `numeric_limits`. `run.sh` first builds and runs the same TU
with `-DSN_L06_F1_01_CONTROL` (builtin bounds; exit 2 if that fails), then builds it as documented: a build
failure whose diagnostic names a non-structural type is the violation (exit 1); any other build failure is
exit 2.
