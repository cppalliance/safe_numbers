---
id: L12-F1-02
lane: L12
framing: F3
title: On the bit-level is_true_zero branch (Intel compilers, needs-icx-confirmation; selected on the host by macro) 0 / subnormal and subnormal / subnormal with DAZ set reach BOOST_SAFE_NUMBERS_UNREACHABLE in checked_float_division, so f32 and f64 return a NaN with no error, report underflow with -inf handed to the handler, or trap
contract: C.FLOAT.ZERO.1
class: ub
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0]
upstream: none
related: L12-F1-01
---
## Expected (per contract)

The category of `0 / subnormal` with DAZ set is not settled, and this claim does not rest on it.
It rests on the settled parts:

- C.FLOAT.ZERO.1 (DOC; ANSWERED(Q-03)), last sentence, on `0 / subnormal` with DAZ set, "whose
  native result is a NaN": "That it is reported as an error follows from C.FLOAT.CLASSIFY.1
  (`no_error` only for a finite result)".
- C.FLOAT.CLASSIFY.1: "`no_error` holds exactly when the native result is finite", and step 6:
  `overflow` and `underflow` are for "a non-NaN infinite result". C.FLOAT.CLASSIFY.2: "`underflow`
  means the result saturated to negative infinity." A NaN result is therefore neither, and by
  C.FLOAT.THROW.1 the exception for the remaining categories is `std::domain_error`.
- C.HANDLER.FALLBACK.1 (e) and C.FLOAT.HANDLER.1: the value handed to `on_error` is "the raw IEEE
  754 result", and the handler is called once.
- PLAN 3 (S1 and S2 rows): no undefined behavior and no termination from valid code.

Proof side (`test/theorems/floats.why:157-167`): `classify_div` is a total function whose last
branch is `else Underflow`; the model assumes no flushing (`:46-48`: "this assumes the platform
does not flush denormals to zero; the C++ is_true_zero handles DAZ by bit inspection").

## Observed

Scope of the evidence: **no Intel compiler was run.** `is_true_zero`
(`include/boost/safe_numbers/detail/float_basis.hpp:471-482`) has two forms. The bit-level form
(`:475-478`) is compiled only when `__INTEL_COMPILER` or `__INTEL_LLVM_COMPILER` is defined; every
other compiler gets `val == T{}` (`:480`, finding L12-F1-01). `run.sh` adds
`-D__INTEL_LLVM_COMPILER=20250000` (the macro `icpx` predefines) to the GCC or Clang build. That
selects the bit-level form and changes nothing else. Checked by preprocessing `repro.cpp` through
`sn-cxx` with `-E -P`, with and without the macro, in gcc-O2 (41,006 lines) and clang-O2 (52,410
lines): the two outputs differ in exactly two places, the body of `is_true_zero` (`return val ==
T{};` against the four lines of `:475-478`) and the reproducer's own guard at the top of `main`.
No standard library, Boost or harness header changes. `repro.cpp` itself does not define the
macro, so an Intel compiler builds it as shipped.

Code path with the bit-level form, DAZ set, operands `0` and `denorm_min` (or `denorm_min` and
`denorm_min`): the hardware flushes the subnormal operand, so `res = lhs / rhs` (`:1596`) is the
NaN of `0 / 0`. In `checked_float_division`:

- `:1599` result not finite, continue;
- `:1607` no signaling operand;
- `:1614` `is_true_zero(lhs) && is_true_zero(rhs)`: false, the subnormal is not a true zero;
- `:1619` not `inf / inf`;
- `:1628` `is_true_zero(rhs)`: false;
- `:1635` no NaN operand;
- `:1640` `constexpr_isinf(res)`: false, the result is a NaN;
- `:1645` `BOOST_SAFE_NUMBERS_UNREACHABLE` (`__builtin_unreachable()`).

The reproducer sets DAZ for inputs only (aarch64 `FPCR.FIZ`; x86 `MXCSR.DAZ`), checks that
(`denorm_min * 2 == 0`, `min * 0.5 != 0`), checks that the bare quotient is a NaN, and runs each
library operation in a forked child. Per config, for `f32` and `f64`, `0 / denorm_min` and
`denorm_min / denorm_min` (bits `0x0 / 0x1` and `0x1 / 0x1`), all four cases alike:

| Config (bit-level form selected) | Throwing type (`f32`, `f64`) | `basic_f32<H>`, `basic_f64<H>` (recording handler) |
|---|---|---|
| gcc-O0 | returns the NaN (`0x7fc00000`, `0x7ff8000000000000`), no exception | handler not called, NaN returned |
| gcc-O2, gcc-ca, simd-array | throws `std::underflow_error` "Underflow detected in f32 division" (f64: "... f64 division") | called once with kind `underflow` and value `-inf` (`0xff800000`, `0xfff0000000000000`); the IEEE result is a NaN |
| gcc-ubsan | `float_basis.hpp:1645:5: runtime error: execution reached an unreachable program point`, abort | the same report, abort |
| clang-O0 | the process ends with signal 5 (SIGTRAP) | the process ends with signal 5 |
| clang-O2, clang-ubsan, clang-asan, clang-fuzz | throws `std::domain_error` "Invalid operation (IEEE 754-2008 section 7.2) detected in f32 division": the contract holds | called once, kind `invalid_operation`, value NaN: the contract holds |

Why the Clang builds at `-O1` and above pass: Apple Clang 21 and Clang 23 compile the bit test
`(bit_cast<uintN_t>(val) & ~sign_mask) == 0` to `fcmp oeq val, 0.0` (LLVM IR), which the hardware
evaluates with the operand flushed, so `:1614` is true and `:1645` is not reached. In those builds
the bit-level form behaves like `val == T{}`, and the inputs of L12-F1-01 fail instead (shown
there). With `-fdenormal-fp-math=preserve-sign` Clang 23 emits `llvm.is.fpclass(val, zero)`, a
real bit-level test.

What an Intel compiler confirmation must check (`icpx`, a CI toolset of the library:
`.github/workflows/ci.yml:49`; `doc/modules/ROOT/pages/overview.adoc:44`):

- build `repro.cpp` as is with a value-safe floating-point model (the default fast model is out
  of contract, C.FLOAT.FASTMATH.1), at `-O0` and at `-O2`;
- whether the generated zero test is an integer test or a floating-point comparison;
- the table above.

Also seen with the same branch selection and DAZ set, outside the reproducer
(`subnormal * inf`, native result NaN, `checked_float_multiplication`, `:1321-1326`): gcc-O0
returns the NaN with no error, gcc-O2 reports `underflow`.

Relation to L12-F1-01: that finding is the comparison form of `is_true_zero` on GCC and Clang.
This one is the missing branch for a NaN quotient of flushed operands, which only the bit-level
form exposes. The GCC rows above show what every GCC build does once `is_true_zero` is the
documented bit test and nothing else changes.

Proposed severity: S2 because no Intel compiler run confirms it and the Clang builds at `-O1` and
above do not reach it. By class (undefined behavior reached from valid code) it is S1 where a
compiler keeps the bit test.

## Reproduce

review/findings/L12-F1-02/run.sh

Exit 2 means a setup problem: no DAZ-only mode on the machine (aarch64 without FEAT_AFP, or a
target that is neither aarch64 nor x86 SSE), or the bit-level branch not selected (`repro.cpp`
built without `run.sh` by a compiler that does not define an Intel macro).

With an Intel compiler (not run):
`icpx -std=c++20 -ffp-model=precise -I include -I review/harness -I $BOOST_ROOT review/findings/L12-F1-02/repro.cpp`
