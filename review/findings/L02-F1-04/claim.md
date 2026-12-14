---
id: L02-F1-04
lane: L02
framing: F1
title: Brace construction of u128 and i128 from a negative or fractional constant compiles and stores another value (u128{-1} is 2^128 - 1, u128{3.9} is 3), while the same forms of u8 to u64 are ill-formed
contract: SPEC-GAP
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

No clause states the behavior for the 128-bit types. The closest text:

- C.UINT.CTOR.2 (ANSWERED, Q-04), which allows construction from a builtin that is not the basis
  type on this ground: "Unchanged: ... brace construction from an out-of-range constant is ill-formed
  by the language narrowing rule". OPEN_QUESTIONS.md Q-04 records the same observation: "the brace
  forms with out-of-range constants are rejected by the language". The clause applies to "U and S,
  all policy forms", which includes `u128` and `i128`.
- doc/modules/ROOT/pages/unsigned_integers.adoc:311: "Construction from the underlying type is
  explicit to prevent accidental conversions."
- doc/modules/ROOT/pages/design.adoc:36-37: "The library prohibits implicit conversions entirely,
  both widening and narrowing."
- C.UINT.TYPES.1: "A value of a safe type is always exactly its numeric value."

By these, `u128 {-1}`, `u128 {3.9}`, `u128 {1e40}` and `i128 {1e40}` are expected to be ill-formed, as
`u64 {-1}` and `u32 {3.9}` are.

## Observed

GCC 16.2, Apple Clang 21 and Clang 23, `-std=c++20` (the UBSan and ASan configs report nothing):

| Expression | Result |
|---|---|
| `u64 {-1}` | ill-formed: narrowing conversion of '-1' from 'int' to 'unsigned long long' |
| `u32 {3.9}` | ill-formed: narrowing conversion from 'double' to 'unsigned int' |
| `u128 {-1}` | compiles; holds `0xffffffffffffffff_ffffffffffffffff` (2^128 - 1) |
| `u128 {3.9}` | compiles; holds 3 |
| `u128 {1e40}` | compiles; holds 2^128 - 1 (10^40 is above the maximum) |
| `i128 {1e40}` | compiles; holds 2^127 - 1 |

No diagnostic and no exception in any of the four 128-bit cases. Also seen in a probe (not in the
reproducer): `u128 {-1LL}` holds 2^128 - 1 and `u128 {-1.0}` holds 0.

The finding rests on the first two 128-bit rows (`u128 {-1}`, `u128 {3.9}`). The two `1e40` rows show
the same acceptance for a floating constant above the maximum. All four expressions, and
`u128 {-1.0}`, are also accepted as initializers of a `constexpr` variable by both compilers, so the
conversions involve no core-language undefined behavior: the values are what Boost.Int128 defines.
C.UINT.CTOR.2 says that what the conversion of an out-of-range floating argument does "is not a
library finding"; the claim here is only that the brace form is accepted at all.

The basis type of the 128-bit types is the class `boost::int128::uint128` / `int128`, whose
converting constructors from every builtin integer and floating type are implicit. The constructor
`explicit constexpr unsigned_integer_basis(BasisType val)`
(include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:63; signed_integer_basis.hpp:63)
therefore accepts any arithmetic argument through a user-defined conversion, to which the language
narrowing rule does not apply. For the 8 to 64 bit types the same rule is what rejects these
constants.

Not claimed: the parenthesized forms (`u128(-1)`), which C.UINT.CTOR.2 allows for every width, and
the value Boost.Int128 gives for an out-of-range floating argument.

## Reproduce
review/findings/L02-F1-04/run.sh
