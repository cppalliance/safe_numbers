# Boost.SafeNumbers adversarial review: plan

This file is the plan for the review. Every agent reads it. The orchestrator (`/sn-review`) runs it. Section numbers are stable, so agent prompts refer to them, for example "PLAN §7 L06".

---

## 1. Goal and non-goals

**Goal.** Find concrete programs where Boost.SafeNumbers breaks its own contract, and prove each one with an executable reproducer.

Every finding must be one of these:

- a wrong value returned without an error,
- an error where none is due (or the wrong error),
- undefined behavior or a broken type invariant reachable from valid user code,
- an API boundary that admits what the design rejects, or rejects valid code.

**Non-goals.**

- Performance, style and naming.
- MSVC runtime behavior. The MSVC intrinsic branches are read statically, and findings there are marked `needs-msvc-confirmation`.
- CUDA/SYCL device execution, unless a GPU toolchain is present (lane L13).
- Bugs inside Boost.Int128 or Boost.Charconv themselves. If safe_numbers relies on one of them for a guarantee and that guarantee fails, file it with `upstream: <lib>` in the claim.
  - **Changed 2026-12-14 (Matt):** Matt maintains Boost.Int128, Boost.Charconv and Boost.Random, so defects in those three libraries that are reachable through safe_numbers are in scope. They are not dropped or downgraded for being upstream. Use `upstream: int128`, `upstream: charconv` or `upstream: random`.

**Hard rule.** The library is read-only for every agent: `include/`, `test/`, `doc/`, `examples/`, `extra/`, `meta/`, `modules/` and the build files. The output of this review is findings, verdicts, regression tests and a report. It never includes patches. §11 lists the guardrails that enforce this.

---

## 2. Ground truth: the oracles

The review is built around machine-checkable oracles. A claim that no oracle can decide is a spec question, not a finding.

### 2.1 Core rule (integers)

For an operation `op` under policy `P` on inputs `x`, let `R` be the exact mathematical result, computed with `boost::multiprecision::cpp_int`.

- If `R` is defined and representable in the result type, the library must return `R` and report no error.
- Otherwise the library must do exactly what `P` specifies (§2.2).
- Any third outcome is a bug. That includes a different value, a different error kind, a different exception type, or termination where none is due.

### 2.2 Policy responses (summary; `review/spec/CONTRACT.md` is authoritative)

| Policy | Out of range | Divide by zero | Notes |
|---|---|---|---|
| `throw_exception` (default; `u8`…`i128`, `f32`, `f64`) | throws `std::overflow_error` / `std::underflow_error` | throws `std::domain_error` | constant evaluation: compile error |
| `saturate` (`sat_*`, `saturating_*`) | clamps | throws `std::domain_error` | `sat_i8{-128} / sat_i8{-1} == 127`; floats: raw IEEE, no checks |
| `overflow_tuple` (`overflowing_*`) | wrapped value + `true` | throws `std::domain_error` | call-site only |
| `checked` (`checked_*`) | `std::nullopt` | `std::nullopt` | call-site only |
| `strict` (`strict_*`) | `std::exit(EXIT_FAILURE)` | `std::exit(EXIT_FAILURE)` | integers only; host only |
| `widen` (`widening_*`) | next wider type | n/a | add/mul only; not for 128-bit |
| user handler (`basic_uN<H>`) | `H::on_error(kind, fallback, msg)` | same | fallback table in `doc/modules/ROOT/pages/policies.adoc` |

Conversions and stream extraction always throw, whatever the policy.

### 2.3 Floating point

The contract is defined on the IEEE 754 result, not on the reals:

- The delivered value must be bit-identical to the bare `float`/`double` operation under round-to-nearest. Compile the oracle side with `-ffp-contract=off`.
- The classification must equal an **independent** classifier written from the IEEE 754 clauses cited in `doc/modules/ROOT/pages/verification.adoc`. Its priority order is: signaling operand → `invalid_op`; the operation's indeterminate form → `invalid_op`; quiet NaN operand → `nan_op`; `+inf` → `overflow`, `-inf` → `underflow`. For division, finite/0 → `divide_by_zero`.
- For the soundness claims against the reals, the reference is MPFR or `cpp_bin_float_quad`.

### 2.4 Differential oracles (no reference value needed)

Each pair must agree on the value and on error versus no error:

- **Constant evaluation vs runtime.** The two run different code: the `*_no_intrin_*` paths versus builtins and intrinsics.
- **Type-level policy operator vs the named free function.** For example `sat_u8 + sat_u8` must match `saturating_add(u8, u8)`.
- **SIMD lane `i` vs the scalar operation on lane `i`.**
- **SIMD `std::simd` backend vs the array backend** (`BOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND`).
- **`-O0` vs `-O2`, GCC vs Clang, x86_64 vs `-m32` vs aarch64.**
- **`BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT` on vs off.** Runtime behavior must be identical.

### 2.5 Undefined-behavior oracles

