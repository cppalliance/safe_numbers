---
id: L03-F4-05
lane: L03
framing: F1
title: On Clang the conversion operators accept a _BitInt target and skip the range test when it has the size of the basis type, so static_cast<unsigned _BitInt(7)>(u8{200}) returns 72 with no error
contract: SPEC-GAP
class: soundness
proposed-severity: S2
configs-observed: [clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L03-F4-02
---
## Expected (per contract)

No clause names `_BitInt` targets, hence SPEC-GAP. `_BitInt(N)` is a Clang extension in C++ (Clang
warns "'_BitInt' in C++ is a Clang extension" only under `-Wpedantic`); GCC 16 does not have it in
C++. The closest clauses and doc lines:

- C.CONV.UINT.1 (DOC), for the listed builtin targets ("other standard unsigned integer types are
  accepted too: DERIVED"): "Narrower: when the value exceeds `B`'s maximum, throws
  `std::domain_error`; otherwise preserves the value."
- C.CONV.SINT.1 (DOC): "Narrower: throws `std::domain_error` when the value is above `B`'s maximum or
  below `B`'s minimum; otherwise preserves the value."
- doc/modules/ROOT/pages/unsigned_integers.adoc:332-334: "Conversion to other unsigned integral
  types is explicit. [...] Narrowing conversions (e.g., `u32` to `u16`) perform a runtime bounds
  check: if the value exceeds the maximum representable value of the target type,
  `std::domain_error` is thrown." The same sentence for `bounded_uint` is at bounded_uint.adoc:121.
- PLAN 2.1 core rule: the exact result when it is representable in the result type, otherwise the
  error; "Any third outcome is a bug."

So a conversion to a target type whose maximum is below the value must throw, or the target type
must be rejected at compile time. It must not return another value.

## Observed

The conversion operator templates are constrained by `std::is_unsigned_v` / `std::is_signed_v`
(`include/boost/safe_numbers/detail/type_traits.hpp:26`, `:29`), which are true for `_BitInt` types
with Apple Clang 21 and Clang 23, and they test the range only under
`if constexpr (sizeof(OtherBasis) < sizeof(BasisType))`
(`detail/unsigned_integer_basis.hpp:507`, `detail/signed_integer_basis.hpp:421`,
`bounded_integers.hpp:166`, `:756`). `sizeof(unsigned _BitInt(7))` is 1 and
`sizeof(unsigned _BitInt(17))` is 4, so the test is skipped and the builtin conversion truncates.

Output of the reproducer, identical in clang-O0, clang-O2, clang-ubsan, clang-asan and clang-fuzz:

```
VIOLATION: static_cast<unsigned _BitInt(7)>(u8 {200}): source value 200, maximum of the target 127, returned 72 and no exception
VIOLATION: static_cast<unsigned _BitInt(17)>(u32 {200000}): source value 200000, maximum of the target 131071, returned 68928 and no exception
VIOLATION: static_cast<_BitInt(7)>(i8 {100}): source value 100, maximum of the target 63, returned -28 and no exception
VIOLATION: static_cast<unsigned _BitInt(7)>(bounded_uint<0U, 255U> {200}): source value 200, maximum of the target 127, returned 72 and no exception
```

Checked in the same run and correct: `static_cast<unsigned _BitInt(7)>(u8 {100})` returns 100; the
control `static_cast<std::uint8_t>(u32 {300})` throws and `static_cast<std::uint8_t>(u32 {200})`
returns 200.

The same holds in constant evaluation (Apple Clang 21 and Clang 23, not part of the reproducer):
`static_assert(static_cast<unsigned _BitInt(7)>(u8 {200}) == 72);` and
`static_assert(static_cast<_BitInt(7)>(i8 {100}) == -28);` compile.

GCC configs (gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array): `_BitInt` does not exist in C++ there,
so there is no such conversion; `run.sh` returns 0.

Relation to L03-F4-02: the same two traits admit `bool` and the character types. This finding is
the value that comes out when the admitted target has fewer value bits than its size; the
`sizeof` gate is a second cause, separate from the traits.

Proposed severity: by PLAN 3 a silent wrong value is S1; S2 is proposed because the target is an
extension type on one compiler.

## Reproduce

review/findings/L03-F4-05/run.sh
