---
id: L03-F4-01
lane: L03
framing: F4
title: Direct static_cast between two different safe integer types does not compile in any direction (widening, narrowing, signed to unsigned, unsigned to signed), so two examples of signed_integers.adoc are rejected
contract: C.CONV.SAFE2SAFE.1
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.CONV.SAFE2SAFE.1 (ANSWERED(Q-17)), applies to `static_cast<T2>(x)` with `x` and `T2` two
different safe integer types (U and S, any widths): "direct explicit conversion between safe
integer types is part of the API."

- (a) "Same signedness, wider target (`static_cast<i32>(i16_value)`, `static_cast<u64>(u8_value)`):
  must compile and preserves the value."
- (b) "Same signedness, narrower target (`static_cast<u8>(u16_value)`): must compile and is checked".
- (c) "Signed to unsigned and unsigned to signed (`static_cast<u32>(i32_value)`,
  `static_cast<i32>(u32_value)`): must compile with `static_cast`".

Oracle of the clause: "TU compiles for (a), (b) and (c)".

C.API.VALID.1 (DOC; ANSWERED(Q-17)): "the two examples of signed_integers.adoc that convert
directly between safe types are valid usage and must compile: `static_cast<i32>(a) + b` with `a` an
`i16` (:175-179), and `static_cast<i32>(static_cast<u32>(s) & u32{0xFF})` with `s` an `i32`
(:160-165)."

The doc text of those examples (doc/modules/ROOT/pages/signed_integers.adoc):

- :157 "Code that genuinely needs bit manipulation should convert the value to the corresponding
  unsigned safe integer type, perform the operation, and convert back.", followed at :163-165 by
  `auto m = static_cast<i32>(static_cast<u32>(s) & u32{0xFF});` with the comment
  "OK: convert, mask, convert back".
- :179 `auto result = static_cast<i32>(a) + b;  // OK: explicit promotion`.

doc/modules/ROOT/pages/unsigned_integers.adoc:333-334 also names safe types as the two ends of a
conversion: "Widening conversions (e.g., `u8` to `u16`) always succeed. Narrowing conversions
(e.g., `u32` to `u16`) perform a runtime bounds check".

## Observed

No conversion from one safe integer type to another exists. The only conversion operators of
`unsigned_integer_basis` and `signed_integer_basis` target builtin types
(`include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:72-75`,
`signed_integer_basis.hpp:72-75`; the template is constrained with
`fundamental_unsigned_integral` / `fundamental_signed_integral`), and the only converting
constructor takes the own `BasisType` (`:63`).

Each of the following is a separate build of `repro.cpp` (`-DSN_FORM=1..8`) and each fails to
compile, in all ten configs:

| form | expression | clause part |
|---|---|---|
| 1 | `static_cast<u64>(u8)` | (a) |
| 2 | `static_cast<i32>(i16)` | (a) |
| 3 | `static_cast<u8>(u16)` | (b) |
| 4 | `static_cast<i8>(i64)` | (b) |
| 5 | `static_cast<u32>(i32)` | (c) |
| 6 | `static_cast<i32>(u32)` | (c) |
| 7 | signed_integers.adoc:175-179 as written | C.API.VALID.1 |
| 8 | signed_integers.adoc:160-165 as written | C.API.VALID.1 |

Diagnostics (form 1):

- GCC 16.2: `error: no matching function for call to
  'boost::safe_numbers::detail::unsigned_integer_basis<long long unsigned int>::unsigned_integer_basis(const boost::safe_numbers::u8&)'`
- Apple Clang 21: `error: no matching conversion for static_cast from 'const u8' (aka 'const
  unsigned_integer_basis<unsigned char>') to 'u64' (aka 'unsigned_integer_basis<unsigned long long>')`

In every form the cast expressions are the only lines with an error.

Control, checked by `run.sh` in every config: the same TU without `SN_FORM` (the conversions
written through the builtin type, `u64 {static_cast<std::uint64_t>(u8_value)}`) builds and returns
the right values.

Only default-policy types are used. The points the clause leaves unsettled (the exception type,
`sat_*` / `strict_*` / handler types, conversion between policy forms of one width, bounded types,
`f32` with `f64`) are not claimed. If a form builds, the reproducer checks that the value is
preserved and that an unrepresentable source value throws some `std::exception`.

## Reproduce

review/findings/L03-F4-01/run.sh
