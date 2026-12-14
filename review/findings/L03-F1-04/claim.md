---
id: L03-F1-04
lane: L03
framing: F1
title: bounded_float is constructible from double, long double, integer and bool arguments that are not its basis type, so an argument outside [Min, Max] is rounded in the call and accepted without an error
contract: SPEC-GAP
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L03-F1-05
---
## Expected (per contract)

No clause states which argument types the `bounded_float` constructors accept. The closest lines:

- C.API.FLOATCTOR.1 (DOC, floats.adoc:120-121; design.adoc:184), which applies to the float policy
  forms: "Construction from any type other than the exact underlying type is a compile-time error.
  This deleted catch-all eliminates both narrowing (for example `double` into `f32`) and silent
  widening (for example `float` into `f64`), as well as construction from integers or `bool`."
- bounded_float.adoc:102: "the design rule is that `bounded_float` exposes only what `floats.hpp`
  already supports."
- C.BOUNDED.CTOR.1 (DOC; ANSWERED(Q-04)): construction "throws `std::domain_error` when the value is
  below `Min` or above `Max`." The Q-04 answer, which lets the language convert an argument of
  another builtin type first and checks the converted value, is given "for `bounded_uint` and
  `bounded_int`" only.
- C.UINT.CTOR.2 (ANSWERED(Q-04)), last paragraph: "Unchanged: [...] the float types reject every
  argument that is not the exact basis type (C.API.FLOATCTOR.1)."

Read together: a `bounded_float` argument that is not the basis type should be rejected at compile
time as `f32` and `f64` reject it, or, if it is accepted, an argument whose value is outside
`[Min, Max]` should throw `std::domain_error`.

## Observed

`bounded_float` has the constructors `bounded_float(basis_type)` and
`bounded_float(underlying_type)` (`include/boost/safe_numbers/bounded_floats.hpp:57`, `:96`) and no
deleted catch-all. The second takes `float` or `double` by value, so the language converts any
arithmetic argument in the call, and the range check sees the converted value.

Same output in all ten configs:

| construction | value of the argument | result | exception |
|---|---|---|---|
| `bounded_float<0.0f, 1.0f>(double 1.0000000001)` | above Max | holds 1.0f | none |
| `bounded_float<0.0f, 1.0f>(double -1e-50)` | below Min | holds -0.0f | none |
| `bounded_float<0.0f, 16777216.0f>(int 16777217)` | above Max (2^24 + 1) | holds 16777216.0f | none |
| `bounded_float<0.0, 9007199254740992.0>(long long 9007199254740993)` | above Max (2^53 + 1) | holds 9007199254740992.0 | none |

Controls in the same program, all conforming:

- `std::is_constructible_v<f32, double>`, `<f64, float>` and `<f32, int>` are false;
- `bounded_float<0.0, 1.0>(double 1.0000000001)` throws `std::domain_error` (basis type argument);
- `bounded_float<0.0f, 1.0f>(1.5f)` throws `std::domain_error`; `(0.75f)` holds 0.75f.

Further observations, not rows of the reproducer:

- The brace form `bounded_float<0.0f, 1.0f>{1.0000000001}` compiles too and holds 1.0f (a constant
  inside the range of `float` is not a narrowing conversion for the language).
- `bounded_float<0.0f, 1.0f>(1)`, `(true)` and `(1.00000001L)` compile and hold 1.0f.
- `std::is_constructible_v` is true for `bounded_float<0.0f, 1.0f>` from `double`, `long double`,
  `int` and `bool`, and for `bounded_float<0.0, 1.0>` from `float`, `long double`, `int` and `bool`.
  It is false from the other safe float type (`f64` into a `float` based type and the reverse).
- GCC and Clang warn about these calls only under `-Wconversion` / `-Wfloat-conversion` /
  `-Wimplicit-float-conversion`; not by default and not under `-Wall -Wextra`.

The stored objects are inside their declared domains, so C.BOUNDED.INVARIANT.1 is not the clause
at issue. The argument values are outside the domain and are accepted.

Not the same as L06-F3-04: that finding is the conversion operator between two `bounded_float`
types, which narrows inside the library. Here the narrowing happens in the constructor call,
because the constructor overload set admits the argument.

## Reproduce

review/findings/L03-F1-04/run.sh
