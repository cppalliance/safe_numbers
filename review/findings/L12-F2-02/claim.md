---
id: L12-F2-02
lane: L12
framing: F1
title: With Clang 19 on 32-bit ARM (ARMv7, NEON) at -O2, lanes of simd::vec<f32, N> take subnormal operands as zero and flush subnormal results to zero in + - *, overflowing_*, comparisons, min and max, with no error (0x1p-149 + 0x1.8p-148 is 0 in the lane and 0x1p-147 for the scalar f32; -0x1.fffffcp-127 == 0x1.fffffcp-127 is true in the mask), while GCC, -O0 and -O1 builds return the scalar result
contract: C.SIMD.RULE.1
class: soundness
proposed-severity: S2
configs-observed: [linux-armv7 clang-O2]
upstream: none   # the lowering comes from the compiler (SLP vectorizer and NEON) and is visible on plain float code too; see Observed
related: L08-F1-02   # same class (the array backend's float lanes lowered by Clang in a non-IEEE way), another mechanism and target
---
## Expected (per contract)

C.SIMD.RULE.1 (DOC, doc/modules/ROOT/pages/simd.adoc:29-31): "Lane `i` of a vector operation
equals the scalar operation of `T` on lane `i` of the operands." It applies to "every operation on
`simd::vec<T, N>`, every policy, both backends".

C.SIMD.FLOAT.2 (DOC, simd.adoc:333-334): "Comparisons are IEEE: a NaN lane compares unequal to
everything, `-0.0 == +0.0`. Lane `i` of `min`, `max`, `clamp` is `std::min`, `std::max`,
`std::clamp` of lane `i`".

C.SIMD.FLOAT.1: `overflowing_add sub mul div` "return the raw lanes", and the clause holds "in the
environment of C.FLOAT.ENV.1" (the default floating-point environment: round to nearest, FTZ and
DAZ not set). The reproducer does not change the floating-point environment.

C.FLOAT.VALUE.1 and C.FLOAT.CLASSIFY.2 fix the scalar side: the scalar `f32` operation returns the
IEEE 754 result, and "a subnormal or zero result from finite operands classifies as `no_error`".

doc/modules/ROOT/pages/overview.adoc:38-42 lists Ubuntu "ARM32v7" among the natively tested targets
and "Clang 13 and later" among the compilers. No doc page states a limit for 32-bit ARM or NEON
(a search of all pages for ARM32, ARMv7, NEON and AArch32 finds only that overview line;
simd.adoc:340-342 documents x87 only).

So for subnormal operands and results a lane of `simd::vec<f32, N>` (and of the `sat_f32` and
handler forms, the `overflowing_*` functions, the comparison masks, `min` and `max`) must be bit for
bit what the scalar `f32` operation returns for that lane, for example
`0x1p-149f + 0x1.8p-148f == 0x1p-147f`.

## Observed

Scope of the evidence: on the review host (darwin-arm64) the reproducer passes in every config
when it is built for the host. No harness config of this host targets 32-bit ARM, so `run.sh`
builds the same TU a second time for ARMv7 in the local image `clion/alpine-arm32/cpp-env:1.0`
(Alpine, armv7l hard float, GCC 14.2.0, Clang 19.1.4; run under QEMU user-mode emulation, not on
ARM hardware) for the four configs gcc-O0, gcc-O2, clang-O0 and clang-O2, with the compiler family
and the optimization level of the config and the compiler's default FPU.

`review/harness/bin/sn-matrix review/findings/L12-F2-02/run.sh`:

| config | host build | ARMv7 build |
|---|---|---|
| gcc-O0 | pass | pass |
| gcc-O2 | pass | pass |
| clang-O0 | pass | pass |
| clang-O2 | pass | VIOLATION: 8496 vector or mask lanes differ from the scalar operation |
| gcc-ubsan, clang-ubsan, clang-asan, gcc-ca, simd-array, clang-fuzz | pass | not run |

