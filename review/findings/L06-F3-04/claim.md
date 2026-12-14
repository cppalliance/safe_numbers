---
id: L06-F3-04
lane: L06
framing: F1
title: Conversion from a double-based bounded_float to a float-based bounded_float accepts values outside the target bounds and turns a finite value into an infinity without an error
contract: C.BOUNDED.CONV.2
class: soundness
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: HX-01
---
## Expected (per contract)

C.BOUNDED.CONV.2 (DOC, bounded_float.adoc:75-76 for this family): conversion from
`bounded_X<Min, Max>` to `bounded_X<Min2, Max2>` is explicit and "the target constructor validates:
throws `std::domain_error` when the value is outside `[Min2, Max2]`, otherwise the value is preserved."

`doc/modules/ROOT/pages/bounded_float.adoc:118` (exception table of `bounded_float`): "Narrowing
conversion (e.g., f64 -> f32) overflowing to infinity | `std::overflow_error`". C.BOUNDED.CONV.1
states the same for the conversion to the builtin `float`.

## Observed

`bounded_float<Min, Max>::operator bounded_float<Min2, Max2>()`
(`include/boost/safe_numbers/bounded_floats.hpp:131-138`) first executes
`static_cast<target_underlying>(raw)` and then hands the narrowed value to the target constructor.
When the source basis is `double` and the target basis is `float`, the validation therefore sees
the value after rounding to `float`. The output is byte-identical in all ten configs:

| source | target | source value | returned | exception |
|---|---|---|---|---|
| `bounded_float<0.0, 2.0>` | `bounded_float<0.0f, 1.0f>` | 1.0000000000000002 (0x1.0000000000001p+0), above Max2 | 1.0f | none |
| `bounded_float<0.0, 2.0>` | `bounded_float<0.0f, 1.0f>` | 1.00000001, above Max2 | 1.0f | none |
| `bounded_float<-2.0, 2.0>` | `bounded_float<0.5f, 1.0f>` | 0.49999999999, below Min2 | 0.5f | none |
| `bounded_float<0.0, 1e300>` | `bounded_float<0.0f, +inf>` | 1e200 (finite) | +inf | none |
| `bounded_float<-1e300, 1e300>` | `bounded_float<-inf, 0.0f>` | -1e200 (finite) | -inf | none |

Rows 1 to 3: the source value is outside `[Min2, Max2]`, so `std::domain_error` is due. Rows 4 and
5: a finite value becomes an infinity in the narrowing, the case for which the page documents
`std::overflow_error`.

Controls in the same program, all conforming:

- the same-basis conversion `bounded_float<0.0, 2.0>{1.0000000000000002}` to `bounded_float<0.0, 1.0>`
  throws `std::domain_error`;
- `static_cast<float>(bounded_float<0.0, 1e300>{1e200})` throws `std::overflow_error`
  ("bounded_float narrowing conversion overflow");
- 0.75 converts to `bounded_float<0.0f, 1.0f>` unchanged.

The returned objects are inside their own declared domains (an infinite bound admits the
infinity), so C.BOUNDED.INVARIANT.1 is not the clause violated here.

Not claimed: an in-range source value that `float` cannot represent exactly (for example 0.1) is
returned rounded to `float`.

HX-01 reports the same order of operations (narrow first, validate second) in `bounded_uint` and
`bounded_int` (`bounded_integers.hpp:191-197`, `:782-790`). This is the `bounded_float` operator, in
another header.

## Reproduce

review/findings/L06-F3-04/run.sh
