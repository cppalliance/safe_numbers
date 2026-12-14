# Adversarial review: status log

## 2026-12-11: Phase 0a, contract (extract)

- Tripwire: there was no baseline, so one was recorded at the start (the library had no uncommitted changes). It was clean before the phase and clean after.
- Agents spawned: `sn-contract` (Mode: extract). Finished.
- Results:
  - `review/spec/CONTRACT.md`: 183 clauses (153 DOC, 5 DERIVED, 25 OPEN).
  - `review/spec/OPEN_QUESTIONS.md`: 20 questions (Q-01 to Q-20), all unanswered.
  - `review/spec/DISCREPANCIES.md`: 32 entries (D-01 to D-32).
  - The probes ran only on GCC 16.2 and Apple Clang 21 (arm64), with BOOST_ROOT=/Users/mattborland/Documents/boost. x87, -m32 and MSVC were not observed.
  - Format change: clause headers use `### C.X.Y.n: title` (ASCII colon instead of the PLAN 10.1 dash).
- Next: Matt answers OPEN_QUESTIONS.md inline, then `/sn-review answers`. Hunting is blocked until then.

## 2026-12-11: Phase 0a, contract (answers)

- Tripwire: clean before and after.
- Agents spawned: `sn-contract` (Mode: answers). Finished.
- Results:
  - All 20 questions are answered by Matt and folded in. None is unanswered. No new questions were added.
  - `CONTRACT.md`: 183 clauses, ids unchanged (130 DOC, 4 DERIVED, 26 ANSWERED, 23 DOC; ANSWERED, 0 OPEN).
  - `DISCREPANCIES.md`: 32 entries, 23 of them with an `After answers` line.
  - PLAN overrides recorded in CONTRACT section 0 (PLAN itself is unchanged): Q-01 (shl error = bit_width formula, overrides 2.1), Q-03 (same contraction on both sides, changes 2.3), Q-09 (rejections are checked by whole-TU compiles, overrides 2.6), Q-02 (fast-math is out of contract).
  - Readings for Matt to confirm: Q-06 (applied to float out-of-range too), Q-14 (shl<widen> result type not settled), Q-15, Q-17 (throw required only for default types), Q-19 (recorded as a feature gap, outside the hunt).
  - Backups and fold scripts: `review/scratch/contract/`.
- Next: `/sn-review harness`. The spec no longer blocks hunting.

## 2026-12-11: Phase 0b, harness

- Tripwire: clean before and after.
- Agents spawned: `sn-harness`. Finished (about 2.7 h wall time, 245 tool uses).
- Results:
  - Selftest re-run by the orchestrator: `sh review/harness/selftest/run.sh` exit 0, `SELFTEST: PASS` (29 checks on gcc-O2 and clang-O2).
  - Configs ok (10): gcc-O0, gcc-O2, gcc-ubsan, clang-O0, clang-O2, clang-ubsan, clang-asan, gcc-ca, simd-array, clang-fuzz. Limited: gcc-noexcept (sn-matrix skips it unless named). Not available: gcc-m32, gcc-x87, gcc16-cxx26 (std::simd is x86-only in libstdc++ 16, so C.SIMD.BACKEND.1 cannot run here).
  - Exhaustive sweeps (u8, i8, u16, i16; gcc-O2 and clang-O2): no mismatches.
  - HX-01 (proposed S1): bounded to narrower-basis bounded conversion truncates instead of throwing (C.BOUNDED.CONV.2).
  - HX-02 (proposed S2): failed integer from_chars overwrites the output with 0 (C.CHARCONV.FROM.3).
  - HX-03 (proposed S3, SPEC-GAP): arithmetic operators do not compile with -fno-exceptions.
  - Fuzz note for hunters: set `SN_FUZZ_SKIP=C.BOUNDED.CONV.2` (conversions) and `SN_FUZZ_SKIP=C.CHARCONV.FROM.3` (charconv).
- Next: `/sn-review pilot`. Preconditions met.

## 2026-12-11: Phase 1, pilot

- Preconditions: CONTRACT.md present with 20 of 20 questions answered; `sh review/harness/selftest/run.sh` exit 0 (SELFTEST: PASS); tripwire clean.
- Tripwire: clean before and after.
- Agents spawned (in parallel, 17:25): `sn-hunter` L06-F3, L04-F1, L01-F1. All three finished with a hunt log in `review/hunts/`. None hit the turn cap.
- Results (12 findings filed, each with claim.md, repro.cpp, run.sh):
  - L01-F1 (29 min, 64 tool uses, 304k tokens): 5 findings. S1: L01-F1-01 (8-bit stream extraction truncates out-of-range input), L01-F1-02 (negative input into unsigned wraps), L01-F1-03 (wide extraction into u128/i128 accepts non-digits; upstream int128). S2: L01-F1-06 (failed float from_chars overwrites output; related HX-02). S3: L01-F1-04 (constexpr to_chars base 2 fails on Clang; upstream charconv). Id -05 withdrawn as a duplicate of L06-F3-01. Stopped at the F1 cap.
  - L06-F3 (46 min, 96 tool uses, 409k tokens): 5 findings. S1: L06-F3-01 (operator>> reads an uninitialized temporary), L06-F3-02 (bounded_int to float range test is UB), L06-F3-03 (bit_ceil/bit_floor on bounded_uint return 0 or terminate), L06-F3-04 (bounded_float double to float conversion skips target bounds; related HX-01). S2: L06-F3-05 (div_ceil/next_multiple_of on bounded_uint terminate; related D-15). No out-of-domain bounded object was produced, so the deleted-check demo was not built.
  - L04-F1 (109 min, 208 tool uses, 586k tokens): 2 findings, no F1. S2: L04-F1-02 (non-throwing float policies are not constant expressions for non-finite results). S3: L04-F1-03 (compile assert fires on handler-type division by constant zero). Id -01 withdrawn as a duplicate of L01-F1-04. Used local Docker x86-64 and i386 containers outside sn-matrix: 0 mismatches.
