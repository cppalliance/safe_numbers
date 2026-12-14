# Boost.SafeNumbers: a hostile but fair review

Reviewer stance: recommend REJECT as submitted, with a clear path to ACCEPT (section 7).

Conventions. `pages/` is `doc/modules/ROOT/pages/`, `partials/` is `doc/modules/ROOT/partials/`, `inc/` is
`include/boost/safe_numbers/`, `uib` is `inc/detail/unsigned_integer_basis.hpp`, `sib` is
`inc/detail/signed_integer_basis.hpp`, `fb` is `inc/detail/float_basis.hpp`.

`K-nn` refers to a confirmed defect cluster in `review/REPORT.md`; every K-cluster cited here has a reproducer
and a regression test that fails today. Items from REPORT sections 3.2, 3.5 and 4.4 are reproduced but unruled
spec questions or unfiled leads, and are labelled as such. Everything else was read in the docs or headers at
the cited line. I did not compile anything for this critique; where a claim rests on a compiler log I cite the
log.

Credit where it is due, so the objections below are read in proportion. Rejecting mixed signedness, mixed
width and `bool` construction at compile time is the right default. Bounded types that check every result,
not only stores, are genuinely better than Boost.SafeNumerics' ranges. The cold, outlined error path
(`inc/detail/throw_exception.hpp:32-41`) is good engineering. 128-bit coverage is complete. The adversarial
review swept the core integer operators across hundreds of millions of cases and found the WhyML integer
predicates faithful (`review/REPORT.md` section 4.2, lanes L02, L05, L12). The core arithmetic is not the
problem. Everything around it is.

---

## 1. Thesis

The type boundary is not closed: values still change silently where they enter or cross types (`" -5"` read
into a `u32` yields 4294967291 despite the documented `std::domain_error`, and `bounded_uint<0, 100>(300)` holds
44), and the conversions the docs prescribe for crossing widths and signedness do not compile, so users fall back
on the unchecked builtin casts the library exists to eliminate. "Formally verified" rests on a WhyML model of
textbook overflow predicates that, for `u8` to `u64` on GCC, Clang and MSVC, is not the code that runs (the
runtime path calls compiler builtins the model never sees), and where the transcription is used, the float zero
test already diverges from what `verification.adoc` says was proven. The numbers are equally soft: the default
operators cost 2.6x to 6x on 32-bit add, sub and mul in the stream shape the docs recommend for comparisons,
against a stated target of less than 2x, and the CVE study attaches Wilson intervals and p = 2.35e-38 to a
curated sample in which 13 of the 17 CWE-681 compile-fail entries share one template body. Several choices work
against the stated safety-critical audience: the arithmetic operators do not compile with `-fno-exceptions`,
conversions and bounded types throw whatever the policy, and `strict` calls `std::exit`. Scope has outrun
correctness, with 13 of the 18 S1 defect clusters the review confirmed lying outside the core arithmetic, so the
library should be cut back to a closed, honestly described core before it is accepted.

---

## 2. Design

### 2.1 Policy model

1. **Two vocabularies for one concept.**
   * One enum, `overflow_policy`, mixes three type-level policies with three call-site-only policies
     (`pages/policies.adoc:33-41`).
   * Validity tables are then enforced by `static_assert`: `strict` is integer only, `overflow_tuple`,
     `checked` and `widen` cannot live in a type, and floats take only `throw_exception` and `saturate`
     (`uib:43-50`, `fb:44-50`).
   * The type-level spelling uses a second, parallel vocabulary of tag types (`throwing`, `saturating`,
     `strict`; `pages/policies.adoc:121-127`).

   The user learns two names for each policy and then a table of which ones are legal where.
2. **The interaction rules are surprising.**
   * `add<overflow_policy::throw_exception>(sat_a, sat_b)` follows the call site, not the type, while
     `overflowing_add(sat_u8, sat_u8)` preserves the type's policy in its result
     (`pages/policies.adoc:236-237`).
   * Different policies of the same width do not mix, and the only bridge is a round trip through the builtin
     type: `a + sat_u8{static_cast<std::uint8_t>(b)}` (`pages/policies.adoc:229-234`).
