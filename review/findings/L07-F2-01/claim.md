---
id: L07-F2-01
lane: L07
framing: F2
title: isinf, isfinite and isnormal raise FE_INVALID (the IEEE invalid-operation exception) for a quiet or signaling NaN argument where std::isinf, std::isfinite and std::isnormal raise nothing for the same value
contract: SPEC-GAP
class: completeness
proposed-severity: S4
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

No clause and no doc page says anything about the floating-point status flags of the predicates, so
this is filed as `SPEC-GAP`. The closest statements are:

- C.CMATH.CLASSIFY.1: "Never throw; `noexcept` and `constexpr`. Each returns what the `std::` function
  returns for the underlying value, for every bit pattern". Its oracle is "`std::` predicates on every
  class of value including subnormals and signaling NaNs". The clause speaks of the returned value
  only.
- doc/modules/ROOT/pages/cmath.adoc:29: the classification predicates "inspect a value, never throw,
  and are the escape hatch for reasoning about infinities and NaNs". cmath.adoc:239-240 repeats this
  ("never throw ... without triggering an exception"); in context that sentence is about C++
  exceptions.
- The same page mentions status flags in two other places: `nearbyint` "without raising `FE_INEXACT`"
  (:170), and the integer-returning functions reject a non-finite input because the standard function
  "raises `FE_INVALID`" (:315).

The comparison made here is with the `std::` predicate, which is the oracle of C.CMATH.CLASSIFY.1: with
the host compilers, `std::isinf`, `std::isfinite` and `std::isnormal` leave `FE_INVALID` clear for a
quiet NaN. Expected by that comparison: `isinf(x)`, `isfinite(x)` and `isnormal(x)` on `f32`, `f64`,
`sat_f32` and `sat_f64` return the `std::` result and leave `FE_INVALID` as the `std::` predicate leaves
it.

## Observed

Default floating-point environment. The program only clears the status flags, calls one predicate in a
`noinline` function on a runtime argument, and reads `FE_INVALID`. A row is a violation when the
returned value or the flag differs from the `std::` predicate called the same way. The returned values
are all correct; only the flag differs.

`repro.cpp` starts with `#pragma STDC FENV_ACCESS ON`. Clang honors the pragma. GCC ignores it; the GCC
rows rest on GCC's default `-ftrapping-math`, under which the flags of comparisons are kept.

GCC 16.2, darwin-arm64 (`gcc-O0`, `gcc-O2`, `gcc-ubsan`, `gcc-ca`, `simd-array`): 32 violations, the
same rows for `f32`, `f64`, `sat_f32` and `sat_f64`:

| call | library | `std::` twin |
|---|---|---|
| `isinf(qNaN)`, `isinf(-qNaN)`, `isinf(sNaN)` | false, `FE_INVALID` raised | false, `FE_INVALID` clear |
| `isfinite(qNaN)`, `isfinite(-qNaN)`, `isfinite(sNaN)` | false, `FE_INVALID` raised | false, `FE_INVALID` clear |
| `isnormal(qNaN)`, `isnormal(-qNaN)` | false, `FE_INVALID` raised | false, `FE_INVALID` clear |

Apple Clang 21, darwin-arm64 (`clang-O0`, `clang-O2`, `clang-ubsan`, `clang-asan`) and Clang 23
(`clang-fuzz`): 36 violations, the rows of the table plus `isnormal(sNaN)` (on these compilers
`std::isnormal` leaves the flag clear for a signaling NaN; with GCC 16.2 it raises it, so that row
shows no difference there).

Without the pragma (an earlier version of `repro.cpp`), the Clang configs showed only the signaling
NaN rows (12 violations), because Clang then emits non-signaling comparisons for `>` and `<` on this
target; the GCC configs showed the same 32.

No difference in any config for the arguments `1`, `inf`, `denorm_min` and `0`, nor for `isnan` and
`fpclassify` with a quiet NaN (controls). `isnan` and `fpclassify` are not compared for a signaling NaN,
because their `std::` twins differ between compilers and optimization levels for that argument.

The reproducer also prints `NOTE` lines that are not counted as violations:

- `overflowing_add(f64{qNaN}, f64{1.0})` raises `FE_INVALID` while the bare `qNaN + 1.0` does not (the
  same kind of comparison, in `nonfinite_result`), in every config.
- With the trap for the invalid-operation exception enabled in a child process (this is outside the
  default environment of C.FLOAT.ENV.1): `std::isfinite(qNaN)` returns, while `isfinite(f64{qNaN})`,
  `isinf(f64{qNaN})` and `isnormal(f64{qNaN})` end the process with signal 4, in every config.

Other targets, built in local Docker images (not harness configs) from the version of `repro.cpp`
without the pragma:

- x86-64 Linux, GCC 14.2, `-O0` and `-O2`: 24 violations, the quiet NaN rows of the table (on that
  toolchain `std::isinf` and `std::isfinite` themselves raise `FE_INVALID` for a signaling NaN, so the
  signaling NaN rows show no difference).
- x86-64 Linux, Clang 20.1: 12 violations at `-O0` (the signaling NaN rows); 20 at `-O2` (the signaling
  NaN rows and `isfinite(qNaN)`, `isfinite(-qNaN)`).
- aarch64 Linux, GCC 13.3, `-O2`: 24 violations (the quiet NaN rows); with `feenableexcept(FE_INVALID)`
  the three library predicates end the process with signal 8 (SIGFPE) and `std::isfinite` returns.

Code: `constexpr_isinf` is `(val > max()) || (val < lowest())`
(include/boost/safe_numbers/detail/float_basis.hpp:399-402). The relational operators `>` and `<` are
the signaling comparisons of IEEE 754: they raise invalid for a quiet NaN operand, and every
comparison raises it for a signaling NaN. `isinf` (cmath.hpp:164), `isfinite` (:170) and `isnormal`
(:177, through `constexpr_isnormal`, float_basis.hpp:491-494) evaluate that comparison on a NaN. `isnan`
uses `val != val` and `fpclassify` tests for NaN first, so they stay quiet for a quiet NaN.

## Reproduce
review/findings/L07-F2-01/run.sh
