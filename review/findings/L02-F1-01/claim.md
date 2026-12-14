---
id: L02-F1-01
lane: L02
framing: F4
title: byteswap, to_be, from_be, to_be_bytes and from_be_bytes do not compile for i128, although they are declared for every non-bounded integer type and compile for i8 to i64 and for u128
contract: C.BIT.SWAP.1
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.BIT.SWAP.1 (Status DOC): `byteswap` applies to the "non-bounded integer safe types" and "reverses
the bytes"; the signed types are admitted by the documented constraint. The synopsis in
doc/modules/ROOT/pages/bit.adoc:159-163 is
`template <non_bounded_integral_library_type Int> constexpr auto byteswap(Int x) noexcept -> Int;`,
and the only exclusion the page states is `bounded_uint` (:168). `i128` satisfies
`non_bounded_integral_library_type`.
The clause marks the signed types as DERIVED from that constraint; the DOC anchor of this claim is
the constraint as printed in the synopsis (bit.adoc:161), which the page does not narrow to unsigned
types.

C.CONV.BYTES.1, C.CONV.BYTES.2, C.CONV.BYTES.3: `to_be`, `from_be`, `to_be_bytes` and
`from_be_bytes<T>` are declared with the same constraint
(doc/modules/ROOT/pages/byte_conversions.adoc:31, :57, :130, :153; the signed types are the DERIVED
part of those clauses, test/test_signed_to_from_be.cpp covers `i8` to `i64`).

So `byteswap(i128{x})`, `to_be(i128{x})`, `from_be(i128{x})`, `to_be_bytes(i128{x})` and
`from_be_bytes<i128>(bytes)` must compile and return the byte-reversed value (on this little-endian
target), as they do for `i64` and for `u128`.

## Observed

Each of the six calls is a compile error on GCC 16.2 and Apple Clang 21 (and Clang 23):

```
boost/core/bit.hpp:927: error: static assertion failed:
  sizeof(T) == sizeof(boost::uint8_t) || sizeof(T) == sizeof(boost::uint16_t) ||
  sizeof(T) == sizeof(boost::uint32_t) || sizeof(T) == sizeof(boost::uint64_t)
```

- `byteswap(i128)`
- `to_be(i128)`, `from_be(i128)`
- `to_be_bytes(i128)`
- `from_be_bytes<i128>` with a fixed extent and with a dynamic extent

The control part of the same TU builds and passes: `byteswap`, `to_be`, `from_be`, `to_be_bytes` on
`i64`; `byteswap`, `to_be`, `to_be_bytes` on `u128`; and `to_le`, `from_le`, `to_le_bytes`,
`to_ne_bytes` on `i128` (the forms that do not swap on a little-endian target).

`include/boost/safe_numbers/bit.hpp:343-344` calls `byteswap(static_cast<underlying_type>(x))` after
`using boost::core::byteswap;`. For `boost::int128::uint128` argument-dependent lookup finds
`boost::int128::byteswap`; there is no overload for `boost::int128::int128`, so the Boost.Core
template is chosen and its size assertion fails. The library's own tests skip the case:
test/test_signed_to_from_be.cpp:264 and :283, "i128 skipped: boost::core::byteswap does not support
int128".

On a big-endian target the failing set would be `to_le`, `from_le`, `to_le_bytes` and
`from_le_bytes` instead (not run: no big-endian config on this host).

## Reproduce
review/findings/L02-F1-01/run.sh
