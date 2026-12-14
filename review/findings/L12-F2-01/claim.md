---
id: L12-F2-01
lane: L12
framing: F2
title: On 32-bit x86 with SSE2 math (FLT_EVAL_METHOD 0) an unoptimized build reports a signaling NaN operand of f32 and f64 as nan_operation ("Operation with NAN") instead of invalid_operation, while the optimized build of the same program reports invalid_operation; the operators read their operands through a conversion function that returns the value in the x87 return register
contract: C.FLOAT.SNAN.1
class: completeness
proposed-severity: S2
configs-observed: [linux-i386 gcc-O0, linux-i386 clang-O0]
upstream: none
---
## Expected (per contract)

C.FLOAT.SNAN.1 (DOC, doc/modules/ROOT/pages/verification.adoc:85-86, :126; simd.adoc:340-341):
"A signaling NaN operand of any sign and payload is classified `invalid_op` (message "Invalid
operation ..."; handler kind `invalid_operation`), never `nan_op`." The clause has one documented
exception: "on x87 targets (`FLT_EVAL_METHOD` 2) a copy may quiet the NaN, and the report may then
be `nan_op`." C.FLOAT.ENV.1 (2) repeats the condition: "x87 targets (`FLT_EVAL_METHOD` 2)".
simd.adoc:340 words it as "On x87 targets (`FLT_EVAL_METHOD` 2, such as 32-bit x86 without SSE2
math)".

C.FLOAT.CLASSIFY.1 step 2: "an operand is a signaling NaN: `invalid_op`", and "A signaling operand
always dominates." C.FLOAT.HANDLER.1: the handler is called with kind `invalid_operation` for
`invalid_op` and `nan_operation` for `nan_op`. C.FLOAT.THROW.1: the message of `invalid_op` is
"Invalid operation (IEEE 754-2008 section 7.2) detected in fN <op>".

The proof model states the same priority (test/theorems/floats.why:124-131: the `is_signaling`
branch precedes the `is_nan` branch), and its header leaves the signaling test to the tests
(floats.why:51-55).

PLAN 2.4: `-O0` and `-O2` builds of one program must agree on the error.

doc/modules/ROOT/pages/overview.adoc:38 lists Ubuntu x86_32 among the natively tested targets.

So on a 32-bit x86 build that uses SSE2 math, where `FLT_EVAL_METHOD` is 0 and the documented
exception does not apply by its own condition, `f32{sNaN} + f32{1.0f}` must throw
`std::domain_error` with "Invalid operation (IEEE 754-2008 section 7.2) detected in f32 addition",
and `basic_f32<H>{sNaN} + basic_f32<H>{1.0f}` must call `H::on_error` with
`error_kind::invalid_operation`, at every optimization level.

## Observed

Scope of the evidence: on the review host (darwin-arm64) the reproducer passes in every config
when it is built for the host. No harness config of this host targets 32-bit x86 (ENV.md:
`gcc-m32` is n/a), so `run.sh` builds the same TU a second time for i686 in the local image
`clion/alpine-i386/cpp-env:1.0` (Alpine, GCC 14.2.0, Clang 19.1.4; run under emulation) for the
four configs gcc-O0, gcc-O2, clang-O0 and clang-O2, with the compiler family and the optimization
level of the config and `-msse2 -mfpmath=sse`. The reproducer prints "FLT_EVAL_METHOD 0" there.

`review/harness/bin/sn-matrix review/findings/L12-F2-01/run.sh`:

| config | host build | i686 build (SSE2 math) |
|---|---|---|
| gcc-O0 | pass | VIOLATION: 48 of 48 operations |
| gcc-O2 | pass | pass |
| clang-O0 | pass | VIOLATION: 48 of 48 operations |
| clang-O2 | pass | pass |
| gcc-ubsan, clang-ubsan, clang-asan, gcc-ca, simd-array, clang-fuzz | pass | not run |

The 48 operations are `+ - * /` with the signaling NaN as the left and as the right operand
against 1.0, for three signaling patterns of each format (f32: 0x7f800001, 0x7fbfffff, 0xffa00000;
f64: 0x7ff0000000000001, 0x7ff7ffffffffffff, 0xfff4000000000000). In the unoptimized i686 builds
each of them gives:

- handler type (`basic_f32<H>`, `basic_f64<H>`): `on_error` is called once with
  `error_kind::nan_operation` and the message "Operation with NAN detected in f32 addition" (and
  the matching text for the other operators and for f64);
- throwing type (`f32`, `f64`): `std::domain_error` with what() "Operation with NAN detected in
  f32 addition" instead of "Invalid operation (IEEE 754-2008 section 7.2) detected in f32
  addition".

The exception type is the documented one in both cases (`std::domain_error`); the error kind and
the message are those of a quiet NaN operand. The 16 quiet NaN controls of the reproducer report
`nan_operation` in every build, and the reproducer checks with `memcpy` that each safe object
holds the signaling pattern immediately before the operation (no setup failure in any build).

Other builds of the same `repro.cpp` in the same image (direct compiler runs, not harness configs;
`<compiler> -std=c++20 <flags> -ffp-contract=off -w -I include -I "$BOOST_ROOT"`):