3. **The policy stops at the operators.**
   * "Conversions and stream extraction always throw regardless of the policy" (`pages/policies.adoc:106`).
   * `saturate` still throws on division by zero (`pages/policies.adoc:278`), so `sat_u32` is not the
     "clamp and continue" type that `pages/design.adoc:200` motivates. Chromium's `ClampedNumeric` defines a
     value for division by zero ([README](https://chromium.googlesource.com/chromium/src/+/HEAD/base/numerics/README.md)).
   * Bounded types take no policy at all and always throw (`inc/bounded_integers.hpp:69-73`). The review
     recorded "what each policy means for a bounded type" as an open gap (`review/REPORT.md` 3.3, Q-19).

   A user who picks `strict_u32` "where exceptions cannot be used" (`pages/policies.adoc:358`) still gets
   exceptions from every narrowing conversion, from stream extraction, and from every bounded type. Per an
   unfiled review lead, `ilog2(0)` throws on `strict_` types too (`review/REPORT.md` 3.5).
4. **Result-changing policies as free functions only.** Rust makes the same choice, so I do not object to the
   choice itself (`pages/design.adoc:66`). What is missing is the type that makes the choice livable: a sticky,
   deferred-validity value on the host, like Chromium's `CheckedNumeric`, which lets you write `n *= b; n += c;`
   and test validity once.
   * The library documents the need: the throwing operators "cannot vectorize early exit loop"
     (`pages/benchmarks.adoc:307-308`).
   * What it offers is only a hand-written flag accumulator (`pages/floats.adoc:227-237`) and a device-only
     `deferred_errors` (`pages/benchmarks.adoc:258`).
   * Most of its own CWE-190 corpus entries are allocation-size multiplications
     (`test/cve_corpus/cwe190/*_mul.cpp`), which is exactly the case `CheckedNumeric` was designed for:
     `CheckAdd(kHeaderSize, CheckMul(count, kItemSize)).AssignIfValid(&size)` (Chromium README above).
5. **User handlers must be stateless** (`inc/detail/type_traits.hpp:79-83`). The rationale holds (the policy is
   part of the type). The consequence is that logging, counting or context-carrying handlers must use globals
   or thread-locals. The docs should say so.
6. **The left-shift error is not overflow.**
   * Overflow is defined as `bit_width(lhs) + rhs >= digits` (`pages/policies.adoc:397`, `uib:2250`). That
     rejects representable results: `u8{1} << u8{7}` (128 fits) throws, and so does `u8{0x80} << u8{0}`, a
     shift by zero (`review/spec/OPEN_QUESTIONS.md:21-28`). `saturating_shl(u8{1}, u8{7})` returns 255
     instead of 128.
   * The maintainer ruled this formula to be the contract (Q-01). I argue the contract is wrong. The doc's own
     gloss on the same line says the condition means "bits would be shifted past the type width", and in
     `u8{1} << u8{7}` no bit is. It also makes `u32{1} << u32{31}`, the canonical sign-bit mask, a runtime
     error.
   * Rust, which the docs cite as the inspiration for shift behavior (`pages/design.adoc:283`), fails
     `checked_shl` only when the shift count reaches the bit width
     ([u32 docs](https://doc.rust-lang.org/std/primitive.u32.html); same semantics shown in
     [num-traits `CheckedShl`](https://docs.rs/num/0.4.3/num/traits/trait.CheckedShl.html), where shifting by
     15 yields `Some(0x8000)`).

### 2.2 No mixed-width operations, and no way across

Forbidding implicit mixing is defensible, and Rust does it too. The problem is what replaces it.

1. **The prescribed escape hatches do not compile** (K-33).
   * The docs answer both headline restrictions with a safe-to-safe cast. For mixed width:
     `static_cast<i32>(a) + b` with `a` an `i16` (`pages/signed_integers.adoc:179`). For bitwise operations on
     signed types: "convert the value to the corresponding unsigned safe integer type", then
     `static_cast<u32>(s)` (`pages/signed_integers.adoc:156-165`).
   * Neither compiles: the only conversion operators target builtin types (`uib:72-75`, `sib:72-75`). The
     review contract treats the missing conversions as the defect (`review/spec/DISCREPANCIES.md:31-36`).
   * Users fall back on builtin round trips. The library's own example widens with
     `u32{static_cast<std::uint32_t>(x)}` (`examples/safe_numerics_comparison.cpp:205`), and the float page with
     `f64{static_cast<double>(static_cast<float>(a))}` (`pages/floats.adoc:302`).
2. **Across signedness, the docs contradict each other, and the code offers nothing.**
   * `pages/signed_integers.adoc:163-165` shows `static_cast<u32>(i32)`, while `pages/simd.adoc:203` states
     "The scalar types never convert between signed and unsigned".
   * `sib:72-73` admits only signed targets and `uib:72-73` only unsigned ones. A search of `inc/` for
     `*_cast`, `in_range` or `cmp_less` finds no checked-cast helper.
   * So when the library rejects `i32 < u32`, the user must unwrap, compare, and apply a builtin
     `static_cast<std::uint32_t>`: the exact unchecked conversion that CWE-681 is about.
3. **Lossless and lossy conversions look the same.** Even once K-33 is fixed, the design spells every conversion
   `static_cast`.
   * A widening conversion cannot fail; a narrowing one throws `std::domain_error` (`uib:509-515`). The reader
     cannot see from the code which is which.
   * Rust separates `From` (infallible) from `TryFrom` (fallible) and adds explicit mixed-sign arithmetic such
     as `checked_add_signed` (stable since 1.66, [u32 docs](https://doc.rust-lang.org/std/primitive.u32.html)).
   * Chromium separates `strict_cast` (compile error unless lossless) from `checked_cast` and `saturated_cast`
     ([README](https://chromium.googlesource.com/chromium/src/+/HEAD/base/numerics/README.md)).
   * Even P0543R3 ships a `saturate_cast`
     ([P0543R3](https://open-std.org/JTC1/SC22/WG21/docs/papers/2023/p0543r3.html)).
4. **The constructors accept any builtin type that converts implicitly** (a design choice, ruled intended).
   * `uib:63` and `sib:63` take the basis type by value and block only `bool` (`uib:65-70`). So `u8(300) == 44`,
     `u8(-1) == 255`, `u32(3.9) == 3`, and `bounded_uint<0U, 100U>(300)` holds 44 (`inc/bounded_integers.hpp:157`;
     observed, `review/spec/DISCREPANCIES.md:47`).
   * The maintainer ruled this "the caller's builtin conversion" (`review/spec/CONTRACT.md:377-389`). For a
     library whose first design principle is "prohibits implicit conversions entirely" (`pages/design.adoc:36`),
     it is not defensible.
   * The float types already delete every non-basis constructor (`fb:65-69`), so the integer types are
     inconsistent with their own siblings.
   * The empirical page sells bounded types as rejecting "a malicious input at the boundary"
     (`pages/empirical_evaluation.adoc:84-85`). Fed a wider builtin type through parentheses, they do not.
5. **Conversion targets are too wide** (K-02).
   * The "unsigned" and "signed" traits are `std::is_unsigned_v` and `std::is_signed_v`
     (`inc/detail/type_traits.hpp:26`, `:29`), so `bool`, `char8_t`, `wchar_t`, `float` and `double` are legal
     targets. `if (u8)` compiles.
   * `static_cast<float>(i64)` evaluates `static_cast<std::int64_t>(FLT_MAX)`, which is undefined behavior
     (`sib:423`).
   * This contradicts `pages/design.adoc:242-244` (no conflation of `bool` and integers) and
     `pages/simd.adoc:203`.

### 2.3 Exceptions by default

1. **The safety-critical audience is not served.**
   * The docs name "Safety critical applications" as the use case (`pages/overview.adoc:27`) and say such
     systems "may require hard termination: no exceptions" (`pages/design.adoc:201`).
   * Under `-fno-exceptions`, `u8 + u8`, `i32 * i32`, `f64 / f64`, the `saturating_*` functions and
     `strict_add`, `strict_sub` and `strict_mul` are all rejected, because every constant-evaluated error branch
     contains a raw `throw` (`uib:627-649`; K-30, `review/verdicts/HX-03.md:40-49`). `checked_*`,
     `overflowing_add`, `strict_div`, `strict_mod`, construction and conversion do build (`:50-52`).
   * The published example `examples/strict_arithmetic.cpp:36` claims "safe for -fno-exceptions environments"
     and fails to build (`review/verdicts/HX-03.md:61-66`).
2. **`strict` is the wrong primitive.**
   * `std::exit(EXIT_FAILURE)` (`uib:665`) runs `atexit` handlers and static destructors
     ([cppreference](https://en.cppreference.com/w/cpp/utility/program/exit)), that is, arbitrary user code,
     after the program has detected a corrupted computation.
   * "No recovery, just stop" (`pages/design.adoc:201`) means `std::abort`, `std::quick_exit` or a
     user-supplied handler.
   * Rust's `strict_*` (stable in 1.91, same docs page) panics, which unwinds or aborts according to the build's
     panic strategy. It does not run exit-time teardown in the middle of a failing computation.
3. **The exception taxonomy is incoherent.**
   * `std::underflow_error` is used for unsigned `0 - 1` and for a float result of negative infinity
     (`pages/floats.adoc:250`).
   * cppreference describes the type as reporting "situations where the result of a computation is a subnormal
     floating-point value" ([cppreference](https://en.cppreference.com/w/cpp/error/underflow_error)).
   * Boost.Math, when its underflow policy is set to throw, raises `std::underflow_error` for results too small
     to represent; its default policy returns zero instead
     ([Boost.Math error policies](https://www.boost.org/latest/libs/math/doc/html/math_toolkit/pol_ref/error_handling_policies.html)).
   * This library classifies a subnormal or zero result as `no_error` (`pages/verification.adoc:80-81`) and
     uses the type for an infinite result. Within Boost, one exception type would then mean "too small" in one
     library and "negative infinity" in the other.
   * Conversion overflow throws `std::domain_error` (`uib:511`) while arithmetic overflow throws
     `std::overflow_error`. Division by zero is thus a `std::logic_error` and overflow a `std::runtime_error`,
     and there is no library base class to catch "any arithmetic fault".
4. **The cost of throwing is structural.** "Compilers also decline to vectorize a loop that can leave early"
   (`pages/design.adoc:269`). The default therefore costs 3.5x to 4.7x on 32-bit add, sub and mul in the stream
   shape (`partials/ablation_results.adoc:27`, `:75`). Defaults matter, and this one is slow where loops are hot.

### 2.4 Float semantics

1. **Classification of the IEEE result, not a check against the reals.**
   * The model is honest about this (`pages/verification.adoc:75-81`). The consequence for users is not stated
     where they will read it: catastrophic cancellation, absorption (`1e16 + 1 == 1e16`) and gradual underflow
     to zero all pass silently.
   * "Safe" floating point here means "will not silently produce inf or NaN through `+ - * /`". The type name
     promises more.
2. **NaN and infinity are admitted at the boundary.**
   * Construction does not validate (`pages/floats.adoc:86`), and comparisons with NaN are silently unordered
     (`pages/floats.adoc:161`). The first and most common point of entry is the one point left unchecked.
   * This contradicts "Fail as Early as Possible" (`pages/design.adoc:45`).
   * The error is then attributed to the wrong operation: `inf + f32{1.0f}` throws `std::overflow_error`
     (`pages/floats.adoc:269`), although nothing overflowed.
3. **No unary minus, no compound assignment** (`pages/floats.adoc:277-282`, `fb:122-145`).
   * The stated reason, "a single place where IEEE 754 exceptional results are intercepted", does not survive
     inspection. `a += b` can be defined as `a = a + b` and passes through the same check, and negation cannot
     turn a finite value into a non-finite one.
   * The cost is real. Every `x = -x` must be rewritten. `x * f64{-1.0}` is a correct rewrite but hides intent.
     The obvious rewrite, `f64{0.0} - x`, is wrong: for `x == +0.0` it yields `+0.0`, not `-0.0`.
   * Every builtin and library floating-point type users will port from provides these operators.
4. **`sat_f32` does not saturate.** It is "raw IEEE 754 arithmetic with no classification at all"
   (`pages/design.adoc:191`, `pages/policies.adoc:220-221`): NaN propagates, and division by zero yields
   infinity. In practice it is a `float` that refuses to mix with `f32`. The name misleads.
5. **The floating-point environment is a precondition, but the docs do not say so.**
   * Classification assumes round-to-nearest (`pages/verification.adoc:76`). DAZ handling is claimed
     (`pages/verification.adoc:111`) but implemented only for Intel compilers (`fb:474-481`), and on Intel it
     reaches `BOOST_SAFE_NUMBERS_UNREACHABLE` under icpx's default `-O2` DAZ/FTZ (K-14).
   * icpx is a listed supported compiler (`pages/overview.adoc:44`).
   * Fast-math and finite-math builds delete the checks; the user docs never mention it
     (`review/REPORT.md` 3.4, D-19).

### 2.5 Bounded types handing assumptions to the optimizer

1. **The mechanism is clever, and the ablation shows a real payoff** (`partials/ablation_results.adoc:35`,
   bounded ingress at 0.59x on `u32` mul).
2. **It converts any broken invariant from a logic error into undefined behavior.**
   * Every exit executes `BOOST_SAFE_NUMBERS_ASSUME` (`inc/bounded_integers.hpp:91-119`, `:163`, `:194`,
     `:200-202`), which is `__builtin_assume` or `__builtin_unreachable` on the host
     (`inc/detail/config.hpp:128-133`).
   * `bounded_uint` declares no copy operations (`inc/bounded_integers.hpp:69-250`), so it is trivially
     copyable. `memcpy` from a wire buffer, `std::bit_cast`, or a union can produce an object outside
     `[Min, Max]` without any library involvement.
   * The review found no host admission path inside the library, and I do not claim one. The point is that
     the precondition ("an object not produced by the checking constructor must still satisfy the domain, or
     behavior is undefined") is unstated: `pages/bounded_uint.adoc:123` mentions the assumption but not the
     precondition.
3. **The assumption is always on.** It should be opt-in, or come with an explicit unchecked accessor, because
   the same type is advertised for exactly the deserialization code (`pages/empirical_evaluation.adoc:80-85`)
   where `memcpy` into structs is idiomatic.
4. **The invariant depends on correct conversions, and two of them were wrong.** K-01: a bounded-to-bounded
   conversion narrows before it validates, so `bounded_uint<0, 100000>{65580}` becomes
   `bounded_uint<0, 255>{44}`. K-10: `bit_ceil` on a bounded type wraps to 0 and is accepted. Both stay inside
   the domain, so they are wrong values rather than UB, but they show the invariant's guardians are not yet
   trustworthy.

### 2.6 Scope

1. **The surface is too large for an initial review.**
   * The submission includes SIMD with two backends, CUDA and SYCL device error machinery, a cmath wrapper, a
     Boost.Random specialization, charconv, format and {fmt} wrappers, iostream, literals, bit and numeric
     utilities, byte conversions, compile-time checks driven by the optimizer, a C++20 module, debugger
     visualizers, and a CVE corpus.
   * Most of this exists because safe types do not satisfy `std::integral`, so every standard facility must be
     re-wrapped. That is an argument for a small core, not for wrapping everything.
2. **The defect distribution makes the case.** Of the 18 S1 clusters, only K-01, K-02, K-07, K-11 and K-14
   touch the core types. The other 13 are in:
   * iostream: K-03, K-04, K-05;
   * literals: K-06;
   * numeric, bit and cmath: K-08, K-09, K-10, K-12;
   * SIMD: K-13;
   * dependencies reachable through the documented API: K-15, K-16, K-17, K-18.

   Twelve of the 54 clusters are in Charconv, Int128, Random or Core (`review/REPORT.md:5`).
3. **SIMD is not ready.**
   * The `std::simd` backend is selected only on GCC 16 with `-std=c++26` on x86 (`pages/simd.adoc:51-53`). It
     fails to compile under GCC 16's default diagnostics, because `raw_lanes` exists only in the array backend
     (K-39). The review could build and sweep it only with `-Wno-template-body` (`review/REPORT.md` 4.1).
   * The page also documents workarounds for GCC 16 `<simd>` behavior (`pages/simd.adoc:71-79`).
   * The layout depends on backend and ISA flags under one mangled name (`pages/simd.adoc:64-65`), which the
     review reproduced as a mixed-flag link hazard (unruled spec question, `review/REPORT.md` 3.2 item 10).
4. **The device error model is global and permissive.**
   * One `device_error_context` per process (`inc/detail/cuda_error_reporting.hpp:103-113`) does not compose
     across libraries.
   * In untrapped mode, a failing operation returns and the kernel continues
     (`inc/detail/cuda_error_reporting.hpp:78-81`). By reading `inc/bounded_integers.hpp:140-154`, a failing
     bounded constructor on the device then stores the rejected value. The review did not run device builds,
     so I state this from code reading only.
5. **Random is not finished.**
   * The page's own example, `bounded_uint<u8{0}, u8{100}>`, cannot compile because safe types are not
     structural (`pages/random.adoc:113`, K-31).
   * The specialization lacks `result_type`, `input_type` and `param_type::distribution_type`, so
     `boost::random::variate_generator` does not compile. This is reproduced; whether the Distribution
     requirements apply is an unruled spec question (`review/REPORT.md` 3.2 item 13).

---

## 3. Claims versus evidence

### 3.1 "Safe"

| Expectation (source) | Evidence against |
|---|---|
| No implicit conversions (`pages/design.adoc:36`) | `u8(300) == 44`, `bounded_uint<0,100>(300)` holds 44 (`uib:63`, `inc/bounded_integers.hpp:157`) |
| Bounded types reject bad input at the boundary (`pages/empirical_evaluation.adoc:84-85`) | same, plus K-01 |
| A negative number read into an unsigned type throws `std::domain_error` (`pages/iostream.adoc:69-70`) | `" -5"` into `u32` is 4294967291 (K-05); failed extraction still assigns (K-03); `"300"` into `u8` is 44 with the stream good (K-04; `pages/iostream.adoc:78` says "narrowed", and a ruling is pending) |
| `_u128` throws on invalid input (`pages/literals.adoc:19`) | `0x10_u128` is 0 and `1'000_u128` is 1 (K-06) |
| Unsupported policy combinations are rejected (`pages/policies.adoc:393`, `:485`) | `shl<widen>` compiles and falls into `BOOST_SAFE_NUMBERS_UNREACHABLE` (`uib:2282`, K-07) |
| No undefined behavior (implied by the library's name) | `static_cast<float>(i64)` (K-02); `gcd`/`lcm` outside `std::gcd`'s preconditions (K-08) |
| `noexcept` means no exception (language rule) | `abs_diff`, `div_ceil`, `next_multiple_of` are `noexcept` and throw, so `std::terminate` (K-20) |

These are not exotic. Text input, literals and conversions are the points where untrusted data enters a
program, which is where a safety library has to be perfect.

### 3.2 "Formally verified"

1. **The careful statement and the careless ones.** `pages/verification.adoc:131-135` is careful: model level, a
   manual transcription, no extraction. Two other pages are not:
   * "the C++ is a faithful transcription of the verified algorithms" (`pages/comparisons.adoc:85`);
   * "establishes that the fundamental operations are correct for all inputs by transcription from Why3
     proofs" (`pages/empirical_evaluation.adoc:9-10`).
2. **For `u8` to `u64`, the transcription is not what runs.**
   * On GCC and Clang the runtime path of the `u8` to `u64` operators is `__builtin_add_overflow` and its
     siblings (`uib:524-530`, `:689-705`; `sib:506-517`). On MSVC x64 it is `_addcarry_*` (`uib:532-553`) and
     `_umul128` for multiplication (`pages/design.adoc:261`).
   * The modelled predicate `result < lhs` (`test/theorems/unsigned_integers.why:30-34`) runs in
     `unsigned_no_intrin_add` (`uib:582-595`). For those widths that means constant evaluation, GPUs, and
     compilers without the builtins.
   * In fairness, `u128` (`uib:685`) and bounded arithmetic (`inc/bounded_integers.hpp:266`) do execute the
     modelled predicate at runtime.
   * The review's own table of "code with no proof behind it" begins with the runtime builtins and the Windows
     intrinsics (`review/REPORT.md` 4.3). The one Windows intrinsic defect, K-23, sits in that unproven path; it
     was shown on GCC and Clang by forcing the branch, and cl.exe never ran.
   * The builtins are well trusted. But the docs should say that the shipped hot path relies on them, not on
     the proof.
3. **What was proven is modest.**
   * The integer lemmas are bit-vector identities, such as "wrapping add overflowed iff `result < lhs`", that
     appear in every secure-coding reference. They do not model C++ semantics: integer promotion of `u8` and
     `u16` operands, the casts at `uib:587`, the policy responses, conversions, shifts, or bounded types.
   * Nothing guards against drift, and drift has already happened. `pages/verification.adoc:111` says the
     float zero test is a true-zero test immune to DAZ, while the shipped code is `val == T{}` on every
     non-Intel compiler (`fb:480`, K-24).
4. **The proofs cannot be replayed by a reviewer or by CI.** The `.why` files list prover versions and command
   lines (`test/theorems/unsigned_integers.why:41-48`), but there is no Why3 session file, and nothing under
   `.github/` runs Why3. The proof files already cite stale header line numbers (`review/REPORT.md` 3.4, D-31).

### 3.3 "consteval-enforced types"

`pages/comparisons.adoc:77` claims "`consteval` constructors and arithmetic", and `pages/comparisons.adoc:112`
names "`consteval`-enforced types" as one of the three things that distinguish the library. Neither is true:
* the constructors are `explicit constexpr` (`uib:63`, `sib:63`, `fb:63`), and the operators are `constexpr`
  hidden friends (`uib:82-110`);
* the only `consteval` functions in `inc/` are internal helpers (`inc/detail/type_traits.hpp:89-172`,
  `inc/detail/simd/vec.hpp:67-742`, `inc/bit.hpp:362-371`).

`pages/design.adoc:48` ("All operations in the library are `constexpr` or `consteval`") is also false for
iostream and for cmath on Clang (`review/REPORT.md` 3.4, D-20).

### 3.4 Performance target: "less than 2x" (`pages/design.adoc:264-265`)

1. **Where the target is met.** In the stream shape it holds for division and modulo everywhere, and for 64-bit
   add, sub and mul (`u64` 1.34 to 1.38, `partials/ablation_results.adoc:43`; `i64` 1.97 to 1.98,
   `partials/library_comparison_results.adoc:50`).
2. **Where it is missed, by the library's own tables.**

   | Source | Case | Ratio |
   |---|---|---|
   | `partials/ablation_results.adoc:27` | `u32` add / sub / mul, stream, default policy | 3.67 / 3.51 / 3.87 |
   | `partials/ablation_results.adoc:75` | `i32` add / sub / mul, stream | 3.85 / 3.92 / 4.69 |
   | `partials/library_comparison_results.adoc:11` | `u32` add / sub / mul, stream | 2.60 / 3.63 / 4.20 |
   | `partials/library_comparison_results.adoc:37` | `i32` mul, stream | 6.05 |
   | `pages/benchmarks.adoc:1084-1087` | Windows x86 `f64`, all four ops, scalar | 3.56 to 4.55 |
   | `pages/benchmarks.adoc:1190` | Windows x86 `u64` mul, scalar | 5.62 |
   | `pages/benchmarks.adoc:1345` | Windows ARM64 `u128` mul, scalar | 7.86 |
   | `pages/benchmarks.adoc:521-523` | Linux x86-32 `i8` add / sub / mul, scalar | 3.04 / 3.62 / 3.09 |
   | `pages/benchmarks.adoc:592` | Linux x86-32 `u16` mul, scalar | 4.32 |
   | `pages/benchmarks.adoc:179` | CUDA `f32` add chain | 18.31 |
   | `pages/benchmarks.adoc:249` | SYCL CPU `f64` sub chain | 234.65 |

3. **The headline grid is the least informative shape.**
   * The per-platform grid that fills most of the page is the scalar shape (`pages/benchmarks.adoc:55-56`),
     which "prevents vectorization for every contender alike" (`pages/benchmarks.adoc:279`).
   * The page itself recommends the stream shape "for policy and library comparisons"
     (`pages/benchmarks.adoc:285`), and that is where the 32-bit default misses.
   * The page also warns that "Any single cell of a scalar table, including the grid above, can carry such an
     artifact" (`pages/benchmarks.adoc:288`). The library comparison shows one hitting SafeNumbers alone: 4.4x
     on scalar `u64` while the other libraries sit at 1.0x (`partials/library_comparison_results.adoc:82`).
4. **The method is weak.**
   * Operands come from `[1, bits - 1]` sorted in descending order, so every branch is perfectly predicted
     (`pages/benchmarks.adoc:60-61`).
   * Each figure is a single run on a shared CI runner (`pages/benchmarks.adoc:64`).
   * There is no compile-time or code-size measurement, although each basis header runs to thousands of lines.
5. **What a correct summary would say.** "Near parity for division and modulo. About 1.3x to 2x for 64-bit add,
   sub and mul. 2.6x to 6x for 32-bit add, sub and mul in vectorizable loops under the default policy. 128-bit
   multiplication 3x to 8x. Use `checked_*`, `saturating_*` or bounded ingress to recover vectorization." That
   is a respectable result. It is not what `pages/design.adoc:264` says.

### 3.5 The CVE corpus

1. **The statistics have no sampling basis.**
   * The sample is curated: "we selected CVEs whose arithmetic root cause is reducible to a self contained
     snippet" (`test/cve_corpus/README.adoc:133-139`).
   * The published table still reports Wilson intervals and McNemar p values down to 2.35e-38
     (`partials/cve_results.adoc:26-31`). Confidence intervals quantify random sampling error, and nothing here
     was randomly sampled.
   * The McNemar test compares against a baseline that fails "by construction"
     (`pages/empirical_evaluation.adoc:170-172`), so its p value carries no information.
2. **The funnel misleads.**
   * For every primary CWE, the table shows Examined = In scope = Prevented = 30
     (`partials/cve_results.adoc:11-14`). That is because the reducibility filter ran before "examination",
     and the README admits the out-of-scope list "is not a complete random-sample funnel"
     (`test/cve_corpus/README.adoc:137-139`).
   * The method section meanwhile says "nothing is silently dropped" (`pages/empirical_evaluation.adoc:49-51`).
3. **Fidelity is below the stated bar.**
   * The README promises "we assert the specific wrong value the disclosure describes"
     (`test/cve_corpus/README.adoc:126-128`). Yet 13 of the 17 CWE-681 compile-fail entries share one body,
     `const i32 signed_value {-1}; const u32 unsigned_bound {N}; return (signed_value < unsigned_bound) ? 1 : 0;`,
     with only N varying (for example
     `test/cve_corpus/cwe681/compile_fail_cve_2021_27219_cwe681_glib_bytearray_signedness.cpp:42-47`).
   * At least one of them is the wrong bug. CVE-2021-27219 is a 64-bit to 32-bit truncation of `gsize` to
     `guint` in `g_bytes_new`/`g_memdup`
     ([GHSL-2021-045](https://securitylab.github.com/advisories/GHSL-2021-045-g_bytes_new),
     [GLib issue 2319](https://gitlab.gnome.org/GNOME/glib/issues/2319)). It is not a signed/unsigned comparison
     of -1 with 65535, which is what the entry encodes (`:12-14`).
   * Thirteen CVEs credited on the strength of one template amount to one data point.
4. **The baseline is a strawman.**
   * "Native detects zero" ignores tools that ship in the compilers the library already requires. A
     `signed < unsigned` comparison draws GCC's `-Wsign-compare`, which `-Wall` enables in C++
     ([GCC manual](https://gcc.gnu.org/onlinedocs/gcc-5.5.0/gcc/Warning-Options.html)).
   * Clang's `-fsanitize=unsigned-integer-overflow` and `-fsanitize=implicit-conversion` detect unsigned wrap
     and truncation ([Clang UBSan](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html)).
   * A fair baseline is native code with `-Wall -Wconversion` and those sanitizers.
5. **The study measures checked arithmetic, not this library.** SafeInt, SafeNumerics, Chromium's numerics or
   C23 `ckd_mul` would "prevent" the runtime CWE-190, 191 and 369 entries equally. The counterfactual also
   assumes that the developer already knew which expression to wrap, which is the hard part.
6. **"Prevented at compile time" is generous.** A compile error forces a decision, but the library supplies no
   working checked sign conversion (2.2), so the likely resolution is `static_cast<std::uint32_t>(signed_value)`,
   which reproduces the original defect.
7. **One case is classified for show.** The libpng case is "classified as bounded on purpose, to show the
   domain-precondition path" (`pages/empirical_evaluation.adoc:118-122`). A measurement should not choose its
   categories to showcase features.

### 3.6 The semantic probes

1. **The headline is true, but the scoring presupposes the library's own premise.** `pages/comparisons.adoc:139`
   says "Only Boost.SafeNumbers converts every one of the ten situations into a compile-time or runtime fault."
   * P1 and P10 hold SafeNumerics' result in `auto` (`doc/paper/probes/probe_safe_numerics.cpp:47`, `:94`), so
     the reported 256 and 110 are the mathematically correct values in a wider type. That is SafeNumerics'
     documented guarantee: every expression yields "the correct mathematical result", fails to compile, or
     throws ([introduction](https://www.boost.org/doc/libs/release/libs/safe_numerics/doc/html/introduction.html)).
   * The comparison page itself says SafeNumerics throws on narrowing and enforces ranges on assignment
     (`pages/comparisons.adoc:182`, `:186`), so storing either result into the declared type would throw.
   * P8 (`u8 + u32 == 2`) and P9 (`bool` to 1) are scored as misses although the value is correct.
2. **Only one SafeNumerics configuration was probed.** SafeNumerics was run with only its `native` promotion
   policy. Neither `automatic` nor the trap policies were tried, and those turn possible errors into compile
   errors ([exception policies](https://www.boost.org/doc/libs/release/libs/safe_numerics/doc/html/exception_policies.html)).

---

## 4. Usability

### 4.1 Verbosity at type boundaries

* **Widening is a cast chain** (`examples/safe_numerics_comparison.cpp:205`, `pages/floats.adoc:302`). Crossing
  policies is too (`pages/policies.adoc:233`).
* **There is no size-type alias.** Only fixed widths exist (`inc/unsigned_integers.hpp:20-28`), so index code
  must pick `u32` or `u64` and pay a checked narrowing on the other platform.
* **The shift count must be the same safe type as the value** (`uib:135`): `x << u32{3}`, never `x << 3`.
* **Floats lack `+=`, `-=` and unary minus** (2.4). Numeric kernels must be rewritten rather than retyped.

The doc's own estimate, "slightly more verbose code at type boundaries" (`pages/design.adoc:39`), understates
this. In the library's own examples the boundary takes more code than the arithmetic.

### 4.2 Generic code

1. **There are no public concepts or traits.**
   * Every concept is in `detail::` (`inc/detail/type_traits.hpp:486-504`). The class templates are in
     `detail::` (`pages/policies.adoc:89-98`), and the documented synopsis must name
     `safe_numbers::detail::is_unsigned_library_type_v` (`pages/random.adoc:36`).
   * The docs' `UnsignedLibType` and `SignedLibType` (`pages/policies.adoc:257`) do not exist in the headers.
2. **Disallowed operations are hard errors, not substitution failures.**
   * The mixed-width operators and unsigned unary minus are viable overloads whose bodies `static_assert`
     (`uib:895-913`, `uib:195`).
   * So `requires (A a, B b) { a + b; }` does not evaluate to false for `u8, u16`. It fails the build
     (`review/scratch/contract/cc/mixed_requires.clang.err:4-22`), and likewise for `-u32`
     (`review/scratch/contract/cc/unsigned_neg_requires.clang.err:4-20`).
   * Generic code cannot ask "can these be added?" The good message comes at the price of detectability. A
     `= delete` overload, or a constrained-out one, keeps both.
3. **`numeric_limits` is silently wrong.**
   * The type headers do not include `limits.hpp` (`inc/unsigned_integers.hpp:8-10`), so
     `std::numeric_limits<u32>::max()` falls to the primary template and returns `u32{0}`. This is an unfiled
     review lead (`review/REPORT.md` 4.4), and it follows from the primary template's rules. Yet
     `pages/design.adoc:254` recommends exactly `std::numeric_limits::max()`.
   * With the header included, `is_modulo` is copied from the basis type (`inc/limits.hpp:45`), so it is
     `true` for a `u32` that throws rather than wraps. `pages/limits.adoc:121` documents `false`. The review
     ruled the code right (Q-16); I think the doc is right and the code misleads generic code.

### 4.3 Error messages

* **The single-line promise does not hold for mixed signedness.** `pages/design.adoc:112-113` promises
  messages "as short as a single line" for disallowed mixed operations. That holds for mixed width
  (`uib:913`). For mixed signedness, `i32{1} + u32{1U}` produces a 133-line "no match for operator+" listing
  10 candidates, including bounded and float overloads, with no targeted message
  (`review/scratch/contract/cc/i32_plus_u32.gcc.err:1-133`). Mixed signedness is the case the design rationale
  leads with.
* **Compile-time diagnostics depend on the optimizer** (`pages/compile_time_checks.adoc:85-99`). Whether a
  program builds depends on inlining budgets, compiler version and sanitizers. The review confirmed false
  positives (K-43, K-44, K-46), silent misses (K-40, K-41, K-48), and a Clang mode that "builds" a shared
  library with an undefined symbol (K-26). Opt-in mitigates this but does not excuse
  `pages/overview.adoc:31` ("at no runtime cost") and `pages/compile_time_checks.adoc:78` ("the generated code
  is identical") without the caveats.

### 4.4 Interoperability

* **Boost.SafeNumerics.**
  * Two accepted Boost libraries for the same purpose, whose names differ by three letters, is a real cost to
    users. The submission must justify coexistence, and the comparison page does not argue it on the merits
    (3.6).
  * The comparison page is also internally inconsistent. It credits SafeNumbers with type-level policies
    (`pages/comparisons.adoc:45`) and then says "The default operator always throws" (`:165`). It says
    SafeNumerics has "no per-operation functions" (`:166`), though SafeNumerics documents `checked_result<R>`
    and a "Checked Arithmetic" layer
    ([index](https://www.boost.org/doc/libs/release/libs/safe_numerics/doc/html/index.html)).
* **Boost.Math.** It gives `std::underflow_error` a different meaning (2.3).
* **Boost.Random.** See 2.6.
* **The standard library.**
  * Saturating free functions for builtin integers are already in C++26 (P0543R3). NB comment FR-026-265 led to
    P4052R0, which proposes renaming them to exactly this library's spelling: `saturating_add`,
    `saturating_sub`, `saturating_mul`, `saturating_div`, `saturating_cast`. A libc++ implementation is in review
    (PR 189574) ([P4052R0](https://isocpp.org/files/papers/P4052R0.html)).
  * Checked arithmetic for builtin types arrives through `<stdckdint.h>` (`ckd_add`, `ckd_sub`, `ckd_mul`),
    which libstdc++ implements for C++26 ([P3370R1](https://wg21.link/P3370R1)).
  * The docs mention neither.
  * P3161R6 (targeting C++29) proposes `widening_mul` returning a `{low_bits, high_bits}` struct, and it
    rejects `std::pair` for results because `.first` and `.second` are ambiguous
    ([P3161R6](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p3161r6)). This library's
    `widening_mul` returns the next wider type, and `overflowing_*` returns `std::pair<T, bool>`
    (`pages/policies.adoc:286`). Both are headed for a naming and shape collision with the standard.

---

## 5. Comparison

**Boost.SafeNumerics**
* Better:
  * an explicit guarantee that every expression gives the correct result, fails to compile, or throws;
  * correct mixed-type arithmetic instead of a ban;
  * `automatic` promotion, which picks a result type large enough to hold the result; its docs claim that in
    their example "z is guaranteed correct without any runtime overhead or exception"
    ([automatic](https://www.boost.org/doc/libs/release/libs/safe_numerics/doc/html/promotion_policies/automatic.html));
  * `loose_trap_policy` and `strict_trap_policy`, which turn any possible runtime error into a compile error
    ([exception policies](https://www.boost.org/doc/libs/release/libs/safe_numerics/doc/html/exception_policies.html));
    SafeNumbers has nothing comparable;
  * C++14.
* Worse: no 128-bit types, heavier types and diagnostics (`pages/comparisons.adoc:197-208`), and ranges that
  are enforced only on store.
* Why choose it: a pre-C++20 code base, or a need for compile-time proof that a whole expression cannot fail.

**Chromium `base/numerics`**
([README](https://chromium.googlesource.com/chromium/src/+/HEAD/base/numerics/README.md))
* Better:
  * `CheckedNumeric`, with deferred validity and `AssignIfValid`/`ValueOrDie`/`ValueOrDefault`, is the right
    tool for size computations;
  * mixed-type arithmetic promotes to "the smallest CheckedNumeric type that can contain either side";
  * the lossless `strict_cast` is distinct from `checked_cast` and `saturated_cast`;
  * `ClampedNumeric` has defined division by zero;
  * crash-by-default, which works without exceptions;
  * years of production use in a browser.
* Worse: not distributed as a standalone library (it is vendored from the Chromium tree), no bounded types, no
  floats beyond casts.
* Why choose it: `-fno-exceptions` code, and buffer-size arithmetic, which is the very CVE class this library
  advertises.

**C++26 saturation arithmetic and `<stdckdint.h>`**
* Better: no wrapper types, no dependency, zero interop friction with builtin integers, and the same names as
  this library's call-site family if P4052R0 lands
  ([P0543R3](https://open-std.org/JTC1/SC22/WG21/docs/papers/2023/p0543r3.html),
  [P4052R0](https://isocpp.org/files/papers/P4052R0.html), [P3370R1](https://wg21.link/P3370R1)).
* Worse: no throwing default, no type-level enforcement, no rejection of mixed operands.
* Why choose it: when the only need is the call-site policies, which the standard now covers for builtin types.

**C++26 `<simd>`**
* Better: standard and maintained by the toolchain. Saturating overloads for `std::simd` are proposed
  ([P2956R3](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p2956r3)).
* Worse: no overflow detection on lanes, which is the gap `pages/simd.adoc:17-18` identifies correctly.
* Why choose it: the library's `std::simd` backend does not build under GCC 16's default diagnostics (K-39),
  and the array fallback is "correctness first" (`pages/simd.adoc:67`).

**Rust integers, `Wrapping<T>`, `Saturating<T>`**
([u32](https://doc.rust-lang.org/std/primitive.u32.html), [Wrapping](https://doc.rust-lang.org/std/num/struct.Wrapping.html),
[Saturating](https://doc.rust-lang.org/std/num/struct.Saturating.html))
* Better:
  * infallible `From` versus fallible `TryFrom`;
  * explicit mixed-sign methods (`checked_add_signed` and the like);
  * a full method family (`checked_`, `wrapping_`, `saturating_`, `overflowing_`, and `strict_` since 1.91);
  * wrapper types that keep `Neg` and compound assignment;
  * shifts that fail only when the count reaches the bit width.
* There are no `wrapping_*` functions here; wrapping needs `overflowing_*(...).first` or a user handler
  (`pages/policies.adoc:146-157`).
* Why a C++ user should care: the library cites Rust as its model (`pages/design.adoc:217`, `:282`) and then
  diverges on exactly the points that make Rust's model usable.

**Microsoft SafeInt and Intel safe-arithmetic** (compared in the docs, `pages/comparisons.adoc:128-143`)
* SafeInt compares mixed signedness correctly instead of refusing (`partials/probe_results.adoc:10`).
* Intel's interval types prove containment at compile time and match the checked forms' speed
  (`pages/benchmarks.adoc:331-333`).

**Where SafeNumbers is genuinely ahead:** results checked against bounded domains, 128-bit types, policy
aliases with readable names, and a device story. These are worth having, which is why I want the library fixed
rather than abandoned.

---

## 6. Documentation

Errors of fact:
* `pages/design.adoc:21-24`: the motivating example is arithmetically wrong.
  * 2^128 is 340282366920938463463374607431768211456, so `-99` converts to ...211357, while the literal shown
    ends in ...211408 (2^128 - 48).
  * The values are not "bitwise equal", and the expression is `true` even after conversion.
  * The literal is also too large for any standard integer type.
* `pages/comparisons.adoc:77`, `:112`: `consteval` claims (3.3).
* `pages/comparisons.adoc:85`, `pages/empirical_evaluation.adoc:9-10`: verification overstated (3.2).
* `pages/design.adoc:28`: "UBSan explicitly allows unsigned integer rollover". Clang ships
  `-fsanitize=unsigned-integer-overflow` and `implicit-conversion`, outside the default `undefined` group
  ([Clang UBSan](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html)).
* `pages/design.adoc:112-113`: error-message claim (4.3).
* `pages/signed_integers.adoc:163-165`, `:179`: the prescribed conversions do not compile (K-33), and
  `:163-165` contradicts `pages/simd.adoc:203`.
* `pages/verification.adoc:111`: DAZ claim against `fb:480` (K-24).
* `pages/floats.adoc:282`: "five checked binary operators". There are four (`pages/design.adoc:192`, `fb:122-145`).
* `pages/signed_integers.adoc:247`: widening "Only available for addition and multiplication". The unsigned
  rationale (`pages/policies.adoc:383`) does not carry over: signed subtraction (`INT_MIN - 1`) can overflow
  into a wider type, and no signed rationale is given.
* `pages/policies.adoc:393`, `:485`: `widen` "not supported" for shifts, yet it compiles into
  `BOOST_SAFE_NUMBERS_UNREACHABLE` (K-07, K-38).
* `pages/policies.adoc:380`: `uint8` and `uint128` should be `u8` and `u128`.
* `pages/comparisons.adoc:45` against `:165`; `:166` on SafeNumerics (4.4).
* `pages/simd.adoc:203`: "never convert ... between integers and floating point" is contradicted by K-02.
* `pages/limits.adoc:121`, `:139`: documented `is_modulo` and `digits10` differ from `inc/limits.hpp:45-47`.
* `pages/literals.adoc:19`: `_u128` "throws ... `std::invalid_argument` on invalid input" (K-06).
* `pages/random.adoc:113`: the example does not compile (K-31).
* `examples/strict_arithmetic.cpp:36`: the `-fno-exceptions` claim (K-30).
* `pages/benchmarks.adoc:16`: names `boost::sn::u32`; no `sn` namespace exists in `inc/`.
* `pages/design.adoc:284`: "Proof-irrelevant refinement types: Liquid Haskell". Liquid Haskell refinements
  are discharged statically by an SMT solver, while these bounds are checked at runtime. Ada subtypes are the
  honest analogy.

Unstated preconditions:
* the floating-point environment: rounding mode, DAZ/FTZ, fast-math, finite-math (2.4);
* bounded objects not built by the constructor must satisfy the domain (2.5);
* `limits.hpp` must be included before `std::numeric_limits` is used (4.2);
* handlers must be stateless and device-callable (`pages/policies.adoc:165`, `:196`);
* exceptions must be enabled for the arithmetic operators, `saturating_*` and most `strict_*` functions to
  compile (K-30);
* `strict` runs exit-time teardown (2.3).

Gaps:
* no comparison with Chromium `base/numerics`, C++26 saturation arithmetic, `<stdckdint.h>`, Rust's
  `From`/`TryFrom`, or Clang's sanitizer-based alternatives;
* no working guidance on converting `i32` to `u32` (2.2);
* `pages/overview.adoc:27` reduces "Use Cases" to three words.

---

## 7. Conditions for acceptance

In order of importance:

1. **Close the boundary.**
   * Implement the documented safe-to-safe conversions for both signednesses (K-33). Provide a compile-time
     lossless-only form (a `strict_cast`/`From` analogue) distinct from the fallible one (a `TryFrom` or
     `checked_cast` analogue returning or throwing per the target's policy).
   * Reject or range-check non-basis builtin constructor arguments, so that `u8(300)` and
     `bounded_uint<0, 100>(300)` cannot truncate.
   * Restrict conversion targets to integer types (K-02).
   * Fix the boundary defects: K-01 and K-03 to K-06 (S1), and K-19 (S2).
2. **Make every claim match its evidence.**
   * Remove "consteval-enforced".
   * Say plainly that the runtime path of `u8` to `u64` uses compiler builtins and intrinsics outside the proof.
     Either verify the shipped C++ (bounded model checking of the headers, or the exhaustive 8- and 16-bit
     sweeps the review ran, kept in CI), or limit "verified" to "the detection predicates were proven in a
     model". Ship Why3 session files and replay them in CI. Fix `is_true_zero` (K-14, K-24).
   * Restate the performance target, with stream-shape figures as the headline.
   * For the CVE corpus: drop the confidence intervals and McNemar, or draw a random sample; replace the 13
     templated CWE-681 entries with real reductions, or count them once; fix CVE-2021-27219; and add a baseline
     of `-Wall -Wconversion` with Clang's integer sanitizers and at least one other checked-arithmetic library.
   * Rescore the probes with SafeNumerics' `automatic` and trap policies, and with its results stored into the
     declared type.
3. **Cut scope for this review, and fix the remaining S1s.**
   * Move SIMD (K-13, K-39), random (K-31 and the Distribution requirements), cmath (K-12), compile-time checks
     (K-26, K-40 to K-48) and the module to a later submission, or mark them experimental.
   * Fix K-07, K-08, K-10 and K-11, plus the upstream K-09 and K-15 to K-18 that are reachable through the
     documented API.
4. **Make the no-exceptions story true.**
   * Compile under `-fno-exceptions` (K-30).
   * Make conversions, stream extraction and bounded types follow a policy. Give bounded types a policy
     parameter.
   * Make `strict` call `std::abort` or a user hook rather than `std::exit`.
   * Fix `noexcept` lies (K-20).
5. **Floats.**
   * Add unary minus and compound assignment.
   * Rename `sat_f32`/`sat_f64` (for example `ieee_f32`).
   * Stop using `std::underflow_error` for negative overflow.
   * Offer an opt-in finite-at-construction mode.
   * Document the floating-point environment.
6. **Generic programming.**
   * Publish concepts and traits outside `detail::`.
   * Make disallowed operations detectable (`= delete` or constraints) so that `requires` yields `false`.
   * Include `limits.hpp` from the type headers.
   * Give mixed signedness a targeted diagnostic.
7. **Semantics I would ask the author to reconsider, with a written rationale if kept.**
   * The left-shift frontier: error only when bits are lost.
   * `is_modulo` reporting `true` for non-wrapping types.
   * The always-on optimizer assumption in bounded types: make it opt-in, or document the precondition.
   * A host-side sticky checked type, in the manner of `CheckedNumeric`.
8. **Positioning.**
   * Justify coexistence with Boost.SafeNumerics on the merits, and choose a name that cannot be confused with
     it.
   * Align the call-site family with C++26 saturation arithmetic, and avoid `widening_mul` and `std::pair`
     results colliding with P3161.
9. **Fix the documentation errors listed in section 6.**
