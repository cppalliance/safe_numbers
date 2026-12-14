---
id: L02-F1-03
lane: L02
framing: F4
title: bitswap does not compile for any signed safe type (i8 to i128), although it is declared for every non-bounded integer type
contract: C.BIT.SWAP.1
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.BIT.SWAP.1 (Status DOC): `bitswap` applies to the "non-bounded integer safe types" and "reverses
all `N` bits of the value's representation"; the signed types are admitted by the documented
constraint. The synopsis in doc/modules/ROOT/pages/bit.adoc:172-176 is
`template <non_bounded_integral_library_type Int> constexpr auto bitswap(Int x) noexcept -> Int;`,
and the only exclusion the page states is `bounded_uint` (:182). `i8`, `i16`, `i32`, `i64` and
`i128` satisfy `non_bounded_integral_library_type`, and `byteswap`, declared with the same
constraint, compiles for `i8` to `i64`.
The clause marks the signed types as DERIVED from that constraint; the DOC anchor of this claim is
the constraint as printed in the synopsis (bit.adoc:174), which the page does not narrow to unsigned
types.

So `bitswap(i32{0x12345678})` must compile and return `i32{0x1E6A2C48}`, and `bitswap(iN{1})` must
return the minimum of the type.

## Observed

`bitswap(x)` is a compile error for `x` of type `i8`, `i16`, `i32`, `i64` and `i128`, on GCC 16.2,
Apple Clang 21 and Clang 23:

```
include/boost/safe_numbers/bit.hpp:424: error: no matching function for call to
  'bitswap_impl(signed char)'            (int / long long int / boost::int128::int128 likewise)
```

`bitswap` (bit.hpp:420-425) is constrained with `non_bounded_integral_library_type` and passes the
signed underlying value to `detail::bitswap_impl`, which is constrained with
`fundamental_unsigned_integral` (bit.hpp:389-390).

The control part of the same TU builds and passes: `bitswap` on `u8`, `u32`, `u64`, `u128` and
`byteswap` on `i32`.

This is not specific to the 128-bit types; it was found while sweeping the 128-bit bit functions
(lane L02) and belongs to lane L09 by subject.

## Reproduce
review/findings/L02-F1-03/run.sh