The reference of the reproducer is the scalar operator of the same element type, called once per
lane from a function that is not inlined, with operands read through volatile objects. The inputs
are all pairs of 16 patterns (FLT_MIN, subnormals of both signs, both zeros, and ordinary values up
to 2^28), so every exact result is finite; no operation throws and the handler of the handler form
is never called. ARMv7 build with Clang 19.1.4 at `-O2`:

| checked | lanes that differ from the scalar operation |
|---|---|
| `simd::vec<f32, 4>` `+ - *` | 0 of 3072 |
| `simd::vec<f32, 8>` `+ - *` | 1704 of 6144 |
| `simd::vec<f32, 16>` `+ - *` | 3408 of 12288 |
| `simd::vec<f32, 3>` `+ - *` | 0 of 2304 |
| `simd::vec<sat_f32, 4>` `+ - *` | 852 of 3072 |
| `simd::vec<basic_f32<H>, 4>` `+ - *` | 0 of 3072 |
| `overflowing_add`, `overflowing_sub`, `overflowing_mul` on `simd::vec<f32, 4>` (value lanes) | 852 of 3072 |
| `simd::vec<f32, 4>` `==` and `<` (mask lanes) | 0 of 2048 |
| `simd::min`, `simd::max` on `simd::vec<f32, 4>` | 80 of 2048 |
| `simd::vec<f32, 16>` `==` and `<` (mask lanes) | 960 of 8192 |
| `simd::min`, `simd::max` on `simd::vec<f32, 16>` | 640 of 8192 |

Examples from that run (bit pattern and value):

- `simd::vec<f32, 8>` lane 2: `0x00000001 (0x1p-149) + 0x00000003 (0x1.8p-148)`: the vector lane
  is `0x00000000`, the scalar `f32` operation gives `0x00000004 (0x1p-147)`.
- `simd::vec<f32, 8>` lane 1: `0x807fffff (-0x1.fffffcp-127) + 0x00000001 (0x1p-149)`: the vector
  lane is `0x00000000`, the scalar gives `0x807ffffe (-0x1.fffff8p-127)`.
- `simd::vec<f32, 16>` lane 1: `0x807fffff (-0x1.fffffcp-127) == 0x007fffff (0x1.fffffcp-127)`: the
  mask lane is true, the scalar `f32` comparison is false.
- `simd::min` on `simd::vec<f32, 4>` lane 1 of `0x00000001 (0x1p-149)` and `0x80000001 (-0x1p-149)`:
  the vector lane is `0x00000001`, `std::min` of the scalar `f32` values is `0x80000001`.

No error is reported for any of these lanes by either side: the results are finite.

Controls, same image and compiler, through `SN_REPRO_FLAGS=<flags> run.sh clang-O2` (the flags
are appended to the ARMv7 build):

| ARMv7 build | result |
|---|---|
| Clang `-O2 -mfpu=vfpv3-d16` (no NEON) | pass |
| Clang `-O2 -fno-slp-vectorize` | pass |
| Clang `-O1` | pass |
| Clang `-O3` | VIOLATION |
| Clang `-Os` | VIOLATION |
| GCC `-O3 -mfpu=neon` (`SN_REPRO_FLAGS="-O3 -mfpu=neon" run.sh gcc-O2`) | pass |

Compiler dependence, with no library header (`-DSN_BARE_ONLY` compiles only the first part of
`repro.cpp`: four `float` additions on a struct holding `std::array<float, 4>`, against one scalar
addition):

- Clang 19.1.4 `-O2`: "four additions on a struct give 00800000, one scalar addition gives
  00000001" for `0x00800000 + 0x807fffff`, and "give 00000000, one scalar addition gives 00000002"
  for `0x00000001 + 0x00000001`.
- Clang 19.1.4 `-O2 -mfpu=vfpv3-d16`: both forms give 00000001 and 00000002.

Generated code (assembly of the same TU in the same image, `-S`; this part does not depend on
the emulator), counting NEON floating-point instructions on 128-bit `q` registers:

| build | `vadd.f32` / `vsub.f32` / `vmul.f32` on `q` registers | `vceq.f32` / `vcgt.f32` / `vcge.f32` on `q` registers |
|---|---|---|
| Clang `-O2`, `repro.cpp` | 24 | 34 |
| Clang `-O2 -fno-slp-vectorize`, `repro.cpp` | 0 | 0 |
| GCC `-O3 -mfpu=neon`, `repro.cpp` | 0 | 0 |
| Clang `-O2 -DSN_BARE_ONLY` | 1 | 0 |
| Clang `-O2 -DSN_BARE_ONLY -mfpu=vfpv3-d16` | 0 | 0 |
| GCC `-O3 -mfpu=neon -DSN_BARE_ONLY` | 0 | 0 |

With Clang `-O2` the whole body of the bare function `bare_add` is
`vld1.32 {d16, d17}, [r1]`, `vld1.32 {d18, d19}, [r0]`, `vadd.f32 q0, q9, q8`, `bx lr`.

So the lane values come from the compiler: Clang's SLP vectorizer (the difference disappears with
`-fno-slp-vectorize`) emits NEON vector instructions for the lane code, GCC emits scalar VFP
instructions for it, and in every run above the NEON form returned the result for a zero in place
of a subnormal operand and a zero in place of a subnormal result, without any change to the
floating-point environment by the program. The runs were emulated; the instruction selection was
read from the assembly. The array backend expands every lane operation "over the lanes at compile
time, so even at -O2 the optimizers see straight-line code they can vectorize"
(include/boost/safe_numbers/detail/simd/array_backend.hpp:12-15); the lane arithmetic is
include/boost/safe_numbers/detail/simd/float_ops.hpp:37-56 and the finite test :58-64.

Other targets, direct builds of the same `repro.cpp` with the image's compilers (`-O2` and `-O3`,
not harness configs): ppc64le (GCC 13.3.0, Clang 18.1.3), s390x (GCC 13.3.0, also `-march=z14`),
i686 (GCC 14.2.0, Clang 19.1.4) and aarch64 Linux (Clang 18.1.3) print "ok: every vector lane
equals the scalar operation".

Not observed: a lane that is an error lane on one side only. The 16 input patterns of the
reproducer produce finite results on both sides. A separate probe (not part of the reproducer;
`+ - * /` on `simd::vec<basic_f32<H>, N>` for N = 4, 8, 16 with subnormal, zero, maximal and
infinite lanes, same image, Clang `-O2` and `-Os`) showed the same handler calls in the same order
with the same kinds as the scalar loop and no lane that is finite on one side and not finite on the
other; only finite lane values differed. `f64` lanes were not checked (ARMv7 NEON has no
double-precision vectors).

## Reproduce

From the repo root (the ARMv7 step needs Docker and the local image named above; set
`SN_ARM32_IMAGE` to use another ARMv7 image, or `SN_SKIP_ARM32=1` to run the host step only):

    review/findings/L12-F2-02/run.sh clang-O2    # exit 1: VIOLATION from the ARMv7 -O2 build
    review/findings/L12-F2-02/run.sh clang-O0    # exit 0
    review/findings/L12-F2-02/run.sh gcc-O2      # exit 0
    review/harness/bin/sn-matrix review/findings/L12-F2-02/run.sh
    SN_REPRO_FLAGS=-mfpu=vfpv3-d16 review/findings/L12-F2-02/run.sh clang-O2     # exit 0
    SN_REPRO_FLAGS=-fno-slp-vectorize review/findings/L12-F2-02/run.sh clang-O2  # exit 0
    SN_REPRO_FLAGS=-DSN_BARE_ONLY review/findings/L12-F2-02/run.sh clang-O2      # exit 0, prints the BARE lines

Direct check without the harness, with `root` the Boost superproject and `repo` this repository:

    docker run --rm --pull=never --network none -v "$root":"$root":ro -w "$repo" clion/alpine-arm32/cpp-env:1.0 \
      sh -c "clang++ -std=c++20 -O2 -I include -I $root review/findings/L12-F2-02/repro.cpp -o /tmp/r && /tmp/r"

Expected per the contract: "ok: every vector lane equals the scalar operation", exit status 0, as
with `g++` in place of `clang++`. Observed: the "VIOLATION:" lines quoted above, then "VIOLATION:
8496 vector or mask lanes differ from the scalar operation on the same operands", exit status 1.