- **UBSan** (`-fsanitize=undefined -fno-sanitize-recover=all`). Do **not** use `-fsanitize=unsigned-integer-overflow` or `integer`: the library wraps unsigned values on purpose.
- **GCC + UBSan for bounded types.** On GCC, `BOOST_SAFE_NUMBERS_ASSUME(c)` lowers to `if (!c) __builtin_unreachable()`, which UBSan's `unreachable` check traps. A bounded value outside its domain is therefore caught directly. Clang lowers it to `__builtin_assume`, which UBSan does not check.
- **Constant evaluation.** It rejects core-language UB.
- **ASan.** Use it for charconv, format and stream buffers.

### 2.6 Compile-time oracles

- **Should not compile.** `doc/modules/ROOT/pages/design.adoc` §"Explicit Over Implicit" and §"Deliberately Disabled Operations": mixed width, mixed policy, construction from `bool`, unary minus on unsigned, implicit conversion to or from builtins.
- **Should compile.** Anything the docs show as valid usage.
- **Technique.** Use `requires`-expressions and a constant-evaluability probe: a `requires` on a template-argument expression that is true if and only if the expression is a constant expression. The harness must prove the probe works on both GCC and Clang (§6.2).

### 2.7 Oracle independence (mandatory)

- **Integer oracle.** `cpp_int` only. Never Boost.Int128: the library's 128-bit types are built on it.
- **Float classifier.** Written from the IEEE 754 text and the docs, never copied from `float_basis.hpp`.
- **Headers.** Oracle headers include no `boost/safe_numbers/detail/*` header.

---

## 3. Classification and severity

**Classes:**

- `soundness` (silent wrong value)
- `completeness` (spurious or wrong error)
- `ub`
- `invariant` (bounded range, exception guarantee)
- `api` (accepts or rejects wrongly)
- `diagnostics` (compile-time check fires wrongly or fails to fire where promised)
- `doc` (docs and behavior disagree with no other harm)

**Severity:**

| Level | Meaning |
|---|---|
| **S1** | Silent wrong value under a policy that promises detection. UB reachable from valid user code. A bounded object holding an out-of-range value, which is UB through `BOOST_SAFE_NUMBERS_ASSUME`. |
| **S2** | Spurious error on a representable result. Wrong error kind or exception type. Constexpr/runtime, SIMD/scalar or type-policy/free-function divergence. Termination where none is due. |
| **S3** | API hole (ill-formed code compiles, valid code is rejected). Compile-time check false positive or false negative where the docs promise one. |
| **S4** | Docs and behavior disagree with no behavioral harm. Misleading diagnostic message. |

---

## 4. Roles

| Agent file | Model | Phase | Reads | Writes |
|---|---|---|---|---|
| main session + `/sn-review` | `opus` | all | everything | `review/STATUS.md` |
| `sn-contract` | `claude-mythos-5-2` | 0a | docs, headers, `test/theorems`, tests | `review/spec/` |
| `sn-harness` | `opus` | 0b | PLAN, spec, headers | `review/harness/`, `review/deps/`, `review/findings/HX-*` |
| `sn-hunter` | `claude-mythos-5-2` | 1 | everything except other hunters' `review/scratch/*` | `review/scratch/<id>/`, `review/findings/<id>-*`, `review/hunts/<id>.md` |
| `sn-validator` | `claude-mythos-5-2` | 2 | spec, one finding, harness, library. **Not** `review/scratch/` or `review/hunts/` | `review/verdicts/` |
| `sn-triage` | `opus` | 3 | everything | `review/triage/`, `review/regressions/`, `review/REPORT.md` |
| `sn-design-critic` | `opus` | optional | docs, headers, web | `review/critique/` |

Mythos goes where an agent must form a hypothesis, run code and judge the result. Opus does the engineering and bookkeeping.

---

## 5. Workspace layout

```
review/
  PLAN.md                 this file
  STATUS.md               orchestrator's running log (phases done, waves, counts)
  spec/
    CONTRACT.md           clause-by-clause contract (§10.1)
    OPEN_QUESTIONS.md     questions for Matt; answered inline
    DISCREPANCIES.md      docs vs code disagreements found while reading (finding candidates)
  harness/
    HARNESS.md            how hunters and validators use the harness
    ENV.md                toolchains, Boost path, which configs exist on this machine
    bin/sn-cxx            compile one TU in a named config
    bin/sn-matrix         run a finding's run.sh across all available configs
    oracle/               cpp_int integer oracle, IEEE classifier, probes, recording handler
    exhaustive/           8- and 16-bit sweeps + EXHAUSTIVE.md results
    fuzz/                 libFuzzer targets (or boundary-biased random drivers)
    constexpr/            constant-evaluation differential kit
    selftest/             proof that every oracle catches a planted bug
  deps/                   built Boost.Charconv, anything else the harness needs
  scratch/<hunter-id>/    hunter working dirs (validators may not read)
  hunts/<hunter-id>.md    hunter logs: hypotheses, outcomes, coverage (validators may not read)
  findings/<finding-id>/  claim.md, repro.cpp, run.sh
  verdicts/<finding-id>.md and verdicts/<finding-id>/min.cpp
  triage/CLUSTERS.md
  regressions/            library-style regression tests, ready to copy into test/
  critique/CRITIQUE.md    optional
  REPORT.md               final report
  hooks/                  guard.py (per-agent PreToolUse guard), tripwire.sh
  .tripwire-baseline      state of the library files when the review started
```

