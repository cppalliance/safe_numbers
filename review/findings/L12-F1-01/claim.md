---
id: L12-F1-01
lane: L12
framing: F2
title: With denormals-are-zero (DAZ) set, f32 and f64 division of a finite nonzero value by a subnormal is reported as divide_by_zero (std::domain_error "Division by zero") instead of overflow or underflow, because is_true_zero compares with 0.0 on GCC and Clang
contract: C.FLOAT.ZERO.1
class: completeness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.FLOAT.ZERO.1 (DOC; ANSWERED(Q-03)): "The zero test used for `0 / 0` and for `divide_by_zero` is a
true-zero test, not a comparison against `0.0`: a subnormal divisor that a denormals-are-zero mode
would flush to zero is not treated as zero." And, from the answer: "With DAZ set by the user, a
finite nonzero dividend over a subnormal divisor must not be reported as `divide_by_zero`: an
infinite result classifies as `overflow` or `underflow` by its sign (C.FLOAT.CLASSIFY.1 step 6)."
C.FLOAT.ENV.1 (1) keeps this claim in contract with DAZ set.

Sources of the clause:

- `doc/modules/ROOT/pages/verification.adoc:111`: "The zero test here is a true-zero test rather
  than a comparison against `0.0`, so a subnormal divisor flushed to zero under a
  denormals-are-zero (DAZ) mode is not mistaken for a genuine zero."
- `test/theorems/floats.why:46-48` (the bridge from the proven model to the C++): "is_true_zero v
  corresponds to is_zero v (this assumes the platform does not flush denormals to zero; the C++
  is_true_zero handles DAZ by bit inspection, which is outside this real-number model)".

By C.FLOAT.THROW.1 and C.FLOAT.HANDLER.1 the expected outcome of `1 / denorm_min` with DAZ set
(native result `+inf`) is therefore `std::overflow_error` on `f32` and `f64` and handler kind
`overflow` on `basic_f32<H>` and `basic_f64<H>`; for a `-inf` result, `std::underflow_error` and
kind `underflow`.

## Observed

`is_true_zero` (`include/boost/safe_numbers/detail/float_basis.hpp:471-482`) inspects the bits
only under `__INTEL_COMPILER` or `__INTEL_LLVM_COMPILER`. For every other compiler it is
`return val == T{};` (`:480`), a comparison that the hardware evaluates with the subnormal operand
flushed to zero when DAZ is set. `checked_float_division` (`:1594-1645`) uses it for the
`divide_by_zero` test at `:1628`, ahead of the infinity classification at `:1639-1642`.

The reproducer sets DAZ for inputs only (aarch64 `FPCR.FIZ`; x86 `MXCSR.DAZ`), leaves
flush-to-zero of results off, and checks both facts before testing (`denorm_min * 2 == 0`,
`min * 0.5 != 0`). Operands pass through `sn::opaque`. The expectation is the harness float
oracle (`fp::evaluate`: the bare IEEE division in the same mode, classified from the bit patterns).

Output, identical in all ten configs of the review host (Apple M4, FEAT_AFP):

| Operation | Mode | IEEE result | Oracle category | `f32` / `f64` throws | handler kind |
|---|---|---|---|---|---|
| `f32{1} / f32{denorm_min}` (bits `0x3f800000 / 0x00000001`) | default | `+inf` | overflow | `std::overflow_error` "Overflow detected in f32 division" | overflow |
| same | DAZ | `+inf` | overflow | `std::domain_error` "Division by zero detected in f32 division" | divide_by_zero |
| `f32{-1} / f32{denorm_min}` | default | `-inf` | underflow | `std::underflow_error` "Underflow detected in f32 division" | underflow |
| same | DAZ | `-inf` | underflow | `std::domain_error` "Division by zero detected in f32 division" | divide_by_zero |
| `f32{1} / f32{-denorm_min}` | DAZ | `-inf` | underflow | `std::domain_error` "Division by zero detected in f32 division" | divide_by_zero |
| `f64{1} / f64{denorm_min}` (bits `0x3ff0000000000000 / 0x1`) | default | `+inf` | overflow | `std::overflow_error` "Overflow detected in f64 division" | overflow |
| same | DAZ | `+inf` | overflow | `std::domain_error` "Division by zero detected in f64 division" | divide_by_zero |
| `f64{-1} / f64{denorm_min}` | DAZ | `-inf` | underflow | `std::domain_error` "Division by zero detected in f64 division" | divide_by_zero |
| `f64{1} / f64{-denorm_min}` | DAZ | `-inf` | underflow | `std::domain_error` "Division by zero detected in f64 division" | divide_by_zero |

