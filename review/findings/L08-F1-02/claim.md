---
id: L08-F1-02
lane: L08
framing: F1
title: With Apple Clang 21 on arm64 at -O1 and -O2, simd::min, simd::max and simd::select with a constant float operand return -0.0 where the documented lane is +0.0 (and the reverse), and NaN instead of the other operand for a signaling NaN lane; constant evaluation, -O0, GCC and Clang 23 return the documented lanes
contract: C.SIMD.FLOAT.2
class: soundness
proposed-severity: S2
configs-observed: [clang-O2, clang-asan]
upstream: none   # the lowering comes from the compiler and is visible on plain float code too; see Observed
---
## Expected (per contract)

C.SIMD.FLOAT.2 (Status DOC, doc/modules/ROOT/pages/simd.adoc:74-76, :162-172, :333-336):

- "Lane `i` of `min`, `max`, `clamp` is `std::min`, `std::max`, `std::clamp` of lane `i`:
  `min(a, b)` and `max(a, b)` return `a` when the lanes are unordered or equal (so the sign of zero
  of `a` is kept)". simd.adoc:334: "`min(a, b)` and `max(a, b)` return `a` when the lanes are
  unordered or equal (for example `-0.0` and `+0.0`)".
- "`select` returns the chosen lane bit for bit, including `-0.0`." simd.adoc:74-76 gives the
  mechanism: "`simd::vec` therefore selects floating point lanes by their bit patterns".
- Comparisons are IEEE: `-0.0 < +0.0` is false and every ordered comparison with a NaN lane is
  false (simd.adoc:333).

PLAN 2.4: constant evaluation and runtime, `-O0` and `-O2`, and GCC and Clang must agree on the
value.

So with `V = simd::vec<f32, 4>`:

| expression | operand lane | documented lane |
|---|---|---|
| `min(V{f32{0.0F}}, v)` | `-0.0` | `+0.0` (the lanes are equal: lane of `a`) |
| `max(V{f32{-0.0F}}, v)` | `+0.0` | `-0.0` (the lanes are equal: lane of `a`) |
| `select(v < zero, v, zero)`, `zero = V{f32{0.0F}}` | `-0.0` | `+0.0` (`-0.0 < +0.0` is false: lane of `zero`) |
| `min(V{f32{1.0F}}, v)` | signaling NaN | `1.0` (the lanes are unordered: lane of `a`) |
| `select(v > zero, v, zero)` | signaling NaN | `+0.0` (the comparison is false: lane of `zero`) |

The first three rows use ordinary values only (signed zeros). The last two rows use a signaling
NaN lane; they rest on the words "unordered" and "bit for bit" of the same clause and are
secondary.

The reproducer asserts these five rows in constant evaluation (`static_assert`), which holds on
every compiler of the harness.

C.FLOAT.ENV.1 applies to C.SIMD.FLOAT.*. Its conditions hold here: default rounding, no excess
precision, FTZ and DAZ not set, `-ffp-contract=off` (no operation that could contract is
involved). Its rule "a value difference that the bare `float` or `double` operation built with the
same flags shows as well is not a finding" is stated for differences "under contraction or on
x87". The bare `float` observation below is recorded so that a reader can judge whether that rule
extends to this case.

## Observed

`clang-O2` (Apple clang 21.0.0, arm64, `-O2`) and `clang-asan` (`-O1`), runtime operands through
`sn::opaque`:

```
VIOLATION: min(vec{+0.0}, v): lane 0 is -0x0p+0 (bits 80000000), documented 0x0p+0 (bits 00000000); operand lane -0x0p+0 (bits 80000000)
VIOLATION: max(vec{-0.0}, v): lane 0 is 0x0p+0 (bits 00000000), documented -0x0p+0 (bits 80000000); operand lane 0x0p+0 (bits 00000000)
VIOLATION: select(v < vec{+0.0}, v, vec{+0.0}): lane 0 is -0x0p+0 (bits 80000000), documented 0x0p+0 (bits 00000000); operand lane -0x0p+0 (bits 80000000)
VIOLATION: min(vec{1.0}, v) with signaling NaN lanes: lane 0 is nan (bits 7fe00000), documented 0x1p+0 (bits 3f800000); operand lane nan (bits 7fa00000)
VIOLATION: select(v > vec{+0.0}, v, vec{+0.0}) with signaling NaN lanes: lane 0 is nan (bits 7fe00000), documented 0x0p+0 (bits 00000000); operand lane nan (bits 7fa00000)
```

(the same for lane 3 of each row). The constant operand is a compile time constant vector; the
other operand is a runtime value. With two runtime operands, `min`, `max` and `select` agreed bit
for bit with the scalar loop in the differential runs of the hunt (same config).

Other configs, same reproducer: `gcc-O0`, `gcc-O2`, `gcc-ubsan`, `gcc-ca`, `simd-array`,
`clang-O0`, `clang-ubsan` and `clang-fuzz` (Homebrew clang 23.1.7, `-O1`) print the documented
lanes. In a sweep outside this reproducer (`clang-O2`), `min` with the constant first also failed
for `f64`, `sat_f32` and `sat_f64` lanes and for N = 1, 2, 3, 5, 7, 8 (not for N = 11, 16, 17), and
in one form under `clang-ubsan`; the `select` rows failed for N = 1 to 4. `clamp` with constant
bounds and `min` and `max` with the constant second did not fail.

Facts about the cause:

- The array backend computes `select` as a blend of bit patterns
  (`detail/simd/array_backend.hpp:484-510`), and `min` and `max` call it with the mask of `b < a` or
  `a < b` (`detail/simd/vec.hpp:572-607`). The source is well defined for these inputs.
- The assembly of `repro.cpp` built with the `clang-O2` flags contains `fminnm.2s` and `fmaxnm.2s`
  (10 instructions) where the five operations are computed; there is none in the GCC build. On
  AArch64 these instructions order `-0.0` below `+0.0` and return a quiet NaN for a signaling NaN
  operand.
- The same compiler does this for plain `float` code without the library: for
  `float f(float x) { return std::min(0.0f, x); }` it emits `fminnm s0, s0, s1`, and `f(-0.0f)`
  returns `-0.0f` at `-O2` and `+0.0f` at `-O0`. GCC 16.2 and Homebrew clang 23.1.7 return `+0.0f`.
  So the blend by bit patterns does not protect the documented lanes on this compiler.
- The scalar type shows the same value in this config: `std::min(f32{0.0F}, x)` with a runtime
  `x = -0.0` returned `-0.0` in the sweep (`clang-O2`). So lane `i` and the scalar expression can
  agree with each other (C.SIMD.RULE.1) while both differ from the lane that C.SIMD.FLOAT.2
  states; the clause at issue is the absolute statement of C.SIMD.FLOAT.2 and the differential
  pairs of PLAN 2.4 (constant evaluation against runtime, `-O0` against `-O2`, GCC against Clang).

## Reproduce
review/findings/L08-F1-02/run.sh

`review/harness/bin/sn-matrix review/findings/L08-F1-02/run.sh`: `clang-O2` and `clang-asan`
VIOLATION, the other configs pass.