---

## 6. Phases

### 6.1 Phase 0a: Contract (`sn-contract`)

The agent reads `doc/modules/ROOT/pages/*.adoc`, the public headers, `test/theorems/*.why` and the tests. It writes `review/spec/CONTRACT.md` in the format of §10.1.

**Evidence precedence:** docs > Why3 models > tests > implementation. Where the implementation is the only source, the clause is marked `DERIVED`. Where the docs contradict the code, the agent records both in `DISCREPANCIES.md`.

Anything it cannot settle goes to `OPEN_QUESTIONS.md` as `Q-nn`, with a proposed default. Floats, cmath errors, `-ffast-math`, conversions between floats and integers, and bounded edge cases will need this most.

**Human checkpoint.** Matt answers the questions inline. Then `/sn-review answers` folds the answers into CONTRACT.md. Hunting does not start until that has happened.

### 6.2 Phase 0b: Harness (`sn-harness`)

The agent builds everything in `review/harness/` (§5) and writes `ENV.md`.

**Acceptance criteria:**

1. **`sn-cxx`** compiles a TU against the library and Boost in every config available on the machine:
   - `gcc-O0`, `gcc-O2`, `gcc-ubsan`, `clang-O0`, `clang-O2`, `clang-ubsan`, `clang-asan`
   - `gcc-ca` (`-O2 -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT`)
   - `gcc-noexcept` (`-fno-exceptions` with an aborting `boost::throw_exception`)
   - `simd-array` (`-DBOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND`)
   - if available: `gcc-m32`, `gcc-x87` (`-m32 -mfpmath=387`), `gcc16-cxx26` (std::simd), `clang-fuzz`

   `ENV.md` lists the configs that exist and the ones that don't.
2. **`sn-matrix review/findings/<id>/run.sh`** runs a finding in every config and prints a table: `pass` / `VIOLATION` / `build-error` / `n/a`.
3. **The integer oracle** gives, for every op and policy, the expected outcome (value, error kind, or exit) from `cpp_int` and the §2.2 table, as written in CONTRACT.md.
4. **The float classifier** is independent (§2.7) and detects signaling NaNs at the bit level.
5. **The constant-evaluability probe** works on GCC and Clang. The selftest proves it returns true for `u8{1}+u8{1}` and false for `u8{255}+u8{1}`.
6. **A recording handler type** (stateless, with `thread_local` flags) exercises the type-level handler path without exceptions.
7. **Exhaustive sweeps** for `u8`, `i8`, `u16`, `i16` cover `+ - * / %`, shifts and unary ops under every policy.
   - Throwing operators are dominated by exception cost. Sweep the full 2^32 space through `checked_*`, `overflowing_*`, `saturating_*` and the recording handler. Sweep the throwing operators only on bands of ±256 around every overflow frontier, plus a 10^7 random sample. Use threads.
   - The results go to `exhaustive/EXHAUSTIVE.md`. Every mismatch is filed as a finding with hunter id `HX`, in the §10.2 format.
8. **Fuzz targets** exist per family (integer ops, conversions, charconv, float ops). Each one asserts the oracle.
9. **`selftest/`** shows that each oracle flags a planted bug: a fake add that wraps silently, a classifier that misses `-inf`, a probe that misreads a throw. It does this without modifying the library. The entry point `review/harness/selftest/run.sh` exits 0 only if every oracle catches its planted bug and passes on correct input. The orchestrator will not start hunting until it does.

### 6.3 Phase 1: Pilot, then hunt (`sn-hunter`)

- **Pilot.** Three hunters: `L06-F3`, `L04-F1`, `L01-F1`. Then validate their findings and look at the hit rate, the false-positive rate and the cost before committing the full wave.
- **Hunt.** Run the allocation in §9 in waves (default 6 concurrent). After each wave, run the tripwire (§11).

### 6.4 Phase 2: Validate (`sn-validator`)

Each finding gets one validator in a fresh context. The validator sees only CONTRACT.md, the finding's `claim.md`, `repro.cpp`, `run.sh`, the harness and the library. It then:

1. Re-runs the finding with `sn-matrix` (at least two configs, normally GCC and Clang).
2. Checks that the contract clause really says what the claim says it does.
3. Minimizes the reproducer into `verdicts/<id>/min.cpp`.
4. Writes a verdict (§10.4).

### 6.5 Phase 3: Triage (`sn-triage`)