The delivered value (the handler fallback) is the IEEE result in every row; only the category, and
with it the exception type, the message and the handler `error_kind`, is wrong. The three DAZ rows
per type each fail on the throwing type and on the handler type (12 failed checks). The same
quotient in the default environment is classified as the contract says, so the difference comes
from the zero test alone.

Affected: `/` on `f32`, `f64`, `basic_f32<H>`, `basic_f64<H>` with a subnormal divisor of either
sign and a normal dividend, in a thread that has DAZ set. Not affected: `sat_f32`, `sat_f64` and
`overflowing_div` (they report no category).

Outside `sn-matrix`: the same `repro.cpp` built with GCC 14.2 for x86-64 in the local
`clion/ubuntu-x64/cpp-env:1.2` container (`g++ -std=c++20 -O2 -ffp-contract=off`, `MXCSR` 0x1f80
to 0x1fc0, run under emulation on the arm64 host) prints the same 12 violations.

Not part of this claim:

- `0 / subnormal` and `subnormal / subnormal` with DAZ set (native result NaN) are reported as
  `invalid_op`. C.FLOAT.ZERO.1 leaves their category unsettled.
- `subnormal / 0` with DAZ set (dividend `denorm_min`, divisor a true zero; native result NaN,
  because the hardware computes `0 / 0`) is reported as `invalid_op` (`std::domain_error`
  "Invalid operation ...", handler kind `invalid_operation`) in gcc-O0, gcc-O2, clang-O0 and
  clang-O2, the configs this input was run in. This is the
  same comparison, applied to the dividend at `:1614`. Two readings: by the operand bits it is a
  finite nonzero dividend over zero, for which C.FLOAT.CLASSIFY.1 step 4 and the harness oracle
  say `divide_by_zero`; by the result it is a NaN, which the "not settled" sentence of
  C.FLOAT.ZERO.1 addresses for `0 / subnormal` only. The exception type is `std::domain_error`
  under both readings. The reproducer does not test this input.
- No Intel compiler was run. The bit-inspection branch (`:475-478`) can be selected on the host by
  adding `-D__INTEL_LLVM_COMPILER=20250000` to the same build (this selects the branch; it is not
  an Intel compiler run):
  - gcc-O0, gcc-O2, clang-O0: the reproducer returns 0 (the bit test is kept in the generated code
    and the contract holds for these inputs).
  - clang-O2, clang-ubsan, clang-asan: the same 12 violations. Apple Clang 21 and Clang 23 compile
    the bit test `(bit_cast<uintN_t>(val) & ~sign_mask) == 0` at `-O1` and above to
    `fcmp oeq val, 0.0` (LLVM IR; `fcmp d0, #0.0` on aarch64), which the hardware evaluates with
    the operand flushed. With `-fdenormal-fp-math=preserve-sign` Clang 23 emits
    `llvm.is.fpclass(val, zero)` instead. Whether an LLVM-based Intel compiler keeps the bit test
    therefore depends on its floating-point options (needs-icx-confirmation).

## Reproduce

review/findings/L12-F1-01/run.sh

Exit 2 means the machine has no DAZ-only mode (aarch64 without FEAT_AFP, or neither aarch64 nor
x86 SSE); the reproducer prints `SETUP: ...` in that case.
