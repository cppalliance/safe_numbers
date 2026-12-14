---
id: L07-F1-01
lane: L07
framing: F1
title: lround, llround, lrint and llrint return INT64_MAX or INT64_MIN with no error for a finite f32 or f64 argument whose rounded value does not fit i64 (lround(f64{0x1p63}) == i64{INT64_MAX})
contract: C.CMATH.INT.2
class: soundness
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.CMATH.INT.2 (ANSWERED(Q-12), option (a)): "the unspecified result of the standard function is
not a precondition of the safe function. For a finite input whose rounded value is outside the
range the function can return, a silent wrong value or undefined behavior is a finding (S1). The
call must not return an integer other than the correctly rounded value without reporting an error."

`doc/modules/ROOT/pages/cmath.adoc:69`: "The integer-returning functions throw `std::domain_error`
when the input is not finite, since the standard result is otherwise unspecified." The standard
result is unspecified for a finite input out of range as well (C17 7.12.9.5, 7.12.9.7), and that
case has no check.

The reproducer accepts either conforming outcome: the exact rounded value, or any exception.

## Observed

`lround`, `llround`, `lrint` and `llrint` (`include/boost/safe_numbers/cmath.hpp:250-296`) test the
argument for NaN and infinity only, then return
`i64{static_cast<std::int64_t>(std::<fn>(v))}`. For a finite argument at or above 2^63, or below
-2^63, the four functions return the same integer with no exception, for `f32` and `f64` alike
(darwin-arm64, GCC 16.2 and Apple Clang 21, all ten configs, identical output):

| argument | rounded value (exact) | returned |
|---|---|---|
| `f64{0x1p63}` (INT64_MAX + 1, the first one out of range) | 9223372036854775808 | 9223372036854775807 |
| `f64{0x1.0000000000001p63}` | 9223372036854777856 | 9223372036854775807 |
| `f64{1e30}` | 1000000000000000019884624838656 | 9223372036854775807 |
| `f64{DBL_MAX}` | about 1.8e308 | 9223372036854775807 |
| `f64{-0x1.0000000000001p63}` (the first one below INT64_MIN) | -9223372036854777856 | -9223372036854775808 |
| `f64{-1e30}` | -1000000000000000019884624838656 | -9223372036854775808 |
| `f64{-DBL_MAX}` | about -1.8e308 | -9223372036854775808 |
| `f32{0x1p63f}` | 9223372036854775808 | 9223372036854775807 |
| `f32{1e30f}` | 1000000015047466219876688855040 | 9223372036854775807 |
| `f32{FLT_MAX}` | 340282346638528859811704183484516925440 | 9223372036854775807 |
| `f32{-0x1.000002p63f}` | -9223373136366403584 | -9223372036854775808 |
| `f32{-1e30f}` | -1000000015047466219876688855040 | -9223372036854775808 |

That is 48 calls (12 arguments, 4 functions), each a returned integer that is not the rounded
value, with no error.

Controls in the same program, all conforming (the exact value is returned): `f64{0x1p53}`,
`f64{0x1p63 - 1024}` (the largest double below 2^63), `f64{-0x1p63}` (INT64_MIN), `f32{0x1p24f}`,
`f32{0x1.fffffep62f}` (the largest float below 2^63), `f32{-0x1p63f}`.

The returned integer is whatever the platform's `std::` function yields, so it differs by target.
The same `repro.cpp` was also built outside the harness configs, in two local Docker images (not
part of `run.sh`; `BOOST_ROOT` exported as in `review/harness/ENV.md`, mounted read-only at its own path):

```
docker run --rm -e BOOST_ROOT -v "$BOOST_ROOT":"$BOOST_ROOT":ro <image> sh -lc 'cd "$BOOST_ROOT"/libs/safe_numbers &&
  g++ -std=c++20 -O2 -w -ffp-contract=off -I include -I review/harness -I "$BOOST_ROOT" \
      review/findings/L07-F1-01/repro.cpp -o /tmp/r1 && /tmp/r1'
```

- `clion/ubuntu-x64/cpp-env:1.2` (x86-64 Linux, glibc; GCC 14.2 at -O0 and -O2, Clang 20 at -O2):
  the same 48 violations, 0 in the controls, but every out-of-range argument returns INT64_MIN,
  the positive ones included: `lround(f64{0x1p+63}) returned -9223372036854775808`,
  `lrint(f64{0x1.93e5939a08ceap+99}) returned -9223372036854775808` (the argument is 1e30),
  `llrint(f32{0x1.fffffep+127}) returned -9223372036854775808` (the argument is FLT_MAX). The
  result has the wrong sign.
- `clion/alpine-i386/cpp-env:1.0` (i386 Linux, musl, 32-bit `long`; GCC 14.2 at -O2): 58
  violations, 10 of them in the controls. `lround` and `lrint` return -2147483648 for arguments
  whose rounded value fits `i64`: `lround(f64{0x1p+53}) returned -2147483648` (the rounded value is
  9007199254740992), the same for `f64{0x1p63 - 1024}` and `f64{-0x1p63}`. `llround` and `llrint`
  return the exact value for those. The claim does not rest on this target.

Not claimed: which error is to be reported, and whether a value that fits `i64` but not `long` must
be returned (both "not settled" in C.CMATH.INT.2).

## Reproduce

review/findings/L07-F1-01/run.sh