- Group the confirmed findings by root cause and write `triage/CLUSTERS.md`.
- Findings whose root cause is in Boost.Int128, Boost.Charconv or Boost.Random are in scope (see section 1). Cluster, rate and report them like any other finding, and give the fix location (`file:line`) in that library.
- Write one regression test per cluster into `review/regressions/`, in the library's test style (`boost/core/lightweight_test.hpp`), plus the Jamfile lines to add.
- Gather the spec ambiguities and docs discrepancies into one list for Matt.
- Build a coverage map from the hunt logs: what each lane tried and ruled out.
- Write `REPORT.md` (§10.5).

### 6.6 Optional: Design critique (`sn-design-critic`)

A hostile Boost reviewer writes `critique/CRITIQUE.md`. It compares the library against Boost.SafeNumerics, Chromium `base/numerics`, C++26 saturation arithmetic (`std::add_sat` and related functions) and Rust. This is not bug hunting, and it does not need Mythos.

---

## 7. Lanes

Each lane names its scope, its docs and some seed hypotheses. Seeds are starting points, not a checklist. A hunter should spend at least half its effort on hypotheses of its own.

### L01: Text in and out (charconv, iostream, format), rank 5

- **Files:** `include/boost/safe_numbers/charconv.hpp`, `iostream.hpp`, `format.hpp`, `fmt_format.hpp` (on top of Boost.Charconv and Boost.Int128 charconv)
- **Docs:** `charconv.adoc`, `iostream.adoc`, `format.adoc`
- **Seeds:**
  - `std::from_chars` leaves `value` unmodified on failure. The integer and float `from_chars` wrappers parse into a zero-initialized temporary and then assign `value = T{result}`. Is the original value preserved on a failed or out-of-range parse? What happens with a bounded type whose range excludes 0?
  - Out-of-range text (`"256"` into `u8`, `"-1"` into `u16`, `"-0"`), leading `+` and whitespace, bases 2 to 36, uppercase digits, an empty range.
  - A `to_chars` buffer exactly one byte short for each type and base. `u128` in base 2 needs 128 chars; the `i128` minimum needs 129.
  - Stream extraction: is failbit set, is the value modified on failure, and does it throw for `sat_`/`strict_`/handler types as the docs say?
  - Format specs that reinterpret the value: `{:c}` out of range, `{:x}` on a negative `i8`.
  - Float parsing: `"inf"`, `"nan"`, `"1e400"` into `f32`. Is construction from inf/NaN allowed? Also subnormal boundaries and hex floats.
- **Oracle:** the underlying-type `std::from_chars`/`std::to_chars` plus the contract; ASan for buffers.

### L02: 128-bit arithmetic, rank 5

- **Files:** the 128-bit branches of `detail/unsigned_integer_basis.hpp` and `detail/signed_integer_basis.hpp`
- **Docs:** `verification.adoc` §Multiplication (`u128` uses `a > (2^128-1)/b`; `i128` uses `|a| > floor(M/|b|)` with M depending on the signs), `unsigned_integers.adoc`, `signed_integers.adoc`
- **Seeds:**
  - Products at the frontier: `a = floor((2^128-1)/b)` and `a+1`, for `b` small, near `2^64 ± 1`, even and odd.
  - `i128` products landing exactly on `-2^127` (representable) versus `+2^127` (not).
  - `MIN/-1` and `MIN%-1`; divisors with a zero high word.
  - Shifts by 64, 127 and 128; increment at the maximum.
  - Conversions between `u128`, `i128` and builtins (`unsigned __int128` where available).
  - Does the `widen` policy reject 128-bit everywhere it should?
- **Oracle:** `cpp_int`.

### L03: Conversions, construction, literals, byte conversions, rank 4

- **Files:** conversion operators in `detail/*_basis.hpp`, `literals.hpp`, `byte_conversions.hpp`, `limits.hpp`
- **Docs:** the construction and conversion sections of `unsigned_integers.adoc`, `signed_integers.adoc` and `floats.adoc`; `literals.adoc` (including §Negative Signed Literals); `byte_conversions.adoc`
- **Seeds:**
  - Every explicit (source, target) pair at MAX, MAX+1, MIN, MIN-1.
  - Signed to unsigned with negative values.
  - Float to integer at 2^31, 2^63 and 2^64, where `double` cannot represent `2^63-1`. In which domain is the comparison done? Also NaN, inf, `-0.0`, `±0.5`, and the rounding direction.
  - Integer to float when the value is not exactly representable (`2^53+1`).
  - Literals at and past range; negative signed literals at MIN.
  - `from_*_bytes` with a dynamic-extent span of the wrong length, and into bounded types.
- **Oracle:** `cpp_int` and exact rational comparison.

### L04: Constant evaluation vs runtime, rank 5

