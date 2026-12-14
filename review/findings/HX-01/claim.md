---
id: HX-01
lane: L06
framing: F1
title: Conversion between bounded types with a narrower target basis truncates the value instead of throwing std::domain_error
contract: C.BOUNDED.CONV.2
class: soundness
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.BOUNDED.CONV.2 (DOC, bounded_uint.adoc:127-136; bounded_int.adoc:52-53): conversion from
`bounded_X<Min, Max>` to `bounded_X<Min2, Max2>` is explicit and "the target constructor validates:
throws `std::domain_error` when the value is outside `[Min2, Max2]`, otherwise the value is preserved."

## Observed

When the target's basis type is narrower than the source's, the value is first converted to the
target basis type, which keeps only the low bits, and the truncated value is then validated.
If the truncated value happens to lie in `[Min2, Max2]`, the conversion returns it with no error:

| source | target | returned |
|---|---|---|
| `bounded_uint<0, 100000>{65580}` (basis `u32`) | `bounded_uint<0, 255>` (basis `u8`) | 44 (= 65580 mod 2^8) |
| `bounded_uint<70000, 4000000000>{1749931580}` | `bounded_uint<0, 65535>` (basis `u16`) | 54844 (= 0xD63C) |
| `bounded_int<-100000, 100000>{65541}` (basis `i32`) | `bounded_int<-100, 100>` (basis `i8`) | 5 |

No exception is thrown. The returned object holds a valid in-range value that differs from the
source value: a silent wrong value.

The narrowing cast happens inside the library's own conversion operator, on a value the user never
converts; it is not the caller's builtin conversion that C.UINT.CTOR.2 (Q-04) excludes.

Code: `include/boost/safe_numbers/bounded_integers.hpp:191-197` (`bounded_uint`) and `:782-790`
(`bounded_int`) build the target from `static_cast<target_basis>(raw)` /
`static_cast<target_underlying>(raw)`.

Found by `review/harness/fuzz/fuzz_conversions.cpp` (standalone driver, gcc-O2), input
`5f e3 52 64 6f 47 68 4d d6 3c 86 7b ae`.

## Reproduce

review/findings/HX-01/run.sh
