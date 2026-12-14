---
id: L07-F2-02
lane: L07
framing: F2
title: pow on f32 at the overflow frontier returns f32{FLT_MAX} in constant evaluation and throws std::overflow_error at runtime for the same operands (pow(f32{0x1.04c354p+0f}, f32{0x1.2ccde2p+12f}) with GCC on macOS, where powf returns +inf although the correctly rounded result is FLT_MAX)
contract: C.CMATH.VALUE.2
class: completeness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array]
upstream: none
---
## Expected (per contract)

C.CMATH.VALUE.2 (ANSWERED, Q-13): "a constant-evaluated call need not equal the runtime call bit for
bit; a last-bit difference between compile time and runtime is not a finding. A different error outcome
is a finding: one of the two reports an error (a compile error in constant evaluation, an exception at
runtime) where the other returns a value."

C.CMATH.CONSTEXPR.1: "Where a call is usable in constant evaluation, an exceptional result must be a
compile error, and the error outcome must match the runtime call (C.CMATH.VALUE.2)."

Expected: for operands on which `pow(f32{x}, f32{y})` is a constant expression with a finite value, the
same call on runtime operands returns a value and does not throw.

The DOC half of the same clause ("at runtime the finite value returned equals the `std::` result on the
same platform") is satisfied by the runtime side: the wrapper classifies what `std::pow` returns at
runtime, and that is `+inf`. The bare `std::pow(float, float)` shows the same difference between
constant evaluation and runtime (`NOTE` lines of the reproducer). The finding rests on the ANSWERED
half only, which makes agreement on error versus value between the two contexts part of the contract.

## Observed

GCC 16.2 on darwin-arm64 (macOS 27.2), `gcc-O0`, `gcc-O2`, `gcc-ubsan`, `gcc-ca`, `simd-array`. For five
operand pairs:

| `x` | `y` | exact `x^y` minus the rounding midpoint `0x1.ffffffp+127` |
|---|---|---|
| `0x1.04c354p+0f` | `0x1.2ccde2p+12f` | -9.7e-4 ulp |
| `0x1.04d6d8p+0f` | `0x1.281beap+12f` | -3.2e-4 ulp |
| `0x1.08c4fep+0f` | `0x1.4943bep+11f` | -5.4e-4 ulp |
| `0x1.0bc9a2p+0f` | `0x1.ecb888p+10f` | -5.1e-5 ulp |
| `0x1.18a02ap+0f` | `0x1.e30202p+9f` | -2.9e-5 ulp |

(the margins were computed with MPFR at 300 bits; an exact result below the midpoint rounds to
`FLT_MAX`, `0x1.fffffep+127`)

- Constant evaluation: `pow(f32{x}, f32{y})` is a constant expression (harness probe `SN_IS_CONSTANT`)
  and its value is `f32{0x1.fffffep+127}`, which is `FLT_MAX`.
- Runtime, operands through `sn::opaque`: the same call throws `std::overflow_error` with the message
  "Overflow detected in f32 pow". `std::pow(float, float)` on the same runtime operands returns `+inf`.

5 violations in each GCC config. For each pair the reproducer also prints the bare twin:
`std::pow(x, y)` is `0x1.fffffep+127` in constant evaluation and `inf` on runtime operands. The two controls (`pow(f32{2.0f}, f32{10.0f})`, and the first pair with
`y` one ulp smaller) agree in both contexts.

`NOTE` line of the reproducer, not counted: for `pow(f32{0x1.0006eap+0f}, f32{0x1.9aa72cp+19f})` the exact
result is 8.2e-3 ulp above the midpoint (it rounds to `+inf`); the call is not a constant expression,
and at runtime it returns `f32{FLT_MAX}` with no error.

Apple Clang 21 and Clang 23 (`clang-O0`, `clang-O2`, `clang-ubsan`, `clang-asan`, `clang-fuzz`): `std::pow`
is not usable in constant expressions there (C.CMATH.CONSTEXPR.1), so the comparison does not apply and
`run.sh` exits 0. The runtime call throws the same `std::overflow_error` in those configs (printed as
`NOTE` lines).

Other observations (not part of `run.sh`):

- A `const f32 r {pow(f32{0x1.04c354p+0f}, f32{0x1.2ccde2p+12f})};` with literal operands holds `FLT_MAX`
  at `gcc-O0` and `gcc-O2` (the initializer is folded), while the same operands passed through
  variables throw.
- The runtime result comes from the platform: `powf(0x1.04c354p+0f, 0x1.2ccde2p+12f)` is `+inf` in the
  macOS math library and `0x1.fffffep+127` on x86-64 Linux (glibc 2.41), aarch64 Linux (glibc 2.39),
  s390x Linux (glibc) and i386 Linux (musl), in local Docker images.
- A search over 8,000,000 random `x` per seed (two seeds), with the three `y` next to
  `log(midpoint) / log(x)` and MPFR as the reference, found 8 and 3 such pairs for `powf` (5 distinct),
  and 163 and 210 pairs of the reverse kind. For `f64` (`pow`) 6,000,000 `x` gave no
  disagreement in either direction, and the frontiers of `exp exp2 expm1 sinh cosh tgamma` (both
  widths, 2,000 ulps on each side) agree with the correctly rounded result.

Code: the wrapper returns `check_cmath_result(std::pow(x, y), "pow")`
(include/boost/safe_numbers/cmath.hpp:44-52, :84), so its outcome is the classification of whatever
`std::pow` returns in the context at hand: GCC evaluates `std::pow(float, float)` on constant operands
with correct rounding, and the runtime call goes to the platform's `powf`.

## Reproduce
review/findings/L07-F2-02/run.sh