- Proposed severities: 7 S1, 3 S2, 2 S3. Two cross-hunter duplicates were caught by the hunters themselves.
- Unfiled leads recorded in hunt logs for later lanes: L01-F2/F4 (from_chars into bounded throws domain_error; u128/i128 reject "+5" and some format specs), L03 (static_cast<float>(i64) UB, D-04), L10 (bounded types convert to bool and char types).
- Next: `/sn-review validate` (12 pilot findings plus HX-01..03 have no verdict).

## 2026-12-12: Phase 2, validate (pilot findings and HX)

- Tripwire: clean before the phase, between waves, and after.
- Agents spawned: 15 `sn-validator`, in waves of 6, 6 and 3, each with the blind prompt only. All finished with a verdict file. None failed or hit the turn cap.
- Results (verdict, class, validator severity):
  - HX-01: CONFIRMED soundness S1 (bounded to narrower-basis bounded truncates; also accepted in constant evaluation).
  - HX-02: CONFIRMED invariant S2 (failed integer from_chars zeroes the output).
  - HX-03: CONFIRMED api S3 (-fno-exceptions build fails; drops to doc S4 if -fno-exceptions is declared unsupported).
  - L01-F1-01: CONFIRMED soundness S1 (8-bit stream extraction truncates).
  - L01-F1-02: CONFIRMED soundness S1 (whitespace-prefixed minus wraps into unsigned).
  - L01-F1-03: CONFIRMED soundness S1 (wide u128/i128 extraction accepts non-digits; upstream int128).
  - L01-F1-04: CONFIRMED api S3 (Clang rejects constexpr base-2 to_chars for top-bit values; upstream charconv).
  - L01-F1-06: CONFIRMED invariant S2 (failed float from_chars zeroes the output).
  - L04-F1-02: SPEC-AMBIGUITY doc S4 (non-throwing float policies mirror the compilers' raw constant folding).
  - L04-F1-03: CONFIRMED diagnostics S3 (compile assert fires on signed handler-type division by constant zero).
  - L06-F3-01: CONFIRMED ub S1 (operator>> reads an uninitialized temporary; S2 if only observable behavior counts).
  - L06-F3-02: CONFIRMED ub S1 (bounded_int to float range test casts FLT_MAX to long long).
  - L06-F3-03: CONFIRMED soundness S1 (bounded bit_ceil returns 0; out-of-domain results terminate inside noexcept).
  - L06-F3-04: CONFIRMED soundness S1 (bounded_float double to float gives infinity for finite input).
  - L06-F3-05: CONFIRMED completeness S2 (div_ceil/next_multiple_of terminate on bounded_uint with Min >= 1).
- Totals: 14 CONFIRMED, 1 SPEC-AMBIGUITY, 0 NOT-REPRODUCED. Severity: 8 S1, 3 S2, 3 S3, 1 S4. needs-msvc-confirmation: none.
- Per lane, confirmed / not-reproduced: HX 3/0, L01 5/0, L04 1/0 (plus 1 SPEC-AMBIGUITY), L06 5/0.
- Checks: every verdict has `review/verdicts/<id>/min.cpp`. The L01-F1-03 verdict independently confirms `upstream: int128`.
- Pilot gate (PLAN 6.3): 12 pilot findings gave 11 CONFIRMED, 1 SPEC-AMBIGUITY, 0 NOT-REPRODUCED. Validator severity matched the proposed severity on 14 of 15 (L04-F1-02: S2 proposed, S4 given). Validator cost about 1.5M tokens in total, 6 to 15 min each, about 40 min wall time over the three waves.
- Decisions for Matt that would change a verdict or severity (each verdict file has a "what would change" section):
  - HX-03: is -fno-exceptions supported? If not, doc S4.
  - L06-F3-01: does an uninitialized read count as UB for S1? If not, completeness S2.
  - L04-F1-02: should non-throwing float policies be constant expressions for non-finite results?
  - L06-F3-03: is the bit.adoc:44 precondition also meant for bounded_uint? If so, the returned-0 rows are INTENDED and the finding becomes S2.
  - L06-F3-04: does an infinite target bound opt in to infinities from any source? If so, rows 4 and 5 become doc S4.
  - Lower stakes: L01-F1-03 (are wide streams supported?), L01-F1-06 (Q-06 for float underflow), L06-F3-05 (are div_ceil/next_multiple_of meant for bounded_uint with Min > 0?).
- Next: `/sn-review hunt all` (22 hunters remaining in PLAN 9), or `/sn-review triage` first.

## 2026-12-12: Phase 1, hunt all (started)

- Preconditions: CONTRACT.md with 20 of 20 questions answered; `sh review/harness/selftest/run.sh` exit 0 (SELFTEST: PASS, re-run today); tripwire clean.
- Queue: the 22 PLAN 9 hunters with no hunt log. Same-lane hunters are spread across waves so each wave sees the findings of the earlier ones.
  - Wave 1: L01-F2, L02-F1, L04-F2, L06-F1, L03-F1, L05-F1
  - Wave 2: L01-F3, L02-F2, L04-F3, L06-F2, L03-F4, L05-F2
  - Wave 3: L02-F3, L07-F1, L08-F1, L12-F1, L09-F1, L10-F4
  - Wave 4: L07-F2, L08-F3, L12-F2, L11-F4
- Known-findings lists: built from each claim's `lane:` field, refreshed before every wave. Findings filed under another lane whose root cause sits in this lane's files are also listed, marked "(filed under Lxx)". Pilot leads from the hunt logs are not added to prompts.

## 2026-12-12: Phase 1, hunt wave 1 of 4

- Tripwire: clean before and after.
- Agents spawned (in parallel): `sn-hunter` L01-F2, L02-F1, L04-F2, L06-F1, L03-F1, L05-F1. All six finished with a hunt log. None failed or hit the turn cap.
- Results (22 findings filed; proposed severities 8 S1, 6 S2, 6 S3, 2 S4):
  - L01-F2 (38 min, 93 tool uses, 341k tokens): 6 findings. S1: L01-F2-03 (float to_chars writes past last; upstream charconv), L01-F2-05 (hex from_chars scales by powers of 10; upstream charconv). S2: L01-F2-01 (from_chars into bounded throws), L01-F2-02 (operator>> into bounded excluding 0 throws), L01-F2-04 (float to_chars spurious value_too_large; upstream charconv), L01-F2-06 (i128/u128 extraction rejects leading plus; upstream int128). Stopped at the F2 cap.
  - L02-F1 (74 min, 154 tool uses, 493k tokens): 4 findings. S1: L02-F1-02 (uniform_int_distribution u128/i128 out of range; upstream random). S3: L02-F1-01 (i128 byteswap and big-endian helpers do not compile), L02-F1-03 (signed bitswap does not compile), L02-F1-04 (u128{-1} and u128{3.9} compile). About 214M oracle cases per config: no wrong value in 128-bit operators.
  - L04-F2 (83 min, 165 tool uses, 549k tokens): 4 findings. S1: L04-F2-03 (shl widen reaches UNREACHABLE), L04-F2-04 (shr widen compiles and reaches UNREACHABLE). S4: L04-F2-01 (div-by-zero message differs constexpr vs runtime), L04-F2-02 (cmath message differs). Stopped at the cap.
  - L06-F1 (69 min, 130 tool uses, 407k tokens): 2 findings. S1: L06-F1-02 (uniform_int_distribution on bounded out of range; same root cause as L02-F1-02). S3: L06-F1-01 (safe integer types rejected as bounds). Bounded arithmetic over 423 bound shapes clean.
  - L03-F1 (58 min, 100 tool uses, 350k tokens): 5 findings. S1: L03-F1-01 (_u128/_i128 literals wrong for hex, binary, separators), L03-F1-03 (scalar i64 to float range test is UB; related L06-F3-02). S2: L03-F1-02 (GCC wraps literal tokens >= 2^64). S3: L03-F1-04 (bounded_float constructible from non-basis types), L03-F1-05 (bounded_uint/int from bool).
  - L05-F1 (83 min, 141 tool uses, 435k tokens): 1 finding. S2: L05-F1-01 (Windows intrinsic i64 multiply passes 0 to handler; needs-msvc-confirmation; repro forces the branch via the config.hpp include guard). Host policy matrix clean.
- Cross-hunter overlaps for triage: L02-F1-02 and L06-F1-02 (one Boost.Random root cause); L03-F1-03 and L06-F3-02 (float range test).

## 2026-12-12: Phase 1, hunt wave 2 of 4

- Tripwire: clean before and after.
- Agents spawned (in parallel): `sn-hunter` L01-F3, L02-F2, L04-F3, L06-F2, L03-F4, L05-F2. All six finished with a hunt log. None failed or hit the turn cap.
- Results (21 findings filed; proposed severities 3 S1, 5 S2, 13 S3):
  - L01-F3 (43 min, 116 tool uses, 367k tokens): 4 findings. S1: L01-F3-02 (hex to_chars prints negative subnormals as another number; upstream charconv). S2: L01-F3-01 (format width >= 2^31 is signed overflow; upstream int128). S3: L01-F3-03 (float to_chars precision near INT_MAX overflows; upstream charconv), L01-F3-04 (std::format of u128/i128 rejects L, dynamic width, c; upstream int128; same root cause as L02-F2-02).
  - L02-F2 (45 min, 134 tool uses, 460k tokens): 4 findings. S2: L02-F2-03 (u128/i128 extraction sets badbit mid-stream; upstream int128). S3: L02-F2-01 (compile assert misses 128-bit cases; same root cause as L05-F2-02), L02-F2-02 (std::format L and dynamic width on 128-bit), L02-F2-04 (compile assert rejects guarded 128-bit code). 128-bit operator errors, messages and noexcept clean.
  - L04-F3 (51 min, 134 tool uses, 517k tokens): 2 findings. S1: L04-F3-01 (gcd/lcm run std::gcd/std::lcm outside preconditions; MIN operand is UB), L04-F3-02 (rotl/rotr with INT_MIN count is signed overflow; upstream core, int128). Both in L09 files. Strong guarantee checks clean.
  - L06-F2 (61 min, 113 tool uses, 405k tokens): 1 finding. S3: L06-F2-01 (compile assert fires on runtime bounded operations proven to fail by the domain). Two spec questions in the hunt log (bounded_float with an infinite bound; divisor proven 0 from a range).
  - L03-F4 (54 min, 116 tool uses, 375k tokens): 5 findings. S2: L03-F4-05 (Clang: _BitInt target skips range test; off-framing F1). S3: L03-F4-01 (static_cast between safe types does not compile; doc examples rejected), L03-F4-02 (safe types convert to bool, char types, floats), L03-F4-03 (byte round trip does not compile), L03-F4-04 (C++23 numeric_limits lacks has_denorm).
  - L05-F2 (62 min, 124 tool uses, 495k tokens): 5 findings. S2: L05-F2-03 (Clang shared library with diagnosed op links, then dies at runtime), L05-F2-05 (abs_diff, div_ceil, next_multiple_of call std::terminate; related L06-F3-05). S3: L05-F2-01 (compile assert fires under a dominating comparison), L05-F2-02 (128-bit not diagnosed), L05-F2-04 (GCC 16 ASan: abs_diff build error).
- Cross-hunter overlaps for triage: L01-F3-04 and L02-F2-02 (one int128 format root cause); L02-F2-01 and L05-F2-02 (128-bit compile assert gap); L05-F2-05 and L06-F3-05 (terminate in utilities); L02-F2-04, L05-F2-01, L06-F2-01 (compile assert false positives, same mechanism).
- Compile-time-check findings now total 8 (L04-F1-03, L02-F2-01, L02-F2-04, L05-F2-01..04, L06-F2-01); they will be listed for L11-F4 in wave 4.

## 2026-12-12: Config change, advisor disabled for hunters and validators

- Cause: `advisorModel: fable` in the user settings gives every subagent the advisor tool, and each call sends the agent's whole transcript to Fable. Before this change: 39 agents, 86 advisor calls, about 16.4M Fable input and 1.3M output tokens. The `tools:` allowlists did not exclude it.
- Change (by Matt's request): `disallowedTools: advisor` added to the front matter of `.claude/agents/sn-hunter.md` and `.claude/agents/sn-validator.md`. Library files untouched.
- Not yet verified: agent definitions load at Claude Code startup (a new agent file was not found mid-session), so the change applies after a restart. Probe agent `.claude/agents/sn-advisor-probe.md` (temporary) checks it; delete it after use.
- Wave 3 hunters L07-F1, L08-F1, L09-F1 were spawned before the change and still have the advisor.
- Wave 4 is on hold. Matt starts it: `/sn-review hunt L07-F2,L08-F3,L12-F2,L11-F4`.

## 2026-12-12: Phase 1, hunt wave 3 of 4

- Tripwire: clean before and after.
- Agents spawned (in parallel): `sn-hunter` L02-F3, L07-F1, L08-F1, L12-F1, L09-F1, L10-F4. All six finished with a hunt log. None failed or hit the turn cap. All six were spawned before the advisor change and still had the advisor.
- Results (15 findings filed; proposed severities 1 S1, 6 S2, 8 S3; 73 findings in total):
  - L02-F3 (59 min, 163 tool uses, 494k tokens): 1 finding. S3: L02-F3-01 (Clang 18 on Linux aarch64: i128 multiplication does not link, __muloti4; s390x does not compile; reproduces only through `linux-aarch64.sh` in the local Docker image, host sn-matrix passes). No UB in 128-bit paths.
  - L07-F1 (81 min, 114 tool uses, 419k tokens): 2 findings. S1: L07-F1-01 (lround, llround, lrint, llrint return INT64_MAX/MIN with no error). S2: L07-F1-02 (_f32/_f64 literals round twice; SPEC-GAP; cluster with the L03-F1 spec question).
  - L08-F1 (93 min, 161 tool uses, 489k tokens): 3 findings. S2: L08-F1-02 (Apple Clang 21 -O1/-O2: simd min, max, select give -0.0 for +0.0 with a constant operand; compiler-induced), L08-F1-03 (partial_load/partial_store use N lanes when the size type cannot represent N). S3: L08-F1-01 (GCC 16 c++26 std::simd backend: simd.hpp does not compile; via Docker gcc:16). About 1.5G lane-vs-scalar cases clean.
  - L12-F1 (58 min, 100 tool uses, 451k tokens): 2 findings. S2: L12-F1-01 (with DAZ, finite / subnormal reported as divide_by_zero), L12-F1-02 (Intel bit-level is_true_zero branch reaches UNREACHABLE with DAZ; needs-icx-confirmation; branch forced by macro). WhyML vs C++ alignment clean on 17.5M integer and about 4.2G float cases.
  - L09-F1 (69 min, 135 tool uses, 394k tokens): 3 findings. S2: L09-F1-02 (div_ceil(a, 0) on handler type returns handler value + 1; SPEC-GAP). S3: L09-F1-01 (div_ceil/next_multiple_of do not compile for signed types), L09-F1-03 (compile assert on handler div_ceil by constant zero; related L04-F1-03). Utility and shift sweeps clean.
  - L10-F4 (56 min, 106 tool uses, 446k tokens): 4 findings, all S3. L10-F4-01 (bounded_int accepts float bounds), L10-F4-02 (arithmetic compound assignment rejects implicitly convertible operands), L10-F4-03 (uniform_int_distribution lacks result_type), L10-F4-04 (headers break under windows.h min/max macros). Type-system boundary held on about 5300 cases.
- Harness reliability note for Matt and triage (from L07-F1, not a library finding): GCC 14 to 16 at -O2 miscompile several float comparisons of the same operands in one function (a NaN operand reads as equivalent); bare float and double do the same. Float comparison sweeps built that way are unreliable in GCC -O2 configs. Reproducer without the library: `review/scratch/L07-F1/gcc_bare_spaceship.cpp`.
- Wave 4 not started (on hold for Matt).

## 2026-12-12: Advisor probe result

- The `sn-advisor-probe` agent type appeared mid-session after a delay, so agent definitions do reload without a restart.
- Probe (front matter `tools: Read, Grep, Glob, Write, Bash` and `disallowedTools: advisor`, model claude-mythos-5-2) still listed the advisor, and a forced call succeeded: the transcript shows one advisor server_tool_use answered by claude-fable-5-2.
- Conclusion: `disallowedTools: advisor` does not remove the advisor. The `disallowedTools` lines in `sn-hunter.md` and `sn-validator.md` have no effect. The advisor follows the `advisorModel` setting.
- Probe file kept for a retest after any settings change. Wave 4 still on hold for Matt.

## 2026-12-12: Phase 1, hunt wave 4 of 4 (started)

- Started by Matt: `/sn-review hunt L07-F2,L08-F3,L12-F2,L11-F4`.
- Preconditions: 20 of 20 questions answered; selftest exit 0 (SELFTEST: PASS, re-run); tripwire clean. None of the four ids had a hunt log, so no `-rN` suffix.
- Agents spawned (in parallel, one wave of 4): `sn-hunter` L07-F2, L08-F3, L12-F2, L11-F4.
- Known-findings lists: L07 9 (2 own, 7 filed under L12, L04, L06, L03, L10), L08 3, L12 9 (2 own, 7 filed under L04, L05, L02, L10), L11 9 (all filed under L02, L04, L05, L06, L09).
- Advisor: `advisorModel: fable` is still set in the user settings, so these four hunters have the advisor (the `disallowedTools` line has no effect; see the probe entry above).

## 2026-12-12: Phase 1, hunt wave 4 of 4

- Tripwire: clean before and after. `git status` shows only the untracked `.claude/`, `install.sh` and `review/`. A stray `default.profraw` from an L11-F4 Clang coverage run appeared in the repo root during the wave; L11-F4 removed it.
- Agents spawned (in parallel): `sn-hunter` L07-F2, L08-F3, L12-F2, L11-F4. All four finished with a hunt log. None failed or hit the turn cap. All four had the advisor (`advisorModel: fable`).
- Results (10 findings filed; proposed severities 0 S1, 4 S2, 4 S3, 2 S4; 83 findings in total):
  - L07-F2 (62 min, 131 tool uses, 454k tokens): 2 findings. S2: L07-F2-02 (f32 pow at the overflow frontier returns FLT_MAX in constant evaluation, throws at runtime; GCC only; hunter says C.CMATH.VALUE.2 is self-contradictory at the frontier, so SPEC-AMBIGUITY is plausible). S4: L07-F2-01 (isinf, isfinite, isnormal raise FE_INVALID for a NaN argument; SPEC-GAP). Unfiled lead N1 is the same as L12-F2-01.
  - L08-F3 (80 min, 122 tool uses, 492k tokens): 2 findings. S2: L08-F3-01 (simd::vec has one mangled name but a different layout per backend and ISA flags; mixed-flag units link silently and give wrong lanes; SPEC-GAP, ub; needs Docker gcc:16). S3: L08-F3-02 (vec comparisons reject std::reference_wrapper operands; related L10-F4-02). Spec question not filed: `requires { os << vec; }` is a hard error.
  - L12-F2 (83 min, 160 tool uses, 471k tokens): 2 findings, both container-only. S2: L12-F2-01 (i686 SSE2 -O0: signaling NaN operand reported as nan_operation; alpine-i386). S2: L12-F2-02 (off-framing F1; Clang 19 ARMv7 -O2: simd f32 lanes flush subnormals; plain float code lowers the same way, so library defect versus documented limit is for the validator; alpine-arm32). Host: 41M-case integer message sweep and 23 float build modes clean.
  - L11-F4 (107 min, 166 tool uses, 498k tokens): 4 findings. S3: L11-F4-01 (Clang never diagnoses constant MIN / -1 or MIN % -1), L11-F4-02 (GCC -O2 misses constant violations in try blocks; -Os/-Oz/-Og lose more), L11-F4-03 (GCC 13.3 misses signed + and -; GCC 11/12 miss more; aarch64 container only). S4: L11-F4-04 (Clang diagnostic names only a library line; SPEC-GAP). Unfiled lead: "generated code is identical" (compile_time_checks.adoc:78) is false at -O2/-O3.
- Cross-hunter overlaps for triage: L08-F3-02 and L10-F4-02 (implicitly convertible operands); L12-F2-02 and L08-F1-02 (compiler lowering of SIMD float lanes); L11-F4-01..04 join the compile-assert cluster (now 13 findings).
- Container-only reproducers in this wave: L08-F3-01 (gcc:16), L12-F2-01 (alpine-i386), L12-F2-02 (alpine-arm32), L11-F4-03 (linux-aarch64.sh). Host sn-matrix passes for the container steps of these.
- Allocation: all 25 PLAN 9 hunters now have a hunt log. 83 findings filed, 15 with a verdict, 68 without.
- Next: `/sn-review validate` (68 findings, about 12 waves of 6).

## 2026-12-14: Phase 2, validate (waves 1 to 4 findings; started)

- Started by Matt: `/sn-review validate`. Matt disabled the advisor first (`/advisor`); `advisorModel` is no longer in the user settings, so these validators should not have it.
- Tripwire: clean before the phase.
- Queue: 68 findings with no verdict (everything filed in hunt waves 1 to 4). 12 waves of 6 in id order, the last with 2. Each validator gets the blind prompt only.
- Wave 1 (L01-F2-01..06): 6 verdicts, tripwire clean. CONFIRMED: -01 completeness S2, -02 completeness S2, -03 ub S1 (upstream charconv), -04 completeness S2 (upstream charconv), -05 soundness S1 (upstream charconv). SPEC-AMBIGUITY: -06 (Boost.Int128 documents rejecting a leading plus). 3 to 8 min each, 65k to 116k tokens.
- Wave 2 (L01-F3-01..04, L02-F1-01..02): 6 verdicts, all CONFIRMED, tripwire clean. -F3-01 ub S3 (upstream int128; hunter S2), -F3-02 soundness S2 (upstream charconv; hunter S1), -F3-03 ub S3 (upstream charconv; needs a buffer of 2 GiB or more), -F3-04 api S3 (upstream int128), L02-F1-01 api S3, L02-F1-02 soundness S1 (upstream Boost.Random). 4 to 10 min each, 73k to 128k tokens.
- Wave 3 (L02-F1-03..04, L02-F2-01..04): 6 verdicts, tripwire clean. CONFIRMED: L02-F1-03 api S3, L02-F2-01 diagnostics S3, L02-F2-02 api S3 (upstream int128; same root cause as L01-F3-04), L02-F2-03 completeness S2 (upstream int128), L02-F2-04 diagnostics S3. SPEC-AMBIGUITY: L02-F1-04 (no clause requires brace rejection; the Q-04 premise is false for u128/i128). 4 to 16 min each, 73k to 113k tokens.
- Wave 4 (L02-F3-01, L03-F1-01..05): 6 verdicts, tripwire clean. CONFIRMED: L03-F1-01 soundness S1 (_u128/_i128 literals; in literals.hpp, not upstream), L03-F1-02 soundness S2 (GCC only; GCC warns with default flags), L03-F1-03 ub S1 (also on x86_64 Linux at -O0), L03-F1-05 api S3. SPEC-AMBIGUITY: L02-F3-01 (is Clang on Linux aarch64 with libgcc supported?), L03-F1-04 (which constructor rule governs bounded_float?). 5 to 16 min each, 71k to 141k tokens.
- Wave 5 (L03-F4-01..05, L04-F2-01): 6 verdicts, tripwire clean. CONFIRMED: L03-F4-01 api S3 (confirms D-03 / Q-17 gap), L03-F4-02 api S3, L03-F4-04 api S3 (omission looks deliberate; doc S4 if ruled intended), L03-F4-05 api S3 (Clang with libc++ only; hunter S2 soundness), L04-F2-01 doc S4 (hunter diagnostics). SPEC-AMBIGUITY: L03-F4-03 (is a direct std::array or mutable span argument meant to work?). 6 to 10 min each, 74k to 97k tokens.
- Wave 6 (L04-F2-02..04, L04-F3-01..02, L05-F1-01): 6 verdicts, tripwire clean. CONFIRMED: L04-F2-03 ub S1 (shl widen), L04-F2-04 api S3 (hunter ub S1; S1 if "valid user code" means anything accepted without a diagnostic), L04-F3-01 ub S1 (gcd/lcm), L04-F3-02 ub S1 (rotl/rotr), L05-F1-01 soundness S2 (needs-msvc-confirmation: true; forced branch only). UNINTERESTING: L04-F2-02 (cmath message differs only against a DERIVED line; deliberate in code; tiny reach). 4 to 13 min each, 77k to 135k tokens.
- Wave 7 (L05-F2-01..05, L06-F1-01): 6 verdicts, all CONFIRMED, tripwire clean. L05-F2-01 diagnostics S3, L05-F2-02 diagnostics S3 (same gap as L02-F2-01), L05-F2-03 completeness S2, L05-F2-04 diagnostics S3 (wider than claimed: GCC 15 and 16, division and addition guards too), L05-F2-05 completeness S2 (clusters with L06-F3-05), L06-F1-01 api S3. 3 to 21 min each, 68k to 130k tokens.
- Wave 8 (L06-F1-02, L06-F2-01, L07-F1-01..02, L07-F2-01..02): 6 verdicts, tripwire clean. CONFIRMED: L06-F1-02 soundness S1 (upstream Boost.Random; same root cause as L02-F1-02, the bounded-specific part alone is S2), L06-F2-01 diagnostics S3, L07-F1-01 soundness S1 (lround family; positive input gives INT64_MIN on x86-64). SPEC-AMBIGUITY: L07-F1-02 (must X_f64 equal f64{X}?), L07-F2-01 (are FP status flags in the contract?), L07-F2-02 (Q-13 tolerance vs the error rule at the pow frontier). 3 to 9 min each, 73k to 122k tokens.
- Wave 9 (L08-F1-01..03, L08-F3-01..02, L09-F1-01): 6 verdicts, tripwire clean. CONFIRMED: L08-F1-01 api S3, L08-F1-03 ub S1 (hunter S2; ASan overrun in partial_store), L09-F1-01 api S3. SPEC-AMBIGUITY: L08-F3-01 ub S3 (mixed-flag builds not addressed), L08-F3-02 api S3 (one wrapped vec operand rejected, two accepted). UNINTERESTING: L08-F1-02 (Apple clang 21 arm64 miscompiles bare float select; CONFIRMED S2 if the sign-of-zero rule must hold against compiler lowering). 4 to 19 min each, 61k to 176k tokens.
- Wave 10 (L09-F1-02..03, L10-F4-01..04): 6 verdicts, tripwire clean. CONFIRMED: L10-F4-01 api S3. SPEC-AMBIGUITY: L09-F1-02 doc S4 (is a utility one "operation" for the handler?), L09-F1-03 diagnostics S4 (div_ceil row vs the handler exemption in policies.adoc), L10-F4-02 api S3 (compound assignment with wrapper operands; only a DERIVED clause), L10-F4-03 api S3 (must the distribution meet Random Distribution requirements?), L10-F4-04 api S3 (min/max macros; needs-msvc-confirmation: true; GCC/libstdc++ builds in the realistic include order). Note: the L10-F4-02 verdict's severity line carries an inline comment after "S3". 4 to 9 min each, 71k to 104k tokens.
- Wave 11 (L11-F4-01..04, L12-F1-01..02): 6 verdicts, all CONFIRMED, tripwire clean. L11-F4-01 diagnostics S3 (Clang never emits the MIN / -1 check: __builtin_constant_p of a numeric_limits call), L11-F4-02 diagnostics S3 (GCC 16 -O2/-O3; the page's BOOST_TEST_THROWS written twice builds), L11-F4-03 diagnostics S3 (GCC 13.3 on aarch64 and x86_64; GCC 11/12 miss more; two mechanisms), L11-F4-04 doc S4, L12-F1-01 completeness S2, L12-F1-02 ub S1 (confirmed with real icpx 2026.1 from a local image under Rosetta; also checked_float_multiplication). 6 to 19 min each, 87k to 158k tokens.
- Wave 12 (L12-F2-01..02): 2 verdicts, tripwire clean. CONFIRMED: L12-F2-01 completeness S2 (i686 container). SPEC-AMBIGUITY: L12-F2-02 doc S4 (ARMv7 Clang NEON flush; bare float code flushes the same way, so Q-03 excludes it unless 32-bit ARM lanes are ruled in contract). 12 and 19 min, 123k and 142k tokens.

## 2026-12-14: Phase 2, validate (waves 1 to 4 findings; done)

- Tripwire: clean before the phase, after every wave, and after. `git status` shows only the untracked `.claude/`, `install.sh` and `review/`.
- Agents spawned: 68 `sn-validator`, 12 waves (11 of 6, 1 of 2), blind prompt only. All finished with a verdict file and a `min.cpp`. None failed or hit the turn cap. 3 to 21 min each, 61k to 176k tokens; about 6.8M tokens in total.
- This phase: 50 CONFIRMED (12 S1, 11 S2, 25 S3, 2 S4), 16 SPEC-AMBIGUITY, 2 UNINTERESTING, 0 NOT-REPRODUCED, 0 INTENDED. needs-msvc-confirmation: L05-F1-01, L10-F4-04.
- Whole review (83 findings, all with a verdict): 64 CONFIRMED (20 S1, 14 S2, 28 S3, 2 S4), 17 SPEC-AMBIGUITY, 2 UNINTERESTING, 0 NOT-REPRODUCED.
- Per lane, confirmed / total (no lane has a NOT-REPRODUCED): HX 3/3, L01 14/15, L02 7/9, L03 8/10, L04 6/8, L05 6/6, L06 8/8, L07 1/4, L08 2/5, L09 1/3, L10 1/4, L11 4/4, L12 3/4.
- Validator severity changes from the hunter's proposal (this phase): down L01-F3-01 (S2 to S3), L01-F3-02 (S1 to S2), L03-F4-05 (S2 to S3), L04-F2-04 (S1 to S3); up L08-F1-03 (S2 to S1).
- Contract premises found false by validators (affect answered questions):
  - Q-06: "no test pins either option" is false; test/test_unsigned_bounded_charconv.cpp:322-370 and test/test_signed_bounded_charconv.cpp:342-406 assert the throw (L01-F2-01).
  - Q-04: the "Unchanged: ill-formed by the narrowing rule" premise is false for u128/i128 (L02-F1-04).
- Spec questions raised by the SPEC-AMBIGUITY verdicts (each verdict file states what would change it): L01-F2-06 (u128/i128 leading plus), L02-F1-04 (brace rejection at 128 bits), L02-F3-01 (Clang on Linux aarch64 with libgcc supported?), L03-F1-04 (bounded_float constructor rule), L03-F4-03 (std::array / mutable span into from_*_bytes), L07-F1-02 (X_f64 == f64{X}?), L07-F2-01 (FP status flags in contract?), L07-F2-02 (Q-13 vs error rule at the pow frontier), L08-F3-01 (mixed-flag SIMD builds), L08-F3-02 (vec comparisons with reference_wrapper), L09-F1-02 (is a utility one handler "operation"?), L09-F1-03 (div_ceil compile assert vs handler exemption), L10-F4-02 (compound assignment with wrapper operands), L10-F4-03 (Random Distribution requirements), L10-F4-04 (min/max macros), L12-F2-02 (ARMv7 NEON lanes in contract?).
- Upstream: charconv L01-F2-03, -04, -05, L01-F3-02, -03; int128 L01-F3-01, -04, L02-F2-02, -03; Boost.Random L02-F1-02, L06-F1-02 (PLAN 1 names only int128 and charconv).
- Next: `/sn-review triage`.

## 2026-12-14: Scope decision, upstream libraries

- Matt: include the findings in Boost.Int128, Boost.Charconv and Boost.Random, since he maintains all three.
- Recorded in PLAN section 1 (non-goals note) and PLAN 6.5 (a triage bullet, since sn-triage reads 6.5 but not 1). The PLAN 10.2 front-matter comment now lists `random`. No verdict changes: every affected finding is already CONFIRMED.
- Affected (11): charconv L01-F2-03, L01-F2-04, L01-F2-05, L01-F3-02, L01-F3-03; int128 L01-F3-01, L01-F3-04, L02-F2-02, L02-F2-03; random L02-F1-02, L06-F1-02. Also L01-F1-03 (pilot, upstream int128) and L01-F1-04 (pilot, upstream charconv).
- Tripwire: clean (library untouched).

## 2026-12-14: Cleanup

- Deleted the temporary probe agent `.claude/agents/sn-advisor-probe.md` at Matt's request (`advisorModel` is gone, so no retest is needed).
- Remaining phases use Opus only: `sn-triage` (next) and `sn-design-critic` (optional). Mythos would return only for `/sn-review answers`, re-validation or hunter re-runs.

## 2026-12-14: Phase 3, triage

- Tripwire: clean before and after. Preconditions: 83 findings, all with a verdict.
- Agent spawned: `sn-triage` (Opus). Finished without failing or hitting the turn cap: 53 min, 130 tool uses, 585k tokens.
- Written: `review/triage/CLUSTERS.md` (81 KB, with the per-config build table) and `review/regressions/` (54 tests plus `JAMFILE_SNIPPET.txt`; not run through b2, not merged into `test/`).
- NOT written: `review/REPORT.md`. The harness refused the agent's Write ("Subagents should return findings as text"). The full report text came back in the agent's final message (lines 11 to 686 of the saved tool result). Waiting on Matt to decide how it gets saved; the orchestrator did not write it on the agent's behalf.
- Clusters: 54 (18 S1, 11 S2, 23 S3, 2 S4), covering the 64 CONFIRMED findings. 12 are upstream: Charconv 6, Int128 4, Random 1, Core plus Int128 1.
- Regression tests: 51 of 54 fail today (47 on the host, 4 only in containers: K-14 icpx, K-25 i686 -O0, K-39 GCC 16 c++26, K-48 GCC 13.3). K-23 needs cl.exe. K-53 and K-54 check diagnostic text, which b2 cannot read.
- Top coverage gaps: MSVC never ran; -m32, x87, std::simd and AVX-512 only in ad hoc containers; module and CUDA/SYCL builds never compiled (the device bounded constructor appears to store a rejected value).
- Follow-up (Matt approved): the orchestrator wrote `review/REPORT.md` (676 lines) verbatim from the agent's returned text, with the BEGIN/END markers stripped. ASCII only. Tripwire clean.

## 2026-12-14: Optional, design critique

- Tripwire: clean before and after.
- Agent spawned: `sn-design-critic` (Opus). Finished without failing or hitting the turn cap: 34 min, 132 tool uses, 447k tokens.
- Written: `review/critique/CRITIQUE.md` (713 lines, ASCII only). The agent wrote it itself; the harness did not block it.
- Recommendation: reject as submitted. Conditions for acceptance: close the type boundary (checked safe-to-safe conversions, K-33, K-02, K-01, K-03 to K-06); make the verification, performance and CVE-study claims match the evidence; cut scope (SIMD, random, cmath, compile-time checks, module) and fix the remaining S1s, upstream ones included.
- Follow-up (Matt's request): the orchestrator added `review/regressions/test_review_U-01_bounded_ctor_wider_builtin.cpp` and a Jamfile line under a new "Unvalidated" heading in `JAMFILE_SNIPPET.txt`. Source: the critique's `bounded_uint<0U, 100U>(300)` holds 44. Never hunted or validated, and it asserts the opposite of the Q-04 answer (a) in C.UINT.CTOR.2 and C.BOUNDED.CTOR.1. It builds clean with GCC and Clang (-Wall -Wextra -Wconversion -Wsign-conversion -Werror) and fails 4 of 4 truncation checks today (300, -1, 65636 unsigned; 200 signed). Tripwire clean.