- **Why:** operators branch on `std::is_constant_evaluated()`. Constant evaluation runs the portable `unsigned_no_intrin_*`/`no_intrin_mul` algorithms; runtime runs builtins and intrinsics. See for example `detail/unsigned_integer_basis.hpp` around the `unsigned_no_intrin_add` uses. The Why3 models prove the portable algorithms, so the shipped runtime path is different code from the proven one. `float_basis.hpp` and `bounded_integers.hpp` have dozens of these branches.
- **Method:** for each op × width × policy, evaluate identical inputs in both contexts and compare.
  - Non-throwing families and recording-handler types: `constexpr` variables and `static_assert` versus a runtime call.
  - Throwing policies: the constant-evaluability probe.
  - Generate the boundary inputs as template instantiations in batches.
- **Seeds:**
  - Saturate and handler policies skip the constant-evaluation branch under some guards (`!policy_equals<Policy>(saturate) && !is_user_handler_v<Policy>`).
  - 64-bit multiplication without `__int128`.
  - Signed sign-bit predicates.
  - Float classification in constant evaluation.
  - SIMD constexpr paths (`test/test_simd_*_constexpr*.cpp` exist).
- **Oracle:** differential, then `cpp_int` to decide which side is wrong.

### L05: Signed arithmetic and the policy matrix, rank 4

- **Files:** `detail/signed_integer_basis.hpp`, `overflow_policy.hpp`, the policy free functions
- **Docs:** `policies.adoc` (all of it), `signed_integers.adoc`, `verification.adoc` §Signed Integers
- **Seeds:**
  - Sweep every operator on `sat_`, `strict_` and `basic_*<H>` types against the matching free functions. The docs say they behave "exactly like" each other.
  - The handler fallback table: wrapped value; dividend on /0; `0` for `MIN % -1`; shift amount mod width.
  - Unary minus on MIN under each policy; `++`/`--` at the bounds.
  - Compound assignment when the operation throws: is the left operand unchanged?
  - `widening_*` result types and values.
  - `add<P>(sat_a, sat_b)` follows the call-site policy.
  - `noexcept` matches the policy table.
  - `strict` exits with `EXIT_FAILURE` and nothing escapes.
- **Oracle:** `cpp_int` plus §2.2.

### L06: Bounded types and the optimizer assumption, rank 5

- **Files:** `bounded_integers.hpp`, `bounded_floats.hpp`, `detail/config.hpp` (`BOOST_SAFE_NUMBERS_ASSUME`)
- **Docs:** `bounded_uint.adoc`, `bounded_int.adoc`, `bounded_float.adoc`, `design.adoc` §Performance Considerations
- **Why rank 5:** every conversion out of a bounded type calls `assume_domain()`. Any path that lets an out-of-range value into a bounded object is UB, and the optimizer may then delete overflow checks in *other* code. One admission path is an S1.
- **Seeds:** enumerate every way a value enters a bounded object:
  - constructors, conversion from other bounded types, copy/move
  - compound assignment and `++`/`--`, including when they throw halfway (is the stored value written before the check?)
  - `from_chars` (see the L01 seed), `operator>>`, `random.hpp` distributions, byte conversions
  - basis types carrying handlers or other policies
  - bounds given as safe types versus builtins; bounds at the type extremes (`bounded_int<INT64_MIN, INT64_MAX>`, 128-bit bounds)
  - basis selection at 255/256, 65535/65536, …; mixed-bounds operations
- **S1 demonstration:** GCC + UBSan traps the assumption directly (§2.5). Also show the downstream effect: a later `u32` overflow check deleted at `-O2` but present at `-O0`.
- **Oracle:** GCC UBSan, raw-range check, `cpp_int`.

### L07: Floating point, rank 4

