---
id: L07-F1-02
lane: L07
framing: F1
title: The _f32 and _f64 literals round the token twice (to long double, then to the target), so the result can be one ulp away from the value of the token (1.0000000596046448_f32 is 1.0f where long double is 64 bits wide; 0.939637_f64 is not the double 0.939637 on x86-64 Linux)
contract: SPEC-GAP
class: soundness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

SPEC-GAP. The observed values satisfy C.CONV.LIT.4 as it is written (DOC, `literals.adoc:23`):
"The literal is taken as `long double`. ... otherwise it returns the value converted to the target
type", with the oracle `static_cast<float>(long double)`. The finding questions whether that
mechanism is the intent, because its result is not the value of the token rounded to the target
type, and the other sources describe the literal by that value:

- `doc/modules/ROOT/pages/floats.adoc:308`: "The user-defined literals `_f32` and `_f64` construct
  `f32` and `f64` values from floating-point literals", with the examples
  `constexpr auto pi = 3.14_f32;` and `constexpr auto e = 2.718281828459045_f64;` (:315-316).
- The library's tests state, for every token they use, that `X_f32 == f32{Xf}` and
  `X_f64 == f64{X}` (`test/test_float_literals.cpp:29-46`, `:62-76`; `test/test_literals.cpp:283-307`).
- No doc page says that a float literal may differ from the builtin literal with the same token, or
  that its value depends on the format of `long double`.

Expected here: `X_f32` is the `float` nearest to the token `X` (what the builtin literal `Xf`
denotes) and `X_f64` is the `double` nearest to `X`, or an error is reported.

## Observed

`operator""_f32(long double)` and `operator""_f64(long double)`
(`include/boost/safe_numbers/literals.hpp:148-166`) receive the token already rounded to
`long double` and round it a second time with `static_cast`. When the first rounding lands on the
midpoint of two adjacent target values, the second one resolves a tie that the token does not
have, and the result is the wrong neighbour. No error is reported. Which tokens are hit depends on
the significand width of `long double`.

Harness host (darwin-arm64, `long double` has a 53-bit significand; all ten configs, identical
output). Expected values computed with exact rational arithmetic; the builtin literal `Xf` equals
the expected value in every row:

| literal | returned | float nearest to the token (`Xf`) |
|---|---|---|
| `1.0000000596046448_f32` | `0x1p+0` | `0x1.000002p+0` |
| `1.0000001788139343_f32` | `0x1.000004p+0` | `0x1.000002p+0` |
| `0.50000002980232239_f32` | `0x1p-1` | `0x1.000002p-1` |
| `3.0000001192092896_f32` | `0x1.8p+1` | `0x1.800002p+1` |
| `16777217.000000001_f32` | `0x1p+24` (16777216) | `0x1.000002p+24` (16777218) |

x86-64 Linux (`long double` has a 64-bit significand). The same `repro.cpp` built in the local
Docker image `clion/ubuntu-x64/cpp-env:1.2` with GCC 14.2 at -O0 and -O2 and with Clang 20 at -O2
(not part of `run.sh`; `BOOST_ROOT` exported as in `review/harness/ENV.md`, mounted read-only at its own path):

```
docker run --rm -e BOOST_ROOT -v "$BOOST_ROOT":"$BOOST_ROOT":ro clion/ubuntu-x64/cpp-env:1.2 bash -lc 'cd "$BOOST_ROOT"/libs/safe_numbers &&
  g++ -std=c++20 -O2 -w -ffp-contract=off -I include -I review/harness -I "$BOOST_ROOT" \
      review/findings/L07-F1-02/repro.cpp -o /tmp/r2 && /tmp/r2'
```

It prints "long double significand: 64 bits" and 8 violations, 0 in the controls, in all three
builds. There the five `_f32` rows are correct and these six-digit `_f64` tokens are one ulp off:

| literal | returned | double nearest to the token (the literal `X`) |
|---|---|---|
| `0.939637_f64` | `0x1.e11819d2391d6p-1` | `0x1.e11819d2391d5p-1` |
| `0.374889_f64` | `0x1.7fe2e6ea85448p-2` | `0x1.7fe2e6ea85447p-2` |
| `0.575988_f64` | `0x1.26e7e62dc6e2ap-1` | `0x1.26e7e62dc6e2bp-1` |
| `0.580262_f64` | `0x1.291819d2391d6p-1` | `0x1.291819d2391d5p-1` |
| `0.484486_f64` | `0x1.f01d19157abb8p-2` | `0x1.f01d19157abb9p-2` |
| `0.152878_f64` | `0x1.391819d2391d6p-3` | `0x1.391819d2391d5p-3` |
| `0.459869_f64` | `0x1.d6e7e62dc6e2ap-2` | `0x1.d6e7e62dc6e2bp-2` |
| `0.242243_f64` | `0x1.f01d19157abb8p-3` | `0x1.f01d19157abb9p-3` |

Frequency with a 64-bit significand, by exact computation over 400,000 random tokens `0.d...d` per
length: no token of 3 to 5 digits, 109 of 6 digits, 83 of 7 digits and 86 of 8 digits give another
`double` than the token rounded once (about 1 in 4,000). With a 53-bit `long double` only `_f32`
is affected, and only for tokens within 2^-53 (relative) of the midpoint of two floats, as in the
first table.

Controls in the same program, correct on both hosts: `1.5_f32`, `0.1_f32`, `0.1_f64`,
`2.718281828459045_f64`.

Not claimed: the range test of the same operators, which compares the `long double` with the
target maximum, so `3.4028235e38_f32` and `3.40282347e+38_f32` (texts of `FLT_MAX`) throw
`std::overflow_error`; C.CONV.LIT.4 states that test.

## Reproduce

review/findings/L07-F1-02/run.sh