| flags | GCC 14.2.0 | Clang 19.1.4 |
|---|---|---|
| `-O0 -msse2 -mfpmath=sse` | 48 of 48 violations | 48 of 48 violations |
| `-O0` (image default, also `FLT_EVAL_METHOD` 0) | 48 of 48 violations | (not run) |
| `-Og`, `-O1`, `-O2`, `-O3`, `-Os` with `-msse2 -mfpmath=sse` | pass | pass (`-O1`, `-O2`, `-Os`) |
| `-O2 -fno-inline -msse2 -mfpmath=sse` | 24 of 48 violations (all f64 operations) | 48 of 48 violations |

Mechanism, shown by two informational modes of the same `repro.cpp` in the same image
(`SN_REPRO_FLAGS=<flag> run.sh <config>`; both print lines and return 0):

- The four operators read their operands with `static_cast<BasisType>(lhs)` and
  `static_cast<BasisType>(rhs)` (include/boost/safe_numbers/detail/float_basis.hpp:843-844,
  :1136-1137, :1439-1440, :1780-1781), which calls `operator BasisType() const` (:71), a function
  that returns the stored `float` or `double` by value. The classifier then tests these copies
  with `constexpr_issignaling` (:712, :1005, :1304, :1607).
- `-DSN_BARE_ONLY` (no library header; functions with external linkage that are not inlined):
  with GCC 14.2.0 at `-O0` and `-O2` and with Clang 19.1.4 at `-O2`, the `float` 0x7f800001
  returned by value comes back as 0x7fc00001 and the `double` 0x7ff0000000000001 as
  0x7ff8000000000001, while the `float` passed by value arrives as 0x7f800001. The program prints
  "FLT_EVAL_METHOD 0". (The i386 calling convention returns floating values in the x87 register
  `st(0)` whatever `-mfpmath` says.)
- `-DSN_CONV_BITS` (with the library), GCC `-O0`: "the f32 object holds 0x7f800001,
  static_cast<float> of it gives 0x7fc00001" and "the f64 object holds 0x7ff0000000000001,
  static_cast<double> of it gives 0x7ff8000000000001". GCC `-O2`, where the conversion is inlined:
  both conversions give the stored pattern.

Repository tests, for context: test/test_simd_float.cpp:54-60 defines `x87_return` for
`__i386__` and `_M_IX86` with the comment "The 32-bit x86 calling conventions return floating
point values in x87 registers, so a signaling NaN returned by a call that is not inlined comes back
quiet", and uses it to leave out one bit-pattern check of `select` (:597). The scalar tests of a
signaling operand assert the exception type only (`BOOST_TEST_THROWS(snan + finite,
std::domain_error)`, test/test_float_addition.cpp:209-233), which both kinds satisfy.

Other targets, direct builds of the same `repro.cpp` with GCC at `-O0` and at `-O2 -fno-inline`
(not harness configs): armv7 (`clion/alpine-arm32/cpp-env:1.0`, GCC 14.2.0), ppc64le and s390x
(GCC 13.3.0), x86-64 (`clion/ubuntu-x64/cpp-env:1.2`, GCC 14.2.0) and aarch64 Linux (GCC 13.3.0)
print the "ok:" line in both builds, as the review host does.

## Reproduce

From the repo root (the i686 step needs Docker and the local image named above; set
`SN_I386_IMAGE` to use another 32-bit x86 image, or `SN_SKIP_I386=1` to run the host step only):

    review/findings/L12-F2-01/run.sh gcc-O0      # exit 1: VIOLATION from the i686 -O0 build
    review/findings/L12-F2-01/run.sh gcc-O2      # exit 0: the same program at -O2
    review/harness/bin/sn-matrix review/findings/L12-F2-01/run.sh
    SN_REPRO_FLAGS=-fno-inline review/findings/L12-F2-01/run.sh gcc-O2      # exit 1 (24 of 48)
    SN_REPRO_FLAGS=-DSN_BARE_ONLY review/findings/L12-F2-01/run.sh gcc-O2   # exit 0, prints the BARE lines
    SN_REPRO_FLAGS=-DSN_CONV_BITS review/findings/L12-F2-01/run.sh gcc-O0   # exit 0, prints the CONV lines

Direct check without the harness, with `root` the Boost superproject and `repo` this repository:

    docker run --rm --pull=never --network none -v "$root":"$root":ro -w "$repo" clion/alpine-i386/cpp-env:1.0 \
      sh -c "g++ -std=c++20 -O0 -msse2 -mfpmath=sse -I include -I $root review/findings/L12-F2-01/repro.cpp -o /tmp/r && /tmp/r"

Expected per the contract: the program prints "ok: 48 operations with a signaling NaN operand
reported invalid_operation; 16 quiet NaN controls reported nan_operation" and returns 0, as it does
with `-O2` in place of `-O0`. Observed with `-O0`: six "VIOLATION:" lines, then "VIOLATION: 48 of 48
operations with a signaling NaN operand were not reported as invalid_operation (FLT_EVAL_METHOD is
0)", exit status 1.