- **Files:** `detail/float_basis.hpp`, `floats.hpp`, `cmath.hpp`, `bounded_floats.hpp`
- **Docs:** `floats.adoc`, `verification.adoc` §Floating Point, `cmath.adoc`, `design.adoc` §Floating-Point Safety
- **Seeds:**
  - `verification.adoc` §Floating Point (the paragraph after §Comparison) explicitly leaves two obligations to tests: bit-level signaling-NaN detection, and the denormals-are-zero true-zero test. Hunt both: sNaN payloads and signs, sNaN through `f32`→`f64`, FTZ/DAZ set through MXCSR (x86) or FPCR (aarch64) with subnormal divisors.
  - Classifier priority order; `-0.0` divisors.
  - `underflow` means `-inf`, not tininess.
  - x87 excess precision (`gcc-x87`): finite in an 80-bit register, infinite when stored.
  - FP contraction (`-ffp-contract=fast`, GCC's default in `gnu++` modes) versus "bit-identical to bare double".
  - `-ffast-math` or `-ffinite-math-only` folding away the NaN/inf checks. Is it detected, or does classification silently stop? (Spec question.)
  - `sat_f32`/`sat_f64` bit-identical to the `overflowing_*` value component.
  - `partial_ordering` and `+0 == -0`.
  - cmath domain and pole errors (`sqrt(-1)`, `log(0)`, `pow` edge cases, `fmod(x,0)`, `lround(NaN)`, `ilogb(0)`).
  - `bounded_float` with `-0.0` and NaN bounds.
- **Oracle:** the independent classifier, native ops built with `-ffp-contract=off`, and MPFR for statements about the reals.

### L08: SIMD, rank 4

- **Files:** `simd.hpp`, `detail/simd/*`
- **Docs:** `simd.adoc` (§The Semantic Rule is the contract)
- **Seeds:**
  - Lane `i` equals the scalar result for every policy.
  - The exception type and message come from the *lowest* failing lane.
  - Handlers are called once per failing lane, in lane order, with the scalar's arguments.
  - Compound assignment and `++` leave the vector unchanged on throw.
  - Both backends.
  - Odd explicit `N` (3, 5, 7) and padding.
  - `-0.0` kept through `select`, `min`, `max`, `clamp`, `reduce_min`, `reduce_max`.
  - The widening 32-bit multiplication check; 64-bit lanes; loads and stores from short spans; constexpr vectors.
- **Oracle:** the scalar loop.

### L09: Shifts, bit, integer utilities, numeric, rank 3

- **Files:** `bit.hpp`, `integer_utilities.hpp`, `numeric.hpp`, the shift operators
- **Docs:** `bit.adoc`, `integer_utilities.adoc`, `numeric.adoc`, `policies.adoc` §Named Shift Functions
- **Seeds:**
  - Shift amount equal to the width, larger than it, or a `u128` amount. What counts as shift overflow (see §Overflow Conditions)?
  - `rotl`/`rotr` with counts ≥ width or negative.
  - `bit_ceil(MAX)`, `bit_floor(0)`.
  - `isqrt` near `k^2-1` and `k^2` for 64 and 128 bits.
  - `ilog*` of 0 and of 1; `ipow` overflowing in an intermediate squaring.
  - `div_ceil` and `next_multiple_of` at MAX; `remove_trailing_zeros(0)`.
  - `lcm` overflow; `gcd(MIN, 0)` and `gcd(MIN, MIN)` (`|MIN|` is not representable).
  - `midpoint` rounding direction and extremes; signed `abs_diff`.
- **Oracle:** `cpp_int`.

### L10: Type-system and API bypass, rank 3

- **Files:** `detail/type_traits.hpp`, `limits.hpp`, `functional.hpp`, `random.hpp`, every operator declaration
- **Docs:** `design.adoc` §Explicit Over Implicit and §Deliberately Disabled Operations; `comparisons.adoc` §Semantic Probes
- **Seeds:**
  - Any implicit conversion path: copy-init, return, argument, ternary, aggregates, deduced templates.
  - Mixed width or mixed policy through `std::common_type`, `std::min`/`std::max`, `std::reference_wrapper` (see `test/test_reference_wrapper_operators.cpp`), `<=>` rewriting.
  - `char`, `char8_t`, `wchar_t` and enums as integers; bounded and unbounded types mixing.
  - `numeric_limits` for every type, including bounded, `sat_` and handler types (`is_modulo`, `lowest`, `digits`).
  - `std::hash` consistent with `==`.
  - Distributions producing values outside the requested range.
  - The inverse: valid generic code that is rejected.
- **Oracle:** compile expectations from CONTRACT.md.

### L11: Compile-time precondition checks, rank 2

- **Files:** `detail/compile_assert.hpp` and its uses
- **Docs:** `compile_time_checks.adoc`
- **Seeds:**
  - False positives on violations that are constant only on paths the program never takes: inlining with jump threading or loop peeling, a guarded division `if (d != 0) q = a / d;`, a switch on constants.
  - Policies the docs exempt firing anyway (`saturate` for add/sub/mul, `checked`, `overflow_tuple`, handler types).
  - False negatives where the docs promise GCC diagnoses.
  - Runtime behavior identical on and off.
  - Clang ≥ 14 link-error mode; Clang 13 `#error`.
- **Oracle:** GCC `-O2` with and without the macro.

### L12: Proof-to-code correspondence, rank 4

- **Files:** `test/theorems/{unsigned_integers,signed_integers,floats}.why` against `detail/*_basis.hpp` and `detail/float_basis.hpp`
- **Docs:** `verification.adoc` §Scope of the Verification. It says the C++ is a manual transcription of the WhyML.
- **Method:**
  1. Align each proven WhyML function with its C++: predicates, bounds (`M` by sign), branch order (float priority), widths, which operand is compared.
  2. For every divergence, construct an input on which they disagree, or record in the hunt log why none exists.
  3. List the C++ paths with no proof behind them (runtime builtins, saturate and handler branches, shifts, utilities). That list goes in the hunt log as coverage, not as findings.
- **Oracle:** WhyML semantics transcribed into `cpp_int` checks.

### L13: Device paths (optional; only with a CUDA or SYCL toolchain)

Skip by default. On GPU builds `BOOST_SAFE_NUMBERS_ASSUME` is disabled and errors go through `report_device_error`. The question is what value an operation returns after reporting, and whether execution continues with it.

---

## 8. Framings

| ID | Framing | Hunt for |
|---|---|---|
| F1 | Silent wrong result | Value ≠ exact result with no error, or a value other than the one the policy specifies |
| F2 | Spurious or wrong error | Error on a representable or defined result; wrong kind, exception type or message; termination where none is due |
| F3 | UB and broken invariants | UB inside the library reachable from valid user code; a bounded object out of range; a weaker exception guarantee than documented |
| F4 | API boundary | Ill-formed use compiles, valid use is rejected, compile-time diagnostics wrong |

Hunters may file findings outside their framing if they trip over them. Their effort should stay on the assigned framing.

---

## 9. Allocation, waves, budgets

| Lane | Rank | Hunters |
|---|---|---|
| L01 text I/O | 5 | `L01-F1`, `L01-F2`, `L01-F3` |
| L02 128-bit | 5 | `L02-F1`, `L02-F2`, `L02-F3` |
| L04 constexpr vs runtime | 5 | `L04-F1`, `L04-F2`, `L04-F3` |
| L06 bounded | 5 | `L06-F1`, `L06-F2`, `L06-F3` |
| L03 conversions | 4 | `L03-F1`, `L03-F4` |
| L05 signed + policies | 4 | `L05-F1`, `L05-F2` |
| L07 floating point | 4 | `L07-F1`, `L07-F2` |
| L08 SIMD | 4 | `L08-F1`, `L08-F3` |
| L12 proof-to-code | 4 | `L12-F1`, `L12-F2` |
| L09 bit/utilities | 3 | `L09-F1` |
| L10 type system | 3 | `L10-F4` |
| L11 compile-time checks | 2 | `L11-F4` |

That is 25 hunters. The pilot (`L06-F3`, `L04-F1`, `L01-F1`) counts toward these.

**IDs:**

- A hunter id is `<lane>-<framing>`. A re-run gets the suffix `-r2`, `-r3` and so on.
- A finding id is `<hunter-id>-<nn>`, for example `L06-F3-01`.
- Harness findings are `HX-<nn>`.

**Waves:** 6 hunters concurrently by default (`/sn-review hunt all --wave N`). Each hunter compiles and fuzzes, so size the waves to the machine's cores.

**Per-hunter budgets:**

- `maxTurns` is 250 (in `sn-hunter.md`).
- Each fuzz invocation runs for 120 s at most, with 20 CPU-minutes of fuzzing per hunter in total.
- A hunter stops after 4 findings in its lane-framing, or when its hypotheses are exhausted. "No bug found" with a good coverage log is a valid and useful result.

**Re-runs:** search is stochastic. If the pilot or wave 1 shows a lane is rich, re-run it with a different framing or `-r2` rather than adding new lanes.

---

## 10. Formats

### 10.1 Contract clause (`review/spec/CONTRACT.md`)

```markdown
### C.UINT.ADD.1 — throwing unsigned addition
Applies to: u8 u16 u32 u64 u128; basic_uN<throwing>
Statement: returns the exact sum when it is <= max; otherwise throws std::overflow_error.
           In constant evaluation, the error is a compile error.
Message: "Overflow detected in uN addition"            (if documented)
Status: DOC | DERIVED | OPEN(Q-07)
Source: doc/modules/ROOT/pages/unsigned_integers.adoc:NNN; design.adoc:NN
Oracle: §2.1 cpp_int
```

Clause ids are `C.<FAMILY>.<OP>.<n>`. The families are `UINT`, `SINT`, `FLOAT`, `BOUNDED`, `CONV`, `CHARCONV`, `IO`, `FMT`, `SIMD`, `BIT`, `UTIL`, `NUM`, `CMATH`, `LIMITS`, `API`, `CA` (compile-time checks), `POLICY` and `HANDLER`.

### 10.2 Finding: `review/findings/<id>/`

- **`claim.md`.** Facts only; the story of how it was found goes in the hunt log.

  ```markdown
  ---
  id: L06-F3-01
  lane: L06
  framing: F3
  title: <one line naming the violated property>
  contract: C.BOUNDED.ADMIT.2        # or SPEC-GAP
  class: invariant
  proposed-severity: S1
  configs-observed: [gcc-O2, gcc-ubsan]
  upstream: none                     # or int128 / charconv / random
  ---
  ## Expected (per contract)
  ## Observed
  ## Reproduce
  review/findings/L06-F3-01/run.sh
  ```

- **`repro.cpp`.**
  - One self-contained TU.
  - Includes only public library headers, the standard library, and optionally `review/harness/oracle/*.hpp`.
  - Prints `VIOLATION: <what>` and returns 1 when the contract is violated, and returns 0 when it holds.
- **`run.sh`.** Builds and runs the reproducer with `review/harness/bin/sn-cxx` for the config passed as `$1` (default `gcc-O2`).
  - Exit codes: `0` contract holds, `1` contract violated, `2` build or setup problem.
  - Compile-time findings encode the expectation: for an "accepts ill-formed code" finding, a successful build means exit 1.

### 10.3 Hunt log: `review/hunts/<hunter-id>.md`

Contents:

- the hypotheses tried, each with its outcome (`ruled out` / `finding <id>` / `spec question`)
- the inputs, sweeps and fuzz time spent
- the files and functions read
- coverage gaps it saw but did not reach
- at most one sentence per finding on where a fix belongs

### 10.4 Verdict: `review/verdicts/<id>.md`

```markdown
---
finding: L06-F3-01
verdict: CONFIRMED | NOT-REPRODUCED | INTENDED | SPEC-AMBIGUITY | UNINTERESTING
class: soundness | completeness | ub | invariant | api | diagnostics | doc
severity: S1..S4            # validator's own judgement
configs: {gcc-O0: pass, gcc-O2: VIOLATION, clang-O2: VIOLATION, ...}
minimized: review/verdicts/L06-F3-01/min.cpp
needs-msvc-confirmation: false
---
## Clause check
## Reasoning
```

### 10.5 `REPORT.md`

1. **Summary table:** clusters by severity.
2. **Per cluster:** root cause, affected types/policies/configs, minimized repro, regression test file, and where a fix belongs (`file:line`, no patch).
3. **Spec questions and docs discrepancies.**
4. **Coverage map:** per lane, what was tried and ruled out; untested areas.
5. **Process stats:** hunters run, findings filed, confirmed rate, NOT-REPRODUCED rate.

---

## 11. Guardrails

| Guardrail | Mechanism |
|---|---|
| Library read-only | Agent `hooks` (PreToolUse on `Edit\|Write\|NotebookEdit`) allow writes only under each agent's `review/` subdirectories. `Edit` deny rules in `review/settings.review.json`. `review/hooks/tripwire.sh` after every phase and wave: if it reports changes, the orchestrator stops and tells Matt. |
| Validators blind | `sn-validator` hook denies Read/Grep/Glob/Bash that touch `review/scratch` or `review/hunts`. |
| No network for hunters/validators | No WebFetch/WebSearch in their `tools`. `curl`/`wget` denied in settings. For hard isolation run inside `review/container/` or Claude Code's sandboxed Bash. |
| No git state changes | Settings deny `git commit/checkout/switch/reset/restore/stash/clean/push/apply`. |
| No fixes | Hunters and validators never patch. Fix locations go in the hunt log and the report. |

The orchestrator must check the tripwire before starting the next phase or wave.

---

## 12. Running it

**Prerequisites:**

- **Claude Code.** A recent version: subagent `model:` accepts full model IDs.
- **Mythos access.** The account Claude Code authenticates with must have access to `claude-mythos-5-2` (it requires a verified organization). Otherwise run `review/set-model.sh fable` to use Claude Fable 5.2, the same model with extra safeguards. The contract-violation framing keeps the work clear of them.
- **A Boost tree** with config, core, assert, throw_exception, charconv, int128, random and multiprecision (the oracle). A superproject checkout with `b2 headers` works. Export `BOOST_ROOT`.
- **Compilers and tools:** GCC ≥ 13, Clang ≥ 17, `python3`, `git`.
- **Optional:** the Linux container in `review/container/`, for `-m32`, x87, libFuzzer and network isolation on a Mac.

**Install:**

1. `git switch -c adversarial-review`
2. Unzip the package at the repo root. It adds `.claude/agents/sn-*.md`, `.claude/skills/sn-review/` and `review/`.
3. `chmod +x review/hooks/*.sh review/hooks/*.py review/set-model.sh`
4. Merge `review/settings.review.json` into `.claude/settings.local.json` (copy it if that file doesn't exist). It pre-approves the compile and run commands, so parallel hunters don't stall on prompts. It also denies edits to the library and state-changing git commands for the whole session, so commit from your own terminal. In plain prompt mode you will still see occasional prompts. Auto mode, or `--permission-mode bypassPermissions` inside the container, removes them.

**Run.** Start the session with `claude --model opus` at the repo root, then:

```
/sn-review contract          # Phase 0a; then answer review/spec/OPEN_QUESTIONS.md inline
/sn-review answers           # fold answers into CONTRACT.md
/sn-review harness           # Phase 0b
/sn-review pilot             # 3 hunters
/sn-review validate          # validate whatever has no verdict yet
/sn-review hunt all          # remaining allocation, waves of 6 (or: hunt L02,L07 --wave 4)
/sn-review validate
/sn-review triage            # Phase 3 -> review/REPORT.md
/sn-review critic            # optional
/sn-review status            # any time
```

**Tuning:**

- Raise `effort:` in `sn-hunter.md` (for example to `xhigh`) if the pilot's hunters stop early.
- Lower `maxTurns` to cap cost.

---

## 13. Done when

- Every hunter in §9 has a hunt log.
- Every finding has a verdict.
- `REPORT.md` exists.
- The tripwire is clean.
- Every spec question is either answered or listed in the report.
