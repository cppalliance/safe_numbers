---
id: L10-F4-01
lane: L10
framing: F4
title: bounded_int accepts floating-point bounds (float, double, long double), although the docs limit the bounds to signed integer types; bounded_int<0.5, 1.5> then accepts 0, a value below its Min
contract: C.BOUNDED.BOUNDTYPES.1
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L03-F4-02, L06-F3-02
---
## Expected (per contract)

C.BOUNDED.BOUNDTYPES.1 (ANSWERED(Q-15), the part marked DOC): "the bounds of `bounded_int` are 'of any
signed integer type' (bounded_int.adoc:14). A floating-point bound for `bounded_int` is therefore
outside the documented bound types, and accepting one (`bounded_int<-1.0, 1.0>` compiles today, D-12)
admits what the docs exclude."

doc/modules/ROOT/pages/bounded_int.adoc:14: "The bounds `Min` and `Max` are non-type template
parameters of any signed integer type (including the library's `i8`, `i16`, etc.)."

C.BOUNDED.INVARIANT.1: "The stored value lies in `[Min, Max]`".

Oracle of the clause: a TU that declares a `bounded_int` with a floating-point bound fails to
compile, as `bounded_int<false, true>` and `bounded_uint<0.0, 1.0>` do.

## Observed

Each row is a separate build of `repro.cpp` (`-DSN_FORM=n`). Every one of them compiles and runs,
in all ten configs.

| form | declaration | printed at run time |
|---|---|---|
| 1 | `bounded_int<-1.0, 1.0>` | compiles, `basis_type` is `i8`, holds 0 |
| 2 | `bounded_int<-1.0F, 1.0F>` | compiles, holds 0 |
| 3 | `bounded_int<-1.0L, 1.0L>` | compiles, holds 0 |
| 4 | `bounded_int<0.5, 1.5>` | accepts 0, which is below `Min` = 0.5; `numeric_limits::min()` is 0 and `max()` is 1 |
| 5 | `bounded_int<0.2, 0.8>` | holds 0, although no integer lies in `[0.2, 0.8]` |
| 6 | `bounded_int<-1, 1.5>` | compiles (one `int` bound, one `double` bound), holds 1 |

In forms 4 and 5 the constructor converts each bound to the underlying integer type
(`bounded_integers.hpp:725-726`, `static_cast<underlying_type>(detail::signed_raw_value(Min))`), so
the checked domain is `[trunc(Min), trunc(Max)]` and not the declared `[Min, Max]`: the object
holds a value that is outside the bounds written in its type.

Controls, checked by `run.sh` in every config:

- form 0, `bounded_int<-1, 1>`, builds and returns 0;
- form 100, `bounded_int<false, true>`, is rejected with a constraint error;
- form 101, `bounded_uint<0.0, 1.0>`, is rejected with a constraint error (the unsigned twin
  already rejects floating-point bounds).

Cause, for orientation only: `valid_signed_bound` (`detail/type_traits.hpp:302`) uses
`is_fundamental_signed_integral_v`, which is `std::is_signed_v<T>` (`:29`), and `std::is_signed_v` is
true for `float`, `double` and `long double`. The same trait line admits the floating conversion
targets of L03-F4-02.

Not part of this claim: character types as bounds (`bounded_int<'a', 'z'>` compiles), which the
clause marks "not settled".

## Reproduce
review/findings/L10-F4-01/run.sh
