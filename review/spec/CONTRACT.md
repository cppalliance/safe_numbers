# Boost.SafeNumbers contract

Ground truth for the adversarial review (PLAN 6.1). Every hunter and validator reads this file.
Library commit: bf074d6 (branch develop). Extracted in mode `extract`.
Answers to Q-01 through Q-20 were folded in on 2026-12-11 (mode `answers`). No clause is `OPEN`.

## 0. How to read this file

**Clause format.** PLAN 10.1, with one change: the header separator is an ASCII colon
(`### C.UINT.ADD.1: title`) because the repository rules forbid non-ASCII characters. Ids are unchanged.

**Status.**

- `DOC`: a doc page states it. The cited doc line is the authority.
- `DERIVED`: only tests, Why3 models or code establish it. A divergence from a `DERIVED` clause is a
  lead, and the validator must decide whether it harms a `DOC` clause before confirming.
- `OPEN(Q-nn)`: not settled. See `OPEN_QUESTIONS.md`. Do not file a finding that depends only on an
  `OPEN` clause; file it as `SPEC-GAP` and name the question. After the answers pass no clause has
  this status.
- `ANSWERED(Q-nn)`: Matt settled it by answering question `Q-nn` in `OPEN_QUESTIONS.md`. The answer is
  the authority: it outranks the docs, the Why3 models, the tests and the code, and a finding may
  cite the clause exactly as it cites a `DOC` clause. A clause that folds two answers is written
  `ANSWERED(Q-06, Q-07)`.
- `DOC; ANSWERED(Q-nn)`: a `DOC` clause in which an answer settled, added or changed one part. That
  part starts with "Answer (Q-nn):" in the statement. The rest keeps its `DOC` standing.
- A `DOC` clause may contain a sentence or parenthesis marked `DERIVED`. That part has `DERIVED`
  standing only: the docs do not state it. Validators must check which part a claim relies on.
  The same holds inside an `ANSWERED` clause for a part marked `DOC` or `DERIVED`.
- "Not settled" inside an `ANSWERED` clause marks a point the answer left open. It is not part of
  the contract: do not file a finding that rests on it alone (use `SPEC-GAP` and quote the sentence).
- "Observed today" inside an `ANSWERED` clause reports what a probe showed when the contract was
  extracted. It describes the code, not the contract. Where it contradicts the statement it is a
  lead for a finding, which a hunter must still reproduce.

**Evidence precedence.** Matt's answers (`ANSWERED`) > docs > Why3 models > tests > implementation.

**Notation.**

- `U` = `u8 u16 u32 u64 u128`. `S` = `i8 i16 i32 i64 i128`. `F` = `f32 f64`.
- `N` = bit width. `MAX`, `MIN` = limits of the basis type. `R` = exact mathematical result.
- `wrap(R)` = the value congruent to `R` modulo `2^N` that lies in the range of the type.
- "policy forms" of a type family: the default (`throw_exception`), `sat_*` (`saturate`),
  `strict_*` (`strict`, integers only) and `basic_*<H>` with a user handler `H`.
- `exit` = `std::exit(EXIT_FAILURE)`.
- Paths: `doc/` = `doc/modules/ROOT/pages/`, `inc/` = `include/boost/safe_numbers/`.

**Oracle names.**

- `cpp_int`: PLAN 2.1 exact oracle.
- `policy-table`: the op x policy tables C.UINT.TABLE.1 and C.SINT.TABLE.1.
- `ieee`: PLAN 2.3 independent classifier plus the bare operation. Both sides are built with the same
  FP contraction setting, `-ffp-contract=off` unless a clause says otherwise (Q-03, C.FLOAT.ENV.1).
- `differential`: PLAN 2.4 pairs.
- `TU fails to compile`: a translation unit that uses the construct must be rejected by the
  compiler. Do not use a `requires` expression or a type trait as the oracle unless the clause says
  so: most rejections are a `static_assert` inside a function body (see C.API.MECH.1).
- `TU compiles`: the construct must be accepted.

**Scope notes.**

- CUDA and SYCL device paths are out of scope unless lane L13 runs (PLAN 1). Their pages map to
  the single clause C.API.DEVICE.1.
- Messages are stated where the docs or an example output show them. Other messages are `DERIVED`
  and a wrong message alone is at most S4.

**Answers that change an oracle or the scope.** Read these before building a sweep or filing.

- Left shift (Q-01): the error set of `<<`, `<<=` and every `*_shl` function is the documented
  formula `bit_width(lhs) + rhs >= N`, not representability (C.UINT.SHL.1). This overrides PLAN 2.1
  and the `cpp_int` representability rule for left shifts, scalar and SIMD.
- Fast math (Q-02): a translation unit built with `-ffast-math`, `-ffinite-math-only` or `/fp:fast` is
  out of contract for every float clause (C.FLOAT.FASTMATH.1). This applies to all of C.FLOAT.*,
  C.CMATH.*, C.SIMD.FLOAT.*, the `bounded_float` clauses and the float text conversions without being
  repeated in each.
- Float environment (Q-03): the float clauses hold in the default floating-point environment, with
  the reference built with the same contraction setting as the library side (C.FLOAT.ENV.1). The
  `-ffp-contract=off` of PLAN 2.3 on the oracle side satisfies this only when the library side is
  built with the same setting.
- Rejections (Q-09): `TU fails to compile` is the oracle for a disabled operation, unless the clause
  names a trait. What a trait or a `requires` expression reports about one is otherwise not a
  finding (C.API.MECH.1). This overrides the `requires` technique of PLAN 2.6 for rejection checks.
- Required API that is missing today (Q-14, Q-15, Q-17): `shl<overflow_policy::widen>`, safe types
  as bounds, and direct `static_cast` between safe integer types are part of the contract although
  the library rejects or mishandles them today (C.POLICY.WIDEN.2, C.BOUNDED.BOUNDTYPES.1,
  C.CONV.SAFE2SAFE.1).
- Bounded policies (Q-19): the bounded types are meant to gain policy options. Their absence is a
  recorded gap and is out of scope for the hunt (C.BOUNDED.POLICY.1).

---

## 1. POLICY

### C.POLICY.ENUM.1: the policy enumeration
Applies to: `overflow_policy`
Statement: `overflow_policy` has exactly the enumerators `throw_exception`, `saturate`, `overflow_tuple`,
           `checked`, `strict`, `widen`. The plain aliases (`u8`, `i32`, `f64`, ...) use `throw_exception`.
Status: DOC
Source: doc/policies.adoc:33-41, :18
Oracle: TU compiles

### C.POLICY.TYPE.1: which policies can live in a type
Applies to: `detail::unsigned_integer_basis`, `detail::signed_integer_basis`, `detail::float_basis`
Statement: `throw_exception` and `saturate` are valid type-level policies for U, S and F. `strict` is valid
           for U and S only. Requesting `overflow_tuple`, `checked` or `widen` as a type-level policy is a
           compile error. Requesting `strict` for a float basis is a compile error.
           DERIVED (tests only): a non-policy, non-handler NTTP (for example `3`, or a tag object such
           as `saturating{}`) is a compile error.
Status: DOC
Source: doc/policies.adoc:108-110; test/compile_fail_policy_checked_type.cpp,
        compile_fail_policy_overflow_tuple_type.cpp, compile_fail_policy_widen_type.cpp,
        compile_fail_strict_float_type.cpp, compile_fail_policy_wrong_kind.cpp, compile_fail_handler_tag_nttp.cpp
Oracle: TU fails to compile

### C.POLICY.ALIAS.1: alias identities
Applies to: `basic_u8`..`basic_u128`, `basic_i8`..`basic_i128`, `basic_f32`, `basic_f64`
Statement: `basic_X<>` is exactly `X`. `basic_X<saturating>` is exactly `sat_X`. `basic_X<strict>` is exactly
           `strict_X` (integers). Any other type argument selects a user handler.
           `T::error_policy` is a static member equal to the active policy
           (`sat_u8::error_policy == overflow_policy::saturate`).
Status: DOC
Source: doc/policies.adoc:134-135, :247
Oracle: `std::is_same_v` static assertions

### C.POLICY.EQUIV.1: operator on a policy type equals the named free function
Applies to: every operator `+ - * / %`, `<< >>` (U only), `++ --`, compound assignment and unary minus (S only)
            on `sat_*` and `strict_*` types
Statement: The operator returns the same value, or produces the same error response, as the corresponding
           named free function on the same operands: `sat_u8 + sat_u8` is `saturating_add`,
           `strict_i32 / strict_i32` is `strict_div`. Edge cases included: division and modulo by zero
           throw `std::domain_error` under `saturate`; `sat_i8{-128} / sat_i8{-1} == sat_i8{127}`.
           `++`, `--`, compound assignment and unary minus follow the policy as well.
Status: DOC
Source: doc/policies.adoc:103-105
Oracle: differential (type-level operator vs free function), then policy-table

### C.POLICY.EQUIV.2: generic policy-parameterized functions
Applies to: `add sub mul div mod` (U and S), `shl shr` (U), with `Policy` an `overflow_policy` template argument
Statement: `op<Policy>(a, b)` dispatches to the corresponding named function and has the result type:
           `T` for `throw_exception`, `saturate`, `strict`; `std::pair<T, bool>` for `overflow_tuple`;
           `std::optional<T>` for `checked`; the next wider type for `widen` (`add` and `mul`).
           Answer (Q-14): `shl<overflow_policy::widen>` is meant to be supported as well, and
           `shr<overflow_policy::widen>` must not compile. C.POLICY.WIDEN.2 says what is and what is
           not settled about them.
           The call-site policy wins over the type's policy:
           `add<overflow_policy::throw_exception>(sat_a, sat_b)` throws on overflow.
Status: DOC; ANSWERED(Q-14)
Source: doc/policies.adoc:458-508, :237; OPEN_QUESTIONS.md Q-14
Oracle: differential (generic vs named function), then policy-table

### C.POLICY.EQUIV.3: named free functions accept every policy form and keep it
Applies to: `saturating_* overflowing_* checked_* strict_* widening_*` on U and S policy forms
Statement: A named free function accepts operands of any policy form and behaves by its own name, not by
           the operand's policy. The safe type inside the result keeps the operand's policy:
           `overflowing_add(sat_u8{200}, sat_u8{100})` returns `std::pair<sat_u8, bool>`.
Status: DOC
Source: doc/policies.adoc:236
Oracle: `decltype` static assertions; policy-table

### C.POLICY.NOEXCEPT.1: noexcept follows the policy
Applies to: operators of U, S, F policy forms; named and generic free functions
Statement: `noexcept(expr)` must be:
           (a) `false` for every arithmetic and shift operator, `++`, `--`, and S unary minus on
               `throw_exception` types;
           (b) `true` for `+ - *`, shifts, `++ --`, unary minus on `saturate` types, `false` for their `/ %`;
           (c) `true` for every operation on `strict` types;
           (d) `saturating_add/sub/mul`: `true`; `saturating_div/mod`: `false`;
           (e) `overflowing_add/sub/mul`: `true`; `overflowing_div/mod` on integers: `false`;
           (f) every `checked_*`, `strict_*`, `widening_*` function: `true`;
           (g) every named shift function (`saturating_shl` ... `strict_shr`): `true`;
           (h) bitwise `~ & | ^` and their compound forms on U: `true`;
           (i) every operator on `sat_f32`, `sat_f64`: `true`; float `overflowing_*`: `true`.
Status: DOC
Source: doc/policies.adoc:46-80, :241, :366, :388, :456; unsigned_integers.adoc:454, :528; simd.adoc:326
Oracle: `static_assert(noexcept(...))`

### C.POLICY.NOEXCEPT.2: generic functions
Applies to: `add sub mul shl shr` and `div mod` with an explicit `Policy`
Statement: `add<P> sub<P> mul<P> shl<P> shr<P>` are `noexcept` exactly when `P != throw_exception`.
           `div<P> mod<P>` are `noexcept` exactly when `P` is `checked` or `strict`.
           This clause makes no statement for `P == widen` on `shl` and `shr`: see C.POLICY.WIDEN.2.
Status: DERIVED
Source: inc/detail/unsigned_integer_basis.hpp:2838, :2962, :3038; inc/detail/signed_integer_basis.hpp:3199, :3321;
        consistent with doc/policies.adoc:46-80
Oracle: `static_assert(noexcept(...))`

### C.POLICY.CONV.1: conversions and extraction ignore the policy
Applies to: every conversion operator to a builtin type and `operator>>` of every policy form
Statement: Conversions and stream extraction always throw on error, whatever the type's policy.
           A `sat_*` or `strict_*` or handler type does not clamp, exit or call the handler there.
           Answer (Q-07): for `operator>>` the errors that throw are a `-` read into an unsigned type
           (C.IO.IN.2) and an out-of-domain number read into a bounded type. A number that does not
           fit a non-bounded target may be reported through the fail bit instead of an exception,
           and invalid text sets the fail bit without throwing (C.IO.IN.3, C.IO.IN.4). In no case
           does the type's policy change the response.
           Answer (Q-17): the direct conversions between two safe integer types (C.CONV.SAFE2SAFE.1)
           are the one place where the answer allows two responses: an invalid conversion must
           "throw (or follow the policy)".
Status: DOC; ANSWERED(Q-07, Q-17)
Source: doc/policies.adoc:106; simd.adoc:119-120; OPEN_QUESTIONS.md Q-07, Q-17
Oracle: policy-independent check against C.CONV.* and C.IO.*

### C.POLICY.CONSTEXPR.1: constant evaluation per policy
Applies to: all operators and named functions
Statement: Under `throw_exception` and `strict`, an operation that errors during constant evaluation is a
           compile error. Under `saturate`, overflow yields the clamped value in a constant expression
           (`constexpr sat_u8 x {sat_u8{255} + sat_u8{1}};` yields 255); division or modulo by zero is still
           a compile error. `checked_*` evaluate to their defined value, and so do `overflowing_*`
           except integer `overflowing_div` and `overflowing_mod` with a zero divisor, which throw and
           are therefore compile errors (DERIVED: this sentence follows from the policy table, the docs
           give only the `sat_u8` example).
           A handler that returns a value works in constant expressions; a handler that throws makes the
           constant-evaluated error a compile error.
Status: DOC
Source: doc/policies.adoc:194, :242-243; design.adoc:48-58
Oracle: constant-evaluability probe (PLAN 2.6); differential constexpr vs runtime

### C.POLICY.STRICT.1: strict terminates with EXIT_FAILURE
Applies to: `strict_*` types and `strict_*` functions (U and S)
Statement: On any error (overflow, underflow, division or modulo by zero, shift overflow, `MIN / -1`,
           `MIN % -1`, `-MIN`, `++` at MAX, `--` at MIN) the process ends through `std::exit(EXIT_FAILURE)`.
           No exception is thrown and no value is returned. On success the exact result is returned.
           `strict` types are host only.
Status: DOC
Source: doc/policies.adoc:71-74, :338-366, :442-454, :244; signed_integers.adoc:232-243
Oracle: child process exit status equals EXIT_FAILURE; no output after the failing operation

### C.POLICY.WIDEN.1: widening functions
Applies to: `widening_add`, `widening_mul` on `u8 u16 u32 u64` and `i8 i16 i32 i64` (any policy form)
Statement: The result is the exact sum or product in the next wider type of the same signedness
           (8 to 16, 16 to 32, 32 to 64, 64 to 128) and the same policy form. No error is possible.
           Both are `noexcept`. Using them with `u128` or `i128` is a compile error.
           There is no `widening_sub`, `widening_div` or `widening_mod`, and no named widening shift
           function (policies.adoc:393).
           Answer (Q-14): the generic `shl<overflow_policy::widen>` is meant to be supported
           (C.POLICY.WIDEN.2). The answer does not say that a named `widening_shl` must exist: its
           absence is not a finding.
Status: DOC; ANSWERED(Q-14)
Source: doc/policies.adoc:368-388, :393; signed_integers.adoc:245-255; OPEN_QUESTIONS.md Q-14
Oracle: cpp_int; `decltype` static assertion; TU fails to compile for 128-bit

### C.POLICY.WIDEN.2: widen with the generic functions
Applies to: `sub<widen> div<widen> mod<widen> shl<widen> shr<widen>`
Statement: DOC: `sub<overflow_policy::widen>`, `div<overflow_policy::widen>` and
           `mod<overflow_policy::widen>` are compile errors.
           Answer (Q-14), which matches neither option as written:
           (a) `shr<overflow_policy::widen>` must be a compile error as well: a widening right shift
               makes no sense.
           (b) `shl<overflow_policy::widen>` is meant to be supported. It must compile, no call to it
               may have undefined behavior, and it must not return a value different from the exact
               `lhs * 2^rhs` without reporting an error. For `shl` this overrides the sentence "The
               `widen` policy is not supported for `shl` or `shr`" (policies.adoc:485).
           Observed today (leads, see D-14): `shr<widen>` compiles. `shl<widen>(u8{1}, u8{1})` compiles
           and returns a `u8`, and when the C.UINT.SHL.1 condition holds the helper's error branch
           ends in `BOOST_SAFE_NUMBERS_UNREACHABLE`.
           Not settled by the answer; do not file on these points alone: the result type of
           `shl<widen>` (the next wider type is the reading by analogy with `add` and `mul`); its
           error condition, and its response when `lhs * 2^rhs` does not fit that type; whether the
           formula of C.UINT.SHL.1 applies to it; its `noexcept`; the 128-bit types.
Status: ANSWERED(Q-14)
Source: OPEN_QUESTIONS.md Q-14; doc/policies.adoc:393, :485;
        inc/detail/unsigned_integer_basis.hpp:2280-2283, :2406-2409, :2911-2914, :3035-3049
Oracle: TU fails to compile (`sub`, `div`, `mod` and `shr` with `widen`); TU compiles (`shl<widen>`);
        UBSan and `-O0` vs `-O2` differential on `shl<widen>` with operands in the C.UINT.SHL.1 error
        set; cpp_int for any value it returns

### C.POLICY.MIX.1: policies do not mix
Applies to: binary operators, comparisons and named functions with operands of different policy forms
Statement: See C.API.MIXPOLICY.1. Listed here because the policy page states it.
Status: DOC
Source: doc/policies.adoc:223-234
Oracle: TU fails to compile

---

## 2. HANDLER

### C.HANDLER.CONCEPT.1: what a handler is
Applies to: the type argument `H` of `basic_*<H>`
Statement: `H` must be an empty class whose `on_error` is callable on a `const H` with
           `(error_kind, BasisType, const char*)` and returns exactly `BasisType`. A stateful handler, a
           handler with another signature, or one returning another type is a compile error.
Status: DOC
Source: doc/policies.adoc:163-167; test/compile_fail_handler_stateful.cpp, compile_fail_handler_bad_signature.cpp
Oracle: TU fails to compile; TU compiles for the documented `wrapping_handler`

### C.HANDLER.RESULT.1: the handler decides the result
Applies to: every operator of `basic_*<H>` (U, S, F)
Statement: When an operation fails, `on_error` is called and the value it returns becomes the result of the
           operation (for `++ -- op=` it becomes the stored value). If `on_error` throws or terminates, that
           is what the operation does. When the operation does not fail, `on_error` is not called and the
           result is the exact result (integers) or the IEEE result (floats).
Status: DOC
Source: doc/policies.adoc:139, :167
Oracle: recording handler (PLAN 6.2 item 6) plus cpp_int or ieee

### C.HANDLER.CALLS.1: one call per failed operation
Applies to: every operator of `basic_*<H>`
Statement: `on_error` is called exactly once per failed scalar operation.
Status: DERIVED
Source: inc/detail/unsigned_integer_basis.hpp:667-670; test/test_user_defined_handler.cpp;
        simd.adoc:37 states the per-lane form
Oracle: recording handler call count

### C.HANDLER.KIND.1: error kind and message
Applies to: every operator of `basic_*<H>`
Statement: The `error_kind` argument is `overflow`, `underflow` or `divide_by_zero` for integers, and
           additionally `nan_operation` or `invalid_operation` for floats. The message argument is the same
           string the throwing policy uses for that failure. The kind per failure is given in
           C.UINT.TABLE.1, C.SINT.TABLE.1 and C.FLOAT.HANDLER.1. `-MIN` reports `overflow` (DOC).
           DERIVED (code, header comment and tests): modulo by zero reports `divide_by_zero`;
           `MIN / -1` and `MIN % -1` report `overflow`; `++` at MAX reports `overflow` and `--` at the
           minimum reports `underflow`.
Status: DOC
Source: doc/policies.adoc:169; simd.adoc:287; inc/overflow_policy.hpp:22-32 (modulo by zero note);
        inc/detail/signed_integer_basis.hpp:2302, :2541, :2601; test/test_user_defined_handler.cpp:59-63, :171-189
Oracle: recording handler

### C.HANDLER.FALLBACK.1: fallback value handed to the handler
Applies to: every operator of `basic_*<H>`
Statement: The value argument of `on_error` is:
           (a) integer add, sub, mul, `++`, `--`, unary minus, `MIN / -1`: `wrap(R)`
               (so `++` at MAX passes MIN, `--` at MIN passes MAX, `-MIN` and `MIN / -1` pass MIN);
           (b) integer division or modulo by zero: the dividend (left operand);
           (c) integer `MIN % -1`: `0`;
           (d) unsigned shift error: `lhs << (rhs mod N)` or `lhs >> (rhs mod N)`, truncated to N bits;
           (e) every float operator: the raw IEEE 754 result.
           Returning the argument unchanged therefore gives wrapping semantics.
Status: DOC
Source: doc/policies.adoc:170-189
Oracle: recording handler compared with cpp_int `wrap`

### C.HANDLER.MIX.1: handler types do not mix
Applies to: `basic_*<H>` with any other policy form or another handler
Statement: Operations and comparisons between a handler type and a type with another policy or another
           handler are compile errors.
Status: DOC
Source: doc/policies.adoc:195; test/compile_fail_handler_mixed_policy.cpp
Oracle: TU fails to compile

### C.HANDLER.NOEXCEPT.1: noexcept follows on_error
Applies to: every operator of `basic_*<H>`
Statement: An operator is `noexcept` exactly when the handler's `on_error` is `noexcept`.
Status: DOC
Source: doc/policies.adoc:193
Oracle: `static_assert(noexcept(...))` with a noexcept and a potentially throwing handler

### C.HANDLER.WIDTH.1: every width
Applies to: `basic_u8`..`basic_u128`, `basic_i8`..`basic_i128`, `basic_f32`, `basic_f64`
Statement: Handlers work with every width including the 128-bit types, with the same rules.
Status: DOC
Source: doc/policies.adoc:197
Oracle: recording handler on 128-bit types

---

## 3. UINT

### C.UINT.TYPES.1: types and ranges
Applies to: U and their `sat_`, `strict_`, `basic_*<H>` forms
Statement: `u8 u16 u32 u64 u128` wrap `std::uint8_t std::uint16_t std::uint32_t std::uint64_t` and
           `boost::int128::uint128`, with ranges `[0, 2^N - 1]`. Each exposes `basis_type`.
           A value of a safe type is always exactly its numeric value.
Status: DOC
Source: doc/unsigned_integers.adoc:16-26; design.adoc:66
Oracle: static assertions on `basis_type` and limits

### C.UINT.CTOR.1: construction
Applies to: U, all policy forms
Statement: Default construction yields 0 and is `noexcept`. Construction from `basis_type` is `explicit`,
           `noexcept`, and stores the value unchanged. Both are `constexpr`.
Status: DOC
Source: doc/unsigned_integers.adoc:295-311
Oracle: value round trip through `static_cast<basis_type>`

### C.UINT.CTOR.2: construction from a builtin that is not the basis type
Applies to: U and S, all policy forms; `bounded_uint`, `bounded_int` underlying constructors
Statement: Answer (Q-04): allowed. A parenthesized construction (or a `static_cast`) from a builtin
           type that converts implicitly to the basis type compiles: `u8(300)`, `u8(-1)`, `u32(3.9)`,
           `i8(-1000)`, `bounded_uint<0U, 100U>(300)`. The docs promise only that construction is
           explicit. The argument is converted to the basis type by the language's builtin
           conversion in the caller's expression, and the safe type then stores (or, for a bounded
           type, validates) the converted value: `u8(300) == u8{44}`, `u32(3.9) == u32{3}`,
           `i8(-1000) == i8{24}`, `u8(-1) == u8{255}`, and `bounded_uint<0U, 100U>(300)` holds 44.
           The silent truncation is the caller's builtin conversion and is not a finding; hunters
           record it once as a design note. Whatever that builtin conversion does, including for a
           floating argument outside the range of the basis type, happens in the caller's
           expression and is not a library finding.
           The safe type's own contract starts at the converted value: a bounded constructor still
           throws when the converted value is outside `[Min, Max]` (C.BOUNDED.CTOR.1).
           Unchanged: construction from `bool` is rejected (C.API.BOOL.1); brace construction from an
           out-of-range constant is ill-formed by the language narrowing rule; the float types
           reject every argument that is not the exact basis type (C.API.FLOATCTOR.1).
Status: ANSWERED(Q-04)
Source: OPEN_QUESTIONS.md Q-04; doc/design.adoc:36-37; unsigned_integers.adoc:311; contrast floats.adoc:111-121;
        review/scratch/contract/p03_multi.cpp (TEST 9); review/scratch/contract/p02_conv.cpp
Oracle: none for the truncation. Value round trip against the builtin conversion of the argument

### C.UINT.TABLE.1: op x policy outcome table (unsigned)
Applies to: U, every policy form, operators and named functions
Statement: With exact result `R` and operands `a`, `b`. A cell is what must happen when the error
           condition holds. When it does not hold, every policy returns `R`
           (`overflow_tuple`: `(R, false)`; `checked`: an engaged optional holding `R`).

| Op | Error condition | throw_exception | saturate | overflow_tuple | checked | strict | handler (kind, fallback) |
|---|---|---|---|---|---|---|---|
| `+` | `a + b > MAX` | `std::overflow_error` "Overflow detected in uN addition" | `MAX` | `(wrap(R), true)` | `nullopt` | exit | overflow, `wrap(R)` |
| `-` | `a < b` | `std::underflow_error` "Underflow detected in uN subtraction" | `0` | `(wrap(R), true)` | `nullopt` | exit | underflow, `wrap(R)` |
| `*` | `a * b > MAX` | `std::overflow_error` "Overflow detected in uN multiplication" | `MAX` | `(wrap(R), true)` | `nullopt` | exit | overflow, `wrap(R)` |
| `/` | `b == 0` | `std::domain_error` "Unsigned uN division by zero" | throws `std::domain_error` | throws `std::domain_error` | `nullopt` | exit | divide_by_zero, `a` |
| `%` | `b == 0` | `std::domain_error` "Unsigned uN modulo by zero" | throws `std::domain_error` | throws `std::domain_error` | `nullopt` | exit | divide_by_zero, `a` |
| `<<` | the formula of C.UINT.SHL.1 | `std::overflow_error` "Left shift past the end of uN type width" | `MAX` | `(wrap(a * 2^b), true)` | `nullopt` | exit | overflow, `(a << (b mod N)) mod 2^N` |
| `>>` | `b >= N` | `std::overflow_error` "Right shift past the end of uN type width" | `0` | `(0, true)` | `nullopt` | exit | overflow, `a >> (b mod N)` |
| `++` | value `== MAX` | `std::overflow_error` "Overflow detected in uN increment" | stays `MAX` | n/a | n/a | exit | overflow, `0` |
| `--` | value `== 0` | `std::underflow_error` "Underflow detected in uN decrement" | stays `0` | n/a | n/a | exit | underflow, `MAX` |

           `/` and `%` cannot overflow: `overflowing_div` and `overflowing_mod` always return flag `false`.
           `widen` (`add` and `mul`): the exact `R` in the next wider type, never an error.
           Answer (Q-01): the `<<` row is entered on the formula of C.UINT.SHL.1, not on
           representability, so its cells also apply to inputs whose exact result fits
           (`u8{1} << u8{7}`).
           Answer (Q-14): for `shl<widen>` and `shr<widen>` see C.POLICY.WIDEN.2.
           Exception types, clamp values, flags and `nullopt` are DOC. Handler kinds and fallbacks are
           DOC (C.HANDLER.*). Messages other than "Overflow detected in u8 addition",
           "Underflow detected in u16 subtraction" and "Overflow detected in u32 multiplication" are DERIVED.
Status: DOC; ANSWERED(Q-01, Q-14)
Source: doc/policies.adoc:46-80, :249-456, :527-577; unsigned_integers.adoc:379-385, :456-459, :492-512,
        :541-542; design.adoc:123; cuda.adoc:91; simd.adoc:375;
        messages: inc/detail/unsigned_integer_basis.hpp:229-452; OPEN_QUESTIONS.md Q-01, Q-14
Oracle: cpp_int plus this table; for `<<` the error set is the formula of C.UINT.SHL.1

### C.UINT.ADD.1: throwing addition
Applies to: U; `add<throw_exception>` on any policy form
Statement: Returns `a + b` when it is `<= MAX`; otherwise throws `std::overflow_error`.
           In constant evaluation the error is a compile error.
Message: "Overflow detected in uN addition"
Status: DOC
Source: doc/unsigned_integers.adoc:381; design.adoc:74-80, :123
Oracle: cpp_int

### C.UINT.SUB.1: throwing subtraction
Applies to: U; `sub<throw_exception>`
Statement: Returns `a - b` when `a >= b`; otherwise throws `std::underflow_error`.
Message: "Underflow detected in uN subtraction"
Status: DOC
Source: doc/unsigned_integers.adoc:382; policies.adoc:538-540
Oracle: cpp_int

### C.UINT.MUL.1: throwing multiplication
Applies to: U; `mul<throw_exception>`
Statement: Returns `a * b` when it is `<= MAX`; otherwise throws `std::overflow_error`.
           For `u128` overflow holds exactly when `b != 0` and `a > floor((2^128 - 1) / b)`.
Message: "Overflow detected in uN multiplication"
Status: DOC
Source: doc/unsigned_integers.adoc:383; verification.adoc:26-33; test/theorems/unsigned_integers.why:138-147
Oracle: cpp_int

### C.UINT.DIV.1: throwing division and modulo
Applies to: U; `div<throw_exception>`, `mod<throw_exception>`
Statement: `a / b` returns `floor(a / b)` and `a % b` returns `a - b * floor(a / b)` when `b != 0`.
           When `b == 0` both throw `std::domain_error`. No other input errors.
Message: "Unsigned uN division by zero", "Unsigned uN modulo by zero"
Status: DOC
Source: doc/unsigned_integers.adoc:384-385; verification.adoc:35-39
Oracle: cpp_int

### C.UINT.SAT.1: saturating functions and sat types
Applies to: `saturating_add sub mul div mod` on U; operators of `sat_u*`
Statement: add and mul clamp to `MAX`; sub clamps to `0`; div and mod return the exact result and throw
           `std::domain_error` when the divisor is 0.
Status: DOC
Source: doc/policies.adoc:253-279
Oracle: cpp_int plus policy-table

### C.UINT.OVF.1: overflowing functions
Applies to: `overflowing_add sub mul div mod` on U
Statement: Return `(wrap(R), flag)` where `flag` is true exactly when `R` is outside `[0, MAX]`.
           div and mod return `(R, false)` and throw `std::domain_error` when the divisor is 0.
Status: DOC
Source: doc/policies.adoc:281-308
Oracle: cpp_int plus policy-table

### C.UINT.CHK.1: checked functions
Applies to: `checked_add sub mul div mod` on U
Statement: Return an engaged optional holding `R` when `R` is representable, and `std::nullopt` on
           overflow, underflow or a zero divisor. They never throw.
Status: DOC
Source: doc/policies.adoc:310-336
Oracle: cpp_int plus policy-table

### C.UINT.STRICT.1: strict functions
Applies to: `strict_add sub mul div mod shl shr` on U; operators of `strict_u*`
Statement: Return `R` when no error; otherwise C.POLICY.STRICT.1.
Status: DOC
Source: doc/policies.adoc:338-366, :442-454
Oracle: child process exit status

### C.UINT.SHL.1: left shift error condition
Applies to: `<<`, `<<=`, `saturating_shl overflowing_shl checked_shl strict_shl shl<P>` on U
Statement: Answer (Q-01): the documented formula is the contract. A left shift is an error exactly
           when `bit_width(lhs) + rhs >= N`, where `N` is `std::numeric_limits<BasisType>::digits`
           (this includes every `rhs >= N`).
           The condition is not representability of the result:
           (a) `u8{1} << u8{7}` (exact result 128, which fits) is an error, and so is every input
               with `bit_width(lhs) + rhs == N`;
           (b) a value with its top bit set is an error for every `rhs`, including 0:
               `u8{0x80} << u8{0}` is an error;
           (c) `lhs == 0` is an error only when `rhs >= N`.
           When the condition does not hold, the result is `lhs * 2^rhs` and no error is reported.
           When it holds, the response is that of C.UINT.SHL.2 under every policy, whether or not
           `lhs * 2^rhs` fits the type. A value returned without an error for an input inside the
           error set is a finding, and so is an error for an input outside it.
Status: ANSWERED(Q-01)
Source: OPEN_QUESTIONS.md Q-01; doc/policies.adoc:397; unsigned_integers.adoc:458, :464; simd.adoc:239-241;
        inc/detail/unsigned_integer_basis.hpp:2245-2250; test/test_unsigned_bitwise_ops.cpp:209-216
        (the tests assert neither outcome at `bit_width(lhs) + rhs == digits`)
Oracle: the formula for the error set, cpp_int for the value. This overrides PLAN 2.1 for left
        shifts: a sweep that uses representability falsely reports every `bit_width(lhs) + rhs == N`
        input and every `lhs` with the top bit set

### C.UINT.SHL.2: left shift responses
Applies to: as C.UINT.SHL.1
Statement: On the error condition: `throw_exception` throws `std::overflow_error`; `saturate` returns `MAX`;
           `overflow_tuple` returns the wrapped shifted value and `true`; `checked` returns `nullopt`;
           `strict` exits; a handler receives `(overflow, (lhs << (rhs mod N)) mod 2^N)`.
           The wrapped value of `overflowing_shl` is `(lhs * 2^rhs) mod 2^N`, which is 0 when `rhs >= N`
           (the 0 for `rhs >= N` is DERIVED from inc/detail/unsigned_integer_basis.hpp:2313-2316).
           Answer (Q-01): these responses apply on the formula of C.UINT.SHL.1 also when the exact
           result fits the type. For `u8{1}` shifted by `u8{7}`: the operator throws
           `std::overflow_error`, `saturating_shl` returns `u8{255}`, `checked_shl` returns `nullopt`,
           `overflowing_shl` returns `(u8{128}, true)`, `strict_shl` exits, and a handler receives
           `(overflow, 128)`.
Status: DOC; ANSWERED(Q-01)
Source: doc/policies.adoc:400-454; unsigned_integers.adoc:492-512; policies.adoc:184-185;
        OPEN_QUESTIONS.md Q-01
Oracle: cpp_int plus policy-table, with the C.UINT.SHL.1 formula as the error set

### C.UINT.SHR.1: right shift
Applies to: `>>`, `>>=`, `saturating_shr overflowing_shr checked_shr strict_shr shr<P>` on U
Statement: The error condition is `rhs >= N`. Without error the result is `floor(lhs / 2^rhs)`.
           On error: `throw_exception` throws `std::overflow_error`; `saturate` returns 0;
           `overflow_tuple` returns `(0, true)`; `checked` returns `nullopt`; `strict` exits;
           a handler receives `(overflow, lhs >> (rhs mod N))`.
Status: DOC
Source: doc/policies.adoc:398, :412, :426, :440, :454; unsigned_integers.adoc:459
Oracle: cpp_int plus policy-table

### C.UINT.BITWISE.1: bitwise operators
Applies to: `~ & | ^` and `&= |= ^=` on U, all policy forms
Statement: Operate on the underlying values, cannot fail, and are `noexcept`. `~x` equals `MAX - x`.
Status: DOC
Source: doc/unsigned_integers.adoc:454, :527-528
Oracle: cpp_int bit operations

### C.UINT.INCDEC.1: increment and decrement
Applies to: `++x x++ --x x--` on U, all policy forms
Statement: `++` adds 1 and errors when the value is MAX (`std::overflow_error` under `throw_exception`).
           `--` subtracts 1 and errors when the value is 0 (`std::underflow_error`).
           Other policies respond as in C.UINT.TABLE.1. Prefix forms return a reference to the object;
           postfix forms return the prior value.
Status: DOC
Source: doc/unsigned_integers.adoc:531-542; policies.adoc:105, :554-560
Oracle: cpp_int plus policy-table

### C.UINT.COMPOUND.1: compound assignment
Applies to: `+= -= *= /= %= <<= >>=` on U, all policy forms
Statement: `x op= y` stores what `x op y` returns and has the same error behavior. Operands of another
           width or policy are compile errors (C.API.MIXWIDTH.1, C.API.MIXPOLICY.1).
Status: DOC
Source: doc/unsigned_integers.adoc:412, :527-529; policies.adoc:105
Oracle: differential against the binary operator

### C.UINT.COMPOUND.2: state of the left operand when the operation throws
Applies to: `op=`, `++`, `--` on U and S (throwing forms and throwing handlers); the bounded types
            through C.BOUNDED.COMPOUND.1
Statement: Answer (Q-08): strong guarantee. When `x op= y`, `++x`, `x++`, `--x` or `x--` exits through
           an exception, `x` holds exactly the value it had before the operation. This covers the
           exceptions of the `throw_exception` policy, `/=` and `%=` by zero under `saturate`, and an
           exception thrown by a handler's `on_error`. It is the scalar counterpart of
           C.SIMD.STRONG.1.
           Observed today (code reading): the scalar forms compute before they store.
Status: ANSWERED(Q-08)
Source: OPEN_QUESTIONS.md Q-08; doc/simd.adoc:42 (the vector form);
        inc/detail/unsigned_integer_basis.hpp:1045, :2102-2124
Oracle: read the object after catching the exception and compare it with its prior value

### C.UINT.CMP.1: comparison
Applies to: U, all policy forms, same type on both sides
Statement: `<=>` returns `std::strong_ordering` consistent with the numeric values. `== != < <= > >=` are
           all available, `noexcept` and `constexpr`.
Status: DOC
Source: doc/unsigned_integers.adoc:337-347
Oracle: cpp_int comparison

### C.UINT.UNARY.1: unary plus
Applies to: U, all policy forms
Statement: `+x` returns a copy of `x` and is `noexcept`. Unary minus is rejected (C.API.UNARYMINUS.1).
Status: DOC
Source: doc/unsigned_integers.adoc:552-555
Oracle: value equality

### C.UINT.CONSTEXPR.1: constant evaluation
Applies to: every operation in this section
Statement: Every operation is usable in constant expressions. An operation that would throw is a compile
           error there. An operation that succeeds, saturates, or returns a pair or optional evaluates to
           the same value as at runtime.
Status: DOC
Source: doc/unsigned_integers.adoc:567-570; design.adoc:48-58; policies.adoc:242-243
Oracle: differential constexpr vs runtime (PLAN 2.4); constant-evaluability probe

---

## 4. SINT

### C.SINT.TYPES.1: types and ranges
Applies to: S and their `sat_`, `strict_`, `basic_*<H>` forms
Statement: `i8 i16 i32 i64 i128` wrap `std::int8_t std::int16_t std::int32_t std::int64_t` and
           `boost::int128::int128`, two's complement, ranges `[-2^(N-1), 2^(N-1) - 1]`. Each exposes
           `basis_type`. Construction from `basis_type` is `explicit` and `noexcept`.
           DERIVED: default construction yields 0 (the signed page shows the defaulted constructor but
           does not state the value; inc/detail/signed_integer_basis.hpp:57, :61).
Status: DOC
Source: doc/signed_integers.adoc:16-26, :57-58; verification.adoc:43-45
Oracle: static assertions; value round trip

### C.SINT.TABLE.1: op x policy outcome table (signed)
Applies to: S, every policy form, operators and named functions
Statement: With exact result `R`. "over" means `R > MAX`, "under" means `R < MIN`. When no error
           condition holds every policy returns `R` (`overflow_tuple`: `(R, false)`).

| Op | Error condition | throw_exception | saturate | overflow_tuple | checked | strict | handler (kind, fallback) |
|---|---|---|---|---|---|---|---|
| `+` | over | `std::overflow_error` "Overflow detected in iN addition" | `MAX` | `(wrap(R), true)` | `nullopt` | exit | overflow, `wrap(R)` |
| `+` | under | `std::underflow_error` "Underflow detected in iN addition" | `MIN` | `(wrap(R), true)` | `nullopt` | exit | underflow, `wrap(R)` |
| `-` | over | `std::overflow_error` "Overflow detected in iN subtraction" | `MAX` | `(wrap(R), true)` | `nullopt` | exit | overflow, `wrap(R)` |
| `-` | under | `std::underflow_error` "Underflow detected in iN subtraction" | `MIN` | `(wrap(R), true)` | `nullopt` | exit | underflow, `wrap(R)` |
| `*` | over | `std::overflow_error` "Overflow detected in iN multiplication" | `MAX` | `(wrap(R), true)` | `nullopt` | exit | overflow, `wrap(R)` |
| `*` | under | `std::underflow_error` "Underflow detected in iN multiplication" | `MIN` | `(wrap(R), true)` | `nullopt` | exit | underflow, `wrap(R)` |
| `/` | `b == 0` | `std::domain_error` "Division by zero in iN division" | throws `std::domain_error` | throws `std::domain_error` | `nullopt` | exit | divide_by_zero, `a` |
| `/` | `a == MIN` and `b == -1` | `std::overflow_error` "Overflow detected in iN division" | `MAX` | `(MIN, true)` | `nullopt` | exit | overflow, `MIN` |
| `%` | `b == 0` | `std::domain_error` "Division by zero in iN modulo" | throws `std::domain_error` | throws `std::domain_error` | `nullopt` | exit | divide_by_zero, `a` |
| `%` | `a == MIN` and `b == -1` | `std::overflow_error` "Overflow detected in iN modulo" | `0` | `(0, true)` | `nullopt` | exit | overflow, `0` |
| unary `-` | value `== MIN` | `std::domain_error` "Overflow in iN unary minus operator" | `MAX` | n/a | n/a | exit | overflow, `MIN` |
| `++` | value `== MAX` | `std::overflow_error` "Overflow detected in iN increment" | stays `MAX` | n/a | n/a | exit | overflow, `MIN` |
| `--` | value `== MIN` | `std::underflow_error` "Underflow detected in iN decrement" | stays `MIN` | n/a | n/a | exit | underflow, `MAX` |

           Division truncates toward zero; `a % b` has the sign of `a` and satisfies
           `a == (a / b) * b + a % b`.
           `widen` (add and mul only): exact `R` in the next wider signed type.
           Exception types are DOC, including the `std::domain_error` for `-MIN` and the
           `std::overflow_error` for `MIN / -1` and `MIN % -1`. `checked_mod(MIN, -1) == nullopt` is
           DERIVED (inc/detail/signed_integer_basis.hpp:2707-2710), consistent with
           verification.adoc:66. Messages are DERIVED except "Underflow detected in i32 addition" and
           "Overflow in i32 unary minus operator" (simd.adoc:395, :401).
Status: DOC
Source: doc/signed_integers.adoc:134-146, :187-255; policies.adoc:104, :170-189; verification.adoc:41-66;
        simd.adoc:263-297; partials/probe_results.adoc (P4);
        messages: inc/detail/signed_integer_basis.hpp:244-415, :1091, :1556, :2166, :2191, :2461, :2486, :2758, :2783
Oracle: cpp_int plus this table

### C.SINT.ADDSUB.1: throwing addition and subtraction
Applies to: S; `add<throw_exception>`, `sub<throw_exception>`
Statement: Return `R` when `MIN <= R <= MAX`. Throw `std::overflow_error` when `R > MAX` and
           `std::underflow_error` when `R < MIN`. Detection must agree with the sign predicates of
           verification.adoc:51-52 for every input.
Status: DOC
Source: doc/verification.adoc:47-53; test/theorems/signed_integers.why:410-423; bounded_int.adoc:94-97
Oracle: cpp_int

### C.SINT.MUL.1: throwing multiplication
Applies to: S; `mul<throw_exception>`
Statement: Return `R` when representable; `std::overflow_error` when `R > MAX`; `std::underflow_error` when
           `R < MIN`. For `i128`: overflow exactly when `b != 0` and `|a| > floor(M / |b|)` with
           `M = 2^127 - 1` when the signs agree and `M = 2^127` when they differ, so a product equal to
           `-2^127` is returned and `+2^127` is an error.
Status: DOC
Source: doc/verification.adoc:55-59; test/theorems/signed_integers.why:268-398
Oracle: cpp_int

### C.SINT.DIV.1: throwing division and modulo
Applies to: S; `div<throw_exception>`, `mod<throw_exception>`
Statement: Exactly two inputs are rejected: `b == 0` (`std::domain_error`) and `(MIN, -1)`
           (`std::overflow_error`), for both `/` and `%`. Every other input returns the truncated quotient
           or the matching remainder. (The Why3 model proves the remainder valid for every `b != 0`,
           including `(MIN, -1)`; the rejection of `MIN % -1` is the documented library decision.)
Status: DOC
Source: doc/verification.adoc:61-66; partials/probe_results.adoc (P4); bounded_int.adoc:100-103;
        test/theorems/signed_integers.why:425-434
Oracle: cpp_int

### C.SINT.NEG.1: unary operators
Applies to: S, all policy forms
Statement: `+x` returns a copy, `noexcept`. `-x` returns `-x` when `x != MIN`. For `x == MIN`:
           `throw_exception` throws `std::domain_error`; `saturate` returns `MAX`; `strict` exits;
           a handler receives `(overflow, MIN)`.
Status: DOC
Source: doc/signed_integers.adoc:28, :145-146; simd.adoc:281-287
Oracle: cpp_int plus policy-table

### C.SINT.SAT.1: saturating functions and sat types
Applies to: `saturating_add sub mul div mod` on S; operators of `sat_i*`
Statement: add, sub, mul clamp to `MAX` on overflow and `MIN` on underflow. Division by zero throws
           `std::domain_error`. `MIN / -1` returns `MAX`. `MIN % -1` returns 0. `-MIN` on a `sat_i*` returns `MAX`.
Status: DOC
Source: doc/signed_integers.adoc:28, :187-200; simd.adoc:286
Oracle: cpp_int plus policy-table

### C.SINT.OVF.1: overflowing functions
Applies to: `overflowing_add sub mul div mod` on S
Statement: Return `(wrap(R), flag)` with `flag` true exactly on overflow or underflow. Division by zero
           throws `std::domain_error`. `MIN / -1` returns `(MIN, true)`. `MIN % -1` returns `(0, true)`.
Status: DOC
Source: doc/signed_integers.adoc:202-215
Oracle: cpp_int plus policy-table

### C.SINT.CHK.1: checked functions
Applies to: `checked_add sub mul div mod` on S
Statement: Return `nullopt` on overflow, underflow, division by zero and `MIN / -1`; otherwise an engaged
           optional holding `R`. All are `noexcept`.
Status: DOC
Source: doc/signed_integers.adoc:217-230
Oracle: cpp_int plus policy-table

### C.SINT.STRICT.1: strict functions
Applies to: `strict_add sub mul div mod` on S; operators of `strict_i*`
Statement: Return `R` when no error; otherwise C.POLICY.STRICT.1.
Status: DOC
Source: doc/signed_integers.adoc:232-243
Oracle: child process exit status

### C.SINT.INCDEC.1: increment and decrement
Applies to: `++x x++ --x x--` on S, all policy forms
Statement: `++` errors only at MAX (`std::overflow_error`); `--` errors only at MIN
           (`std::underflow_error`). Other policies as in C.SINT.TABLE.1.
Status: DOC
Source: doc/signed_integers.adoc:124-135
Oracle: cpp_int plus policy-table

### C.SINT.COMPOUND.1: compound assignment
Applies to: `+= -= *= /= %=` on S, all policy forms
Statement: `x op= y` stores what `x op y` returns and has the same error behavior.
           Answer (Q-08): when the operation throws, `x` keeps its prior value (strong guarantee,
           C.UINT.COMPOUND.2).
Status: DOC; ANSWERED(Q-08)
Source: doc/signed_integers.adoc:76-90; policies.adoc:105; OPEN_QUESTIONS.md Q-08
Oracle: differential against the binary operator; read the object after a throw

### C.SINT.CMP.1: comparison
Applies to: S, all policy forms, same type on both sides
Statement: `<=>` returns `std::strong_ordering` consistent with the numeric values; all six comparison
           operators are available and `noexcept`.
Status: DOC
Source: doc/signed_integers.adoc:68-70
Oracle: cpp_int comparison

### C.SINT.NOSHIFT.1: no shift or bitwise functions
Applies to: S
Statement: There are no shift or bitwise operators or named shift functions for signed types
           (see C.API.SIGNEDBIT.1). `shl<P>` and `shr<P>` do not accept signed operands.
Status: DOC
Source: doc/signed_integers.adoc:148-156; simd.adoc:296
Oracle: TU fails to compile

---

## 5. FLOAT

### C.FLOAT.TYPES.1: types and stored values
Applies to: `f32 f64`, `sat_f32 sat_f64`, `basic_f32<H> basic_f64<H>`
Statement: `f32` wraps `float` (binary32) and `f64` wraps `double` (binary64). Each exposes `basis_type`.
           Default construction yields positive zero. Construction from the exact basis type is
           `explicit`, `noexcept`, and does not validate: signed zeros, infinities and NaNs (quiet or
           signaling) are stored as given. Construction from any other type is a compile error
           (C.API.FLOATCTOR.1).
Status: DOC
Source: doc/floats.adoc:16-25, :86-88, :99, :108-121; limits.adoc:254
Oracle: bit pattern round trip through `static_cast<basis_type>`

### C.FLOAT.CLASSIFY.1: classification categories and priority
Applies to: `+ - * /` on `f32 f64` and handler forms
Statement: The operation runs natively in round-to-nearest (ties to even) and the result is classified
           together with its operands as exactly one of `no_error`, `overflow`, `underflow`,
           `divide_by_zero`, `nan_op`, `invalid_op`, in this priority order:
           1. the result is finite: `no_error`;
           2. an operand is a signaling NaN: `invalid_op` (IEEE 754 7.2.a);
           3. the operation's own indeterminate form: `invalid_op` (7.2):
              `+`: infinities of opposite sign; `-`: infinities of like sign;
              `*`: zero times infinity in either order; `/`: `0 / 0` and `inf / inf`;
           4. `/` only: a finite nonzero dividend over zero: `divide_by_zero` (7.3);
           5. a quiet NaN operand: `nan_op` (6.2);
           6. a non-NaN infinite result: `overflow` when positive, `underflow` when negative (6.1).
           A signaling operand always dominates. `no_error` holds exactly when the native result is finite.
           `inf / 0` (either sign of zero) falls to step 6 (DERIVED from the model and the code:
           test/theorems/floats.why:157-167; inc/detail/float_basis.hpp:1624-1643).
           The Why3 classifiers `classify_add`, `classify_sub`, `classify_mul`, `classify_div` use exactly
           this order.
           Answer (Q-03): this holds in the contract environment of C.FLOAT.ENV.1. On x87 targets a
           signaling operand may be reported as `nan_op` (C.FLOAT.SNAN.1); that is not a finding.
Status: DOC; ANSWERED(Q-03)
Source: doc/verification.adoc:75-86, :88-93, :99-102, :106-114; test/theorems/floats.why:123-167, :179-200;
        OPEN_QUESTIONS.md Q-03
Oracle: ieee (independent classifier; signaling NaN detected at the bit level)

### C.FLOAT.CLASSIFY.2: underflow is negative infinity
Applies to: as C.FLOAT.CLASSIFY.1
Statement: `underflow` means the result saturated to negative infinity. IEEE tininess is not an error:
           a subnormal or zero result from finite operands classifies as `no_error`.
Status: DOC
Source: doc/verification.adoc:79-81
Oracle: ieee

### C.FLOAT.THROW.1: category to exception
Applies to: `+ - * /` on `f32 f64`
Statement: `overflow` throws `std::overflow_error`; `underflow` throws `std::underflow_error`;
           `nan_op`, `invalid_op` and `divide_by_zero` throw `std::domain_error`. `no_error` returns the value.
           An operand that is any NaN therefore always throws `std::domain_error`.
Message: "Overflow detected in fN <op>", "Underflow detected in fN <op>",
         "Operation with NAN detected in fN <op>",
         "Invalid operation (IEEE 754-2008 section 7.2) detected in fN <op>",
         "Division by zero detected in fN division", with <op> one of addition, subtraction,
         multiplication, division. Only "Overflow detected in f32 multiplication" and
         "Division by zero detected in f32 division" appear in the docs; the rest are DERIVED.
Status: DOC
Source: doc/floats.adoc:185-191, :244-259; design.adoc:187; simd.adoc:340-341, :415-420;
        inc/detail/float_basis.hpp:164-383
Oracle: ieee

### C.FLOAT.VALUE.1: delivered value
Applies to: `+ - * /` on every float policy form, and `overflowing_*`
Statement: When no error is reported the value returned is bit-identical to the bare `float` or `double`
           operation on the same operands under round-to-nearest, which is the exact result correctly
           rounded. The safe layer never perturbs the value.
           Answer (Q-03): this holds in the contract environment of C.FLOAT.ENV.1, and the bare
           operation it is compared with is built with the same flags as the library side, the FP
           contraction setting included. A value difference that the bare operation built with the
           same flags shows as well is not a finding.
Status: DOC; ANSWERED(Q-03)
Source: doc/verification.adoc:77, :97, :104, :114; OPEN_QUESTIONS.md Q-03
Oracle: ieee (bare operation and library side compiled with the same contraction setting, by default
        `-ffp-contract=off` on both; bit comparison including the sign of zero)

### C.FLOAT.SOUND.1: soundness against the reals
Applies to: `+ - * /` on `f32 f64` with finite operands (nonzero divisor for `/`)
Statement: If the exact real result rounds to an infinity, the operation is reported: `overflow` when the
           exact result is positive, `underflow` when negative (for `*` and `/`: `overflow` when the
           operand signs agree, `underflow` when they differ). If the exact result is representable in
           range, the operation is never flagged.
Status: DOC
Source: doc/verification.adoc:95-97, :103-104, :113-114; test/theorems/floats.why:203-228, :298-320, :351-380
Oracle: MPFR or `cpp_bin_float_quad` (PLAN 2.3)

### C.FLOAT.PRESTORED.1: a stored non-finite value is reported when used
Applies to: `+ - * /` on `f32 f64`
Statement: `f32{NaN} + f32{1.0f}` throws `std::domain_error`. `f32{+inf} + f32{1.0f}` throws
           `std::overflow_error`. Storing the value does not throw.
Status: DOC
Source: doc/floats.adoc:261-270
Oracle: ieee

### C.FLOAT.SNAN.1: signaling NaN detection
Applies to: `+ - * /` on `f32 f64` and handler forms
Statement: A signaling NaN operand of any sign and payload is classified `invalid_op` (message
           "Invalid operation ..."; handler kind `invalid_operation`), never `nan_op`. The docs leave the
           bit-level test to the test suite, so this is a testing obligation for the hunt.
           Documented exception: on x87 targets (`FLT_EVAL_METHOD` 2) a copy may quiet the NaN, and the
           report may then be `nan_op`. Both are `std::domain_error`.
Status: DOC
Source: doc/verification.adoc:85-86, :126; simd.adoc:340-341
Oracle: ieee with bit-level sNaN inputs

### C.FLOAT.ZERO.1: true-zero test in division
Applies to: `/` on `f32 f64`
Statement: The zero test used for `0 / 0` and for `divide_by_zero` is a true-zero test, not a comparison
           against `0.0`: a subnormal divisor that a denormals-are-zero mode would flush to zero is not
           treated as zero. Both `+0` and `-0` are zero.
           Answer (Q-03): this claim is in contract although DAZ is outside the default environment
           (C.FLOAT.ENV.1). With DAZ set by the user, a finite nonzero dividend over a subnormal
           divisor must not be reported as `divide_by_zero`: an infinite result classifies as
           `overflow` or `underflow` by its sign (C.FLOAT.CLASSIFY.1 step 6).
           Not settled: the category of `0 / subnormal` with DAZ set, whose native result is a NaN
           that no step of C.FLOAT.CLASSIFY.1 names once the divisor does not count as zero. That it
           is reported as an error follows from C.FLOAT.CLASSIFY.1 (`no_error` only for a finite
           result); do not file on its category alone.
Status: DOC; ANSWERED(Q-03)
Source: doc/verification.adoc:111, :126; OPEN_QUESTIONS.md Q-03
Oracle: ieee with DAZ set through MXCSR or FPCR and subnormal divisors (see D-18 for the code path)

### C.FLOAT.OVF.1: overflowing functions
Applies to: `overflowing_add sub mul div` on every float policy form
Statement: Return the raw IEEE result and a flag. The flag is `true` exactly when the corresponding
           operator on `f32` or `f64` would have thrown, which is exactly when the result is not finite.
           The exception category is not preserved. The functions are `noexcept` and do not throw for
           any input, including a zero divisor.
Status: DOC
Source: doc/floats.adoc:195-220; simd.adoc:327
Oracle: ieee

### C.FLOAT.SAT.1: saturating float types are raw IEEE
Applies to: `+ - * /` on `sat_f32 sat_f64`
Statement: No classification and no exception: overflow yields an infinity, NaN propagates, division by
           zero yields an infinity or NaN. The value is bit-identical to the value component of the
           matching `overflowing_*` function. The operators are `noexcept`.
Status: DOC
Source: doc/policies.adoc:22, :220-221; design.adoc:191; floats.adoc:36-39; simd.adoc:326
Oracle: differential against `overflowing_*` and the bare operation

### C.FLOAT.HANDLER.1: float handlers
Applies to: `+ - * /` on `basic_f32<H> basic_f64<H>`
Statement: On a non-`no_error` category `on_error` is called once with kind `overflow`, `underflow`,
           `nan_operation` (for `nan_op`), `invalid_operation` (for `invalid_op`) or `divide_by_zero`,
           the raw IEEE result as fallback, and the throwing policy's message. Its return value is the
           result. On `no_error` it is not called.
Status: DOC
Source: doc/policies.adoc:169, :187-188; simd.adoc:324
Oracle: recording handler plus ieee

### C.FLOAT.CMP.1: comparison
Applies to: every float policy form, same type on both sides
Statement: `<=>` returns `std::partial_ordering`: `unordered` exactly when an operand is NaN, otherwise the
           ordered IEEE comparison. `==` is IEEE equality: false when either operand is NaN, true for
           `+0 == -0`, reflexive on every non-NaN value. Every relational operator with a NaN operand is
           `false` and `!=` is `true`. All are `noexcept` and never throw.
Status: DOC
Source: doc/floats.adoc:150-162; verification.adoc:116-122; test/theorems/floats.why:383-413
Oracle: bare comparison; check at `-O0` and `-O2`

### C.FLOAT.CONSTEXPR.1: constant evaluation
Applies to: every operation in this section
Statement: All operations are `constexpr`. An exceptional result reached during constant evaluation is a
           compile error for `f32 f64`. The classification and the value are the same as at runtime.
Status: DOC
Source: doc/floats.adoc:328-331; design.adoc:193
Oracle: differential constexpr vs runtime; constant-evaluability probe

### C.FLOAT.FASTMATH.1: finite-math and fast-math builds
Applies to: every float clause
Statement: Answer (Q-02): out of contract. A translation unit built with `-ffast-math`,
           `-ffinite-math-only` or `/fp:fast` (or an option that implies one of them, such as `-Ofast`)
           is outside the contract of every float clause: C.FLOAT.*, C.CMATH.*, C.SIMD.FLOAT.*, the
           `bounded_float` clauses and the float text conversions. No float finding may rely on such
           a build, whatever value, classification or missing error it shows.
           Observed today: the headers contain no `__FAST_MATH__` or `__FINITE_MATH_ONLY__` test and
           issue no diagnostic, and no doc page mentions these modes. That silence is the doc lead
           D-19. It is not a finding about values.
Status: ANSWERED(Q-02)
Source: OPEN_QUESTIONS.md Q-02; inc/detail/float_basis.hpp:399-416 (no guard);
        review/scratch/contract/p03_multi.cpp (TEST 8)
Oracle: none. Harness and reproducer builds for float clauses must not use these options

### C.FLOAT.ENV.1: floating-point environment and evaluation method
Applies to: C.FLOAT.VALUE.1, C.FLOAT.CLASSIFY.1 and every clause that builds on them (C.FLOAT.*,
            C.CMATH.*, C.SIMD.FLOAT.*, `bounded_float`)
Statement: Answer (Q-03), option (b). The float contract (delivered value and classification) is
           defined for the default floating-point environment:
           (a) rounding to nearest, ties to even;
           (b) no excess precision in the scalar types;
           (c) FTZ and DAZ not set;
           (d) the reference operation built with the same FP contraction setting as the library
               side.
           A program that changes the rounding mode (`fesetround`) or sets FTZ is outside the
           contract: no float finding may rely on it. Two documented statements about other
           conditions are in contract:
           (1) DAZ: the true-zero claim of verification.adoc:111 holds with DAZ set (C.FLOAT.ZERO.1);
           (2) x87 targets (`FLT_EVAL_METHOD` 2) behave as simd.adoc:340-342 describes. A signaling
               NaN copied through the 80-bit registers may be reported as `nan_op` ("Operation with
               NAN") instead of `invalid_op`. With `-fexcess-precision=fast` the scalar types classify
               the unrounded 80-bit result, so a result just beyond `max` that rounds to `max` may
               throw for the scalar type but not for the vector lane. Both effects are expected
               there and are not findings.
           Rule for judging a difference under contraction or on x87: a value difference that the
           bare `float` or `double` operation built with the same flags shows as well is not a
           finding; a classification that disagrees with the value the library delivered is a
           finding, apart from the two effects of (2).
Status: ANSWERED(Q-03)
Source: OPEN_QUESTIONS.md Q-03 (option (b) and its proposed default); doc/verification.adoc:76, :111;
        simd.adoc:340-342
Oracle: ieee in the default environment, both sides built with the same flags; a DAZ probe for (1);
        on x87 configs accept the two effects of (2)

---

## 6. BOUNDED

### C.BOUNDED.TYPE.1: declaration rules and basis selection
Applies to: `bounded_uint<Min, Max>`, `bounded_int<Min, Max>`, `bounded_float<Min, Max>`
Statement: `Max > Min` is required; otherwise the type is ill-formed. `bool` bounds are rejected.
           `bounded_uint::basis_type` is the smallest of `u8 u16 u32 u64 u128` that can hold `Max`
           (`u8` up to 255, `u16` up to 65535, `u32` up to 2^32 - 1, `u64` up to 2^64 - 1, else `u128`).
           `bounded_int::basis_type` is the smallest of `i8 i16 i32 i64 i128` that holds both bounds.
           `bounded_float` requires both bounds of the same type and uses `f32` for `float` bounds and
           `f64` for `double` bounds. NaN bounds are rejected. Infinite bounds are accepted.
           `bounded_float` exists only when `BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT` is 1.
           Answer (Q-15): the bounds of `bounded_uint` and `bounded_int` may be builtin integers or the
           library's safe integer types, and both must work (C.BOUNDED.BOUNDTYPES.1).
Status: DOC; ANSWERED(Q-15)
Source: doc/bounded_uint.adoc:16-29; bounded_int.adoc:16-26; bounded_float.adoc:14-46;
        test/compile_fail_bounded_bool_bounds.cpp; OPEN_QUESTIONS.md Q-15
Oracle: `std::is_same_v` on `basis_type`; TU fails to compile for bad bounds

### C.BOUNDED.BOUNDTYPES.1: types usable as bounds
Applies to: the NTTPs `Min`, `Max`
Statement: Answer (Q-15), "both a and b should work": both kinds of bounds are part of the contract.
           (a) Builtin bounds: unsigned integers for `bounded_uint`, signed integers for `bounded_int`,
               `float` or `double` for `bounded_float`. They work today and must keep working.
           (b) The library's own safe integer types as bounds, as the docs say
               (`bounded_uint<u8{0}, u8{100}>`, random.adoc:113; bounded_uint.adoc:28;
               bounded_int.adoc:14). Such a declaration must compile and has the domain `[Min, Max]`
               given by the values of the bounds. Rejecting it is an API finding (rejects valid
               code).
           Observed today (lead, see D-11): a safe type is not a structural type, so
           `bounded_uint<u8{0}, u8{100}>` is rejected by GCC 16 and Clang 21.
           DOC, not changed by the answer: `bool` bounds are rejected (C.BOUNDED.TYPE.1), and the
           bounds of `bounded_int` are "of any signed integer type" (bounded_int.adoc:14). A
           floating-point bound for `bounded_int` is therefore outside the documented bound types,
           and accepting one (`bounded_int<-1.0, 1.0>` compiles today, D-12) admits what the docs
           exclude.
           Not settled by the answer; do not file on these points alone: `sat_*`, `strict_*` or
           handler types as bounds; a safe-type bound mixed with a builtin bound; character types
           as bounds; whether `bounded_uint<u8{0}, u8{100}>` and `bounded_uint<0U, 100U>` are the same
           type.
Status: ANSWERED(Q-15)
Source: OPEN_QUESTIONS.md Q-15; doc/bounded_uint.adoc:28; bounded_int.adoc:14; random.adoc:113;
        inc/detail/type_traits.hpp:281, :302; review/scratch/contract/cc/
Oracle: TU compiles for builtin bounds and for safe-type bounds; then the other C.BOUNDED.* clauses
        on the resulting type; TU fails to compile for `bool` bounds

### C.BOUNDED.INVARIANT.1: the domain invariant
Applies to: every object of a bounded type, at every point where user code can observe it
Statement: The stored value lies in `[Min, Max]`, and for `bounded_float` it is not NaN. This holds after
           construction, after every arithmetic operator, `++`, `--`, compound assignment, conversion
           from another bounded type, `from_chars`, `operator>>`, random generation and
           `numeric_limits` members, and also after any of these throws. There is no operation that
           produces a bounded object outside its domain.
           Answer (Q-06): a failed `from_chars` leaves a bounded target unmodified and does not throw
           (C.CHARCONV.FROM.4).
           Answer (Q-07): after a failed `operator>>` the target is inside its domain, whether the
           failure is a fail bit (invalid text) or a `std::domain_error` (a number outside the
           domain) (C.IO.IN.4).
Status: DOC; ANSWERED(Q-06, Q-07)
Source: doc/bounded_uint.adoc:13-14; comparisons.adoc:53, :143, :185; design.adoc:273; bounded_float.adoc:148;
        OPEN_QUESTIONS.md Q-06, Q-07
Oracle: raw range check on `static_cast<underlying>`; GCC UBSan on a later conversion (PLAN 2.5)

### C.BOUNDED.ASSUME.1: domain assumption on conversion
Applies to: every conversion out of `bounded_uint` and `bounded_int` (to a basis type, an underlying type,
            or another bounded type)
Statement: The conversion tells the optimizer that the value lies in `[Min, Max]`. This is a runtime
           optimization only: it must never change observable behavior, constant evaluation is
           unaffected, and the checks of the bounded type itself are unaffected. Because of
           C.BOUNDED.INVARIANT.1 the assumption is always true; a program that makes it false through
           valid library use has undefined behavior, which is a library defect.
Status: DOC
Source: doc/design.adoc:271-273; bounded_uint.adoc:123-125; bounded_int.adoc:110-113
Oracle: GCC UBSan `unreachable` trap; `-O0` vs `-O2` differential

### C.BOUNDED.CTOR.1: checked construction
Applies to: construction from `basis_type` (all three) and from the underlying builtin type
Statement: Throws `std::domain_error` when the value is below `Min` or above `Max`. `bounded_float` also
           throws `std::domain_error` for any NaN, quiet or signaling. In constant evaluation the error is
           a compile error. The constructors are `explicit`. The underlying-type constructor is
           documented for `bounded_int` and `bounded_float` and is DERIVED for `bounded_uint`
           (inc/bounded_integers.hpp:157).
           Answer (Q-04): for `bounded_uint` and `bounded_int`, an argument of another builtin type is
           first converted to the underlying type by the language (C.UINT.CTOR.2), and the check
           applies to the converted value: `bounded_uint<0U, 100U>(300)` holds 44 and does not throw.
           That is not a finding.
Message: "bounded_uint value out of range", "bounded_int value out of range",
         "bounded_float value out of range", "bounded_float NaN value" (DERIVED)
Status: DOC; ANSWERED(Q-04)
Source: doc/bounded_uint.adoc:107-109; bounded_int.adoc:44-46, :93; bounded_float.adoc:67-69, :109-111;
        empirical_evaluation.adoc:94-102; OPEN_QUESTIONS.md Q-04
Oracle: raw range check

### C.BOUNDED.CTOR.2: default construction
Applies to: `bounded_uint`, `bounded_int`, `bounded_float`
Statement: Answer (Q-18): there is deliberately no default constructor. The bounded types are not
           default constructible: `bounded_uint<1U, 10U> x;` and `bounded_uint<1U, 10U> x {};` are
           compile errors, and that is the intended behavior, not a finding. The sentence "The value
           is default-initialized to `Min`" (bounded_uint.adoc:108) is a doc error (D-10, at most S4).
           Observed today: `std::is_default_constructible_v` is false for `bounded_uint`, `bounded_int`
           and `bounded_float` on GCC 16 and Apple Clang 21, which conforms.
Status: ANSWERED(Q-18)
Source: OPEN_QUESTIONS.md Q-18; doc/bounded_uint.adoc:108; inc/bounded_integers.hpp:133-157;
        review/scratch/contract/cc/bounded_default.cpp; review/scratch/contract/ans/default_ctor_traits.cpp
Oracle: TU fails to compile; `std::is_default_constructible_v` is false

### C.BOUNDED.ARITH.1: arithmetic keeps the invariant
Applies to: `+ - * / %` on `bounded_uint` and `bounded_int`; `+ - * /` on `bounded_float`
Statement: The operation is carried out on the basis values and the result is validated against
           `[Min, Max]`. It returns the exact result (integers) or the IEEE result (floats) when that
           lies in `[Min, Max]`, and throws otherwise. It never returns or stores a value outside the
           domain. In constant evaluation the error is a compile error.
Status: DOC
Source: doc/bounded_uint.adoc:174-182, :214-217; bounded_int.adoc:65-70, :93; bounded_float.adoc:86-90, :121
Oracle: cpp_int or ieee plus raw range check

### C.BOUNDED.ARITH.2: which exception an out-of-domain result throws
Applies to: `+ - *`, `++ --` on `bounded_uint` and `bounded_int`
Statement: Answer (Q-10): two cases, decided by the exact result `R`.
           (a) `R` is outside the range of the basis type (the operation overflows or underflows the
               basis type itself): `std::overflow_error` or `std::underflow_error`, as the basis type
               throws (C.UINT.TABLE.1, C.SINT.TABLE.1).
           (b) `R` fits the basis type but lies outside `[Min, Max]`: `std::domain_error`, above `Max`
               and below `Min` alike, because the value exceeds the domain of the narrowed type.
           For `bounded_uint<0U, 100U>`: `60 + 50` throws `std::domain_error`, and so does `++` at 100.
           For `bounded_uint<0U, 255U>`: `200 + 100` and `++` at 255 throw `std::overflow_error`.
           The entries of bounded_uint.adoc:178-180 and :206-207 that name `std::overflow_error` and
           `std::underflow_error` for case (b) are doc errors (D-13, at most S4).
Status: ANSWERED(Q-10)
Source: OPEN_QUESTIONS.md Q-10; doc/bounded_int.adoc:90-108; comparisons.adoc:259;
        partials/probe_results.adoc (P10); bounded_uint.adoc:176-182, :206-207 (overridden for case (b));
        inc/bounded_integers.hpp:266-292, :546-572; test/test_unsigned_bounded_addition.cpp:68-85;
        test/test_unsigned_bounded_subtraction.cpp:73-84
Oracle: cpp_int: test `R` against the basis range first, then against `[Min, Max]`; the exception
        type must match the case

### C.BOUNDED.DIV.1: division and modulo
Applies to: `/ %` on `bounded_uint`, `bounded_int`; `/` on `bounded_float`
Statement: A zero divisor throws `std::domain_error`. For `bounded_int`, `MIN / -1` and `MIN % -1` of the
           basis type throw `std::overflow_error`. A quotient or remainder outside `[Min, Max]` throws
           `std::domain_error`. `bounded_float` follows C.FLOAT.THROW.1 first, then the range check.
Status: DOC
Source: doc/bounded_uint.adoc:181-182; bounded_int.adoc:100-103; bounded_float.adoc:116-117, :121
Oracle: cpp_int plus raw range check

### C.BOUNDED.NEG.1: unary operators of bounded_int
Applies to: `bounded_int`
Statement: `+x` returns a copy and is `noexcept`. `-x` returns `-x` when that lies in `[Min, Max]`.
           Negating the basis type's minimum throws `std::overflow_error` (note: the scalar S types throw
           `std::domain_error` for the same input). A result outside `[Min, Max]` throws `std::domain_error`.
           `bounded_uint` and `bounded_float` have no unary minus.
Status: DOC
Source: doc/bounded_int.adoc:61-63, :104-105; bounded_float.adoc:102
Oracle: cpp_int plus raw range check

### C.BOUNDED.COMPOUND.1: compound assignment and increment
Applies to: `+= -= *= /=` on all three; `++ --` on `bounded_uint`, `bounded_int`
Statement: Compound assignment delegates to the binary operator and has the same exception behavior.
           There is no `%=`. `++` and `--` add or subtract one and validate the result.
           `bounded_float` has no `++` or `--`.
           Answer (Q-08): strong guarantee. When `op=`, `++` or `--` throws, the object holds exactly
           the value it had before the operation (C.UINT.COMPOUND.2). That value is inside the
           domain by C.BOUNDED.INVARIANT.1.
           Answer (Q-10): the exception type follows C.BOUNDED.ARITH.2. `++` at `Max` and `--` at `Min`
           throw `std::domain_error` when the basis type can hold the result, and
           `std::overflow_error` or `std::underflow_error` only when `Max` or `Min` is the limit of the
           basis type.
Status: DOC; ANSWERED(Q-08, Q-10)
Source: doc/bounded_uint.adoc:184-207; bounded_int.adoc:72-82; bounded_float.adoc:92-96, :102;
        OPEN_QUESTIONS.md Q-08, Q-10
Oracle: differential against the binary operator; read the object after a throw and compare it with
        its prior value

### C.BOUNDED.CONV.1: conversion to basis and builtin types
Applies to: explicit conversion operators of all three bounded types
Statement: Conversion to the own `basis_type` or underlying type is `noexcept` and returns the value.
           Conversion to a wider type of the same signedness always succeeds. Narrowing checks at
           runtime: `bounded_uint` and `bounded_int` throw `std::domain_error` when the value does not
           fit the target. `bounded_float` to `float` from a `double` basis throws `std::overflow_error`
           when the finite value becomes an infinity. `bounded_float::to_basis()` returns the `f32` or
           `f64` and is `noexcept`; `static_cast<f32>(bounded_float)` does not compile.
Status: DOC
Source: doc/bounded_uint.adoc:111-121; bounded_int.adoc:48-56; bounded_float.adoc:71-80, :118, :135-144
Oracle: cpp_int; raw range check on the target

### C.BOUNDED.CONV.2: conversion between bounded types
Applies to: `bounded_X<Min, Max>` to `bounded_X<Min2, Max2>` of the same family
Statement: Explicit. The target constructor validates: throws `std::domain_error` when the value is
           outside `[Min2, Max2]`, otherwise the value is preserved.
Status: DOC
Source: doc/bounded_uint.adoc:127-136; bounded_int.adoc:52-53; bounded_float.adoc:75-76
Oracle: raw range check

### C.BOUNDED.CMP.1: comparison
Applies to: same bounded type on both sides
Statement: `bounded_uint` and `bounded_int`: `<=>` returns `std::strong_ordering`. `bounded_float`:
           `std::partial_ordering` and defaulted `==`. All six operators are available and `noexcept`.
Status: DOC
Source: doc/bounded_uint.adoc:138-147; bounded_int.adoc:58-59; bounded_float.adoc:82-84
Oracle: comparison of raw values

### C.BOUNDED.POLICY.1: bounded types and policies
Applies to: all three bounded types
Statement: Answer (Q-19), option (b): the bounded templates are meant to have the same policy options
           as the regular types. They do not have them today (observed, code reading): the templates
           take no policy parameter, their `basis_type` is always a `throw_exception` type, and every
           bounded operation throws on error. By the option's own text this gap is out of scope for
           bug hunting: record it once as a missing feature, and do not file a finding for an
           absent policy form of a bounded type or for a named free function (`saturating_add`,
           `checked_add`, `add<Policy>`) that rejects bounded operands.
           For the hunt, the contract of the bounded types that exist is the throwing behavior of
           the other C.BOUNDED.* clauses. If a policy function does accept bounded operands,
           C.BOUNDED.INVARIANT.1 applies to whatever it returns.
           Not settled by the answer: what each policy means for a bounded type (for example
           whether `saturate` clamps to `[Min, Max]`), and how a policy is selected.
Status: ANSWERED(Q-19)
Source: OPEN_QUESTIONS.md Q-19; inc/bounded_integers.hpp:77-80, :659-670; inc/bounded_floats.hpp:46-48;
        docs silent
Oracle: none for the missing policy forms; the other C.BOUNDED.* clauses for the existing behavior

### C.BOUNDED.FLOAT.1: bounded_float specifics
Applies to: `bounded_float`
Statement: Arithmetic delegates to `f32` or `f64` (C.FLOAT.THROW.1 applies: `std::overflow_error`,
           `std::underflow_error`, `std::domain_error`), then the constructor validates the result
           against `[Min, Max]` (`std::domain_error`). Only `+ - * /` and their compound forms exist.
Status: DOC
Source: doc/bounded_float.adoc:86-121
Oracle: ieee plus raw range check

---

## 7. CONV

### C.CONV.UINT.1: unsigned safe type to builtin unsigned type
Applies to: `static_cast<B>(x)` with `x` of a U policy form and `B` one of `std::uint8_t std::uint16_t
            std::uint32_t std::uint64_t`, `boost::int128::uint128` (the builtin `unsigned __int128` and
            other standard unsigned integer types are accepted too: DERIVED)
Statement: Explicit only. Same width or wider: always succeeds and preserves the value. Narrower: when
           the value exceeds `B`'s maximum, throws `std::domain_error`; otherwise preserves the value.
           The error throws under every policy (C.POLICY.CONV.1). In constant evaluation the error is a
           compile error. DERIVED: conversion to the own `basis_type` is `noexcept`
           (inc/detail/unsigned_integer_basis.hpp:75).
Message: "Overflow in uN to uM conversion" (DERIVED; comparisons.adoc:250 shows an older text)
Status: DOC
Source: doc/unsigned_integers.adoc:324-335; comparisons.adoc:180-181; partials/probe_results.adoc (P7);
        test/test_unsigned_narrowing_conversions.cpp
Oracle: cpp_int range check

### C.CONV.SINT.1: signed safe type to builtin signed type
Applies to: `static_cast<B>(x)` with `x` of an S policy form and `B` one of `std::int8_t std::int16_t
            std::int32_t std::int64_t`, `boost::int128::int128` (the builtin `__int128` and other
            standard signed integer types are accepted too: DERIVED)
Statement: Explicit only. Same width or wider: preserves the value. Narrower: throws `std::domain_error`
           when the value is above `B`'s maximum or below `B`'s minimum; otherwise preserves the value.
Message: "Overflow in iN to iM conversion", "Underflow in iN to iM conversion" (DERIVED)
Status: DOC
Source: doc/signed_integers.adoc:64-66; comparisons.adoc:180-181; inc/detail/signed_integer_basis.hpp:417-434;
        test/test_signed_conversions.cpp
Oracle: cpp_int range check

### C.CONV.TARGETS.1: other builtin targets
Applies to: `static_cast<B>(x)` and contextual conversion of an integer safe type `x`, with `B` in `bool`,
            `char`, `char8_t`, `char16_t`, `char32_t`, `wchar_t`, `float`, `double`, `long double`
Statement: Answer (Q-05): none of these conversions is part of the API. A safe integer type must not
           convert to `bool`, to a character type or to a floating-point type.
           (a) Matt's addition: "we don't want to have implicit truthy values". A safe value must
               not be usable as a condition: `if (x)`, `while (x)`, `!x`, `x && y`, `x || y`,
               `x ? a : b` and `static_cast<bool>(x)` must not compile.
           (b) That one of these conversions compiles is an API hole (class `api`, S3).
           (c) Undefined behavior inside one that compiles (for example in the range test of a
               floating target) is S1.
           (d) What such a conversion returns or throws while it exists is not specified: do not
               file a separate finding on its rounding, its value or its exception type alone.
           `signed char` and `unsigned char` are not targets of this clause where they are the 8-bit
           basis types `std::int8_t` and `std::uint8_t`; those conversions belong to C.CONV.SINT.1 and
           C.CONV.UINT.1.
           Observed today (leads, see D-04): the conversion templates are constrained with
           `std::is_unsigned_v` and `std::is_signed_v`, so U types convert to `bool` and to the
           unsigned character types (`static_cast<bool>(u32{2})` throws `std::domain_error`;
           `if (u8{2})` compiles and takes the true branch), and S types convert to `float`, `double`
           and `long double` (`static_cast<double>(i64{INT64_MAX})` compiles and rounds). U types do
           not convert to floating point and `i32` does not convert to `bool`.
Status: ANSWERED(Q-05)
Source: OPEN_QUESTIONS.md Q-05; doc/simd.adoc:203; inc/detail/type_traits.hpp:26, :29;
        inc/detail/unsigned_integer_basis.hpp:72-75, :503-516; inc/detail/signed_integer_basis.hpp:417-434;
        review/scratch/contract/p02_conv.cpp; review/scratch/contract/p03_multi.cpp (TEST 9)
Oracle: TU fails to compile, one TU per target type and per contextual form; UBSan
        (`float-cast-overflow`) on the conversions that compile today

### C.CONV.SAFE2SAFE.1: direct conversion between safe types
Applies to: `static_cast<T2>(x)` with `x` and `T2` two different safe integer types (U and S, any widths)
Statement: Answer (Q-17), option (b) with an added rule: direct explicit conversion between safe
           integer types is part of the API.
           (a) Same signedness, wider target (`static_cast<i32>(i16_value)`,
               `static_cast<u64>(u8_value)`): must compile and preserves the value.
           (b) Same signedness, narrower target (`static_cast<u8>(u16_value)`): must compile and is
               checked: the value is preserved when it fits the target and an error is reported when
               it does not.
           (c) Signed to unsigned and unsigned to signed (`static_cast<u32>(i32_value)`,
               `static_cast<i32>(u32_value)`): must compile with `static_cast`, checks that the value
               is representable in the target, preserves it when it is, and otherwise must "throw
               (or follow the policy)".
           In no case may a conversion return a value that differs from the source value without
           reporting an error. With the default (`throw_exception`) types on both sides an invalid
           conversion must throw.
           The conversions are explicit only (C.API.IMPLICIT.1). Operators between different safe
           types stay compile errors (C.API.MIXWIDTH.1, C.API.MIXSIGN.1, C.API.MIXPOLICY.1).
           Observed today (lead, see D-03): no conversion between two different safe scalar types
           compiles, in any direction, so every form above is rejected.
           Not settled by the answer; do not file on these points alone: the exception type of an
           invalid conversion (the conversions to builtin types throw `std::domain_error`,
           C.CONV.UINT.1); whether a `sat_*`, `strict_*` or handler type throws or follows its policy
           on an invalid conversion, and whether the source's or the target's policy decides;
           conversion between two policy forms of one width (`u8` to `sat_u8`), whose documented
           route is through the builtin type (policies.adoc:232-233); conversions that involve a
           bounded type beyond C.BOUNDED.CONV.1 and C.BOUNDED.CONV.2; `f32` with `f64`
           (C.CONV.SIGN.1).
Status: ANSWERED(Q-17)
Source: OPEN_QUESTIONS.md Q-17; doc/signed_integers.adoc:160-165, :175-179; policies.adoc:232-233;
        floats.adoc:301-303; review/scratch/contract/p02_conv.cpp
Oracle: TU compiles for (a), (b) and (c); cpp_int range check on the result; with the default types an
        out-of-range source must throw

### C.CONV.SIGN.1: conversions across signedness and across families
Applies to: safe scalar types converting to a safe or builtin type of the other signedness; the
            integer and floating families
Statement: Answer (Q-17): between two safe integer types, `static_cast` from signed to unsigned and from
           unsigned to signed is part of the API (C.CONV.SAFE2SAFE.1 (c)). It must compile, preserve
           the value when the target can represent it, and report an error when it cannot (a
           negative value into an unsigned type, a value above the signed maximum into a signed
           type). For conversions between safe types this overrides the sentence of simd.adoc:203
           that the scalar types never convert between signed and unsigned. The answer does not
           change the vector rule of C.SIMD.CTOR.1.
           Answer (Q-05): an integer safe type must not convert to a builtin floating-point type
           (C.CONV.TARGETS.1).
           DOC: a float safe type converts only to its own basis type (floats.adoc:56-57). There is
           no conversion between `f32` and `f64` and none from a float safe type to an integer type;
           the documented route between `f32` and `f64` is through the builtin types
           (floats.adoc:301-303). Q-17 did not address floats, so the absence of a direct `f32` to
           `f64` conversion is not a finding.
           Not settled: a safe integer type converting directly to a builtin integer type of the
           other signedness (`static_cast<std::uint32_t>(i32{5})`). Observed: these are compile
           errors today. Neither accepting nor rejecting them is a finding by itself.
           There is no implicit conversion in any of these directions (C.API.IMPLICIT.1).
Status: ANSWERED(Q-05, Q-17)
Source: OPEN_QUESTIONS.md Q-05, Q-17; doc/signed_integers.adoc:160-165; simd.adoc:203; floats.adoc:56-57,
        :134-142, :301-303; partials/probe_results.adoc (P6); review/scratch/contract/p02_conv.cpp
Oracle: TU compiles plus value check for safe to safe (C.CONV.SAFE2SAFE.1); TU fails to compile for an
        integer safe type to a floating type and for `f32` with `f64`

### C.CONV.FLOAT.1: float safe type to its basis
Applies to: every float policy form
Statement: The only conversion is `explicit operator basis_type()`, `noexcept`, returning the stored value
           unchanged (including the sign of zero, infinities and NaN bit patterns).
Status: DOC
Source: doc/floats.adoc:56-57, :134-148
Oracle: bit pattern round trip

### C.CONV.LIT.1: unsigned literals
Applies to: `_u8 _u16 _u32 _u64` in `boost::safe_numbers::literals`
Statement: `_u8 _u16 _u32` return the value when it is `<=` the target maximum and throw
           `std::overflow_error` otherwise. `_u64` performs no check and is `noexcept`. All are `constexpr`;
           an out-of-range literal in a constant expression is a compile error. Hex, octal and binary
           literal forms have their language values.
Message: "Overflow detected in literal construction" (DERIVED)
Status: DOC
Source: doc/literals.adoc:17-18, :54-68, :127-128; test/compile_fail_unsigned_literals.cpp
Oracle: cpp_int; constant-evaluability probe

### C.CONV.LIT.2: signed literals
Applies to: `_i8 _i16 _i32 _i64`
Statement: Return the value when the magnitude is `<=` the signed maximum; throw `std::overflow_error`
           otherwise. A leading minus is the unary operator applied to the positive literal, so
           `-128_i8` throws (or is a compile error in a constant expression) and `MIN` is not expressible
           as a literal.
Status: DOC
Source: doc/literals.adoc:20-21, :74-88, :130-142; test/compile_fail_signed_literals.cpp
Oracle: cpp_int; constant-evaluability probe

### C.CONV.LIT.3: 128-bit literals
Applies to: `_u128 _i128`
Statement: The literal "accepts an integer-form token", parses the digit string, returns its value, throws
           `std::overflow_error` when the value does not fit and `std::invalid_argument` on invalid input.
           A decimal token returns its value. A token that is not a plain digit string (a `0x` or `0b`
           prefix, a digit separator) must therefore either return its language value or throw
           `std::invalid_argument`; it must not return another value.
           Not settled by the docs: whether a leading-zero token such as `017_u128` is decimal 17
           ("parses the digit string") or octal 15 (the language value). Do not file on that case alone.
           (Observed on GCC 16: `0xFF_u128 == 0`, `1'000_u128 == 1`, `017_u128 == 17`; see D-09.)
Status: DOC
Source: doc/literals.adoc:19, :22, :70-72, :90-92
Oracle: cpp_int on decimal, hex, binary and digit-separator tokens

### C.CONV.LIT.4: float literals
Applies to: `_f32 _f64`
Statement: The literal is taken as `long double`. When it is greater than the target's maximum finite
           value the literal throws `std::overflow_error`; otherwise it returns the value converted to the
           target type. Negative literals cannot be written because the float types have no unary minus.
Status: DOC
Source: doc/literals.adoc:23, :94-100; floats.adoc:279, :306-317
Oracle: `static_cast<float>(long double)` comparison

### C.CONV.BYTES.1: byte order conversion
Applies to: `to_be from_be to_le from_le` on non-bounded integer safe types (U documented; S is DERIVED
            from the `non_bounded_integral_library_type` constraint and test/test_signed_to_from_be.cpp)
Statement: `to_be(x)` is `x` on a big-endian target and `byteswap(x)` otherwise; `to_le(x)` is `x` on a
           little-endian target and `byteswap(x)` otherwise. `from_be == to_be` and `from_le == to_le`.
           All are `noexcept`, `constexpr`, and `from_X(to_X(x)) == x`. Bounded types are rejected.
Status: DOC
Source: doc/byte_conversions.adoc:13-121
Oracle: byte-level reference; round trip

### C.CONV.BYTES.2: to byte arrays
Applies to: `to_be_bytes to_le_bytes to_ne_bytes`
Statement: Return `std::array<std::byte, sizeof(T)>` holding the value most significant byte first (be),
           least significant byte first (le), or in native order (ne, equal to
           `std::bit_cast<std::array<std::byte, sizeof(T)>>(value)`). `noexcept`.
Status: DOC
Source: doc/byte_conversions.adoc:123-144, :177-198, :231-254
Oracle: byte-level reference for every width including `u128`

### C.CONV.BYTES.3: from byte spans
Applies to: `from_be_bytes<T> from_le_bytes<T> from_ne_bytes<T>`
Statement: With a fixed extent equal to `sizeof(T)`: returns the value. With a fixed extent that differs:
           compile error (`static_assert`). With a dynamic extent: throws `std::domain_error` when
           `bytes.size() != sizeof(T)`, otherwise returns the value. `from_X_bytes(to_X_bytes(x)) == x`.
Status: DOC
Source: doc/byte_conversions.adoc:146-175, :200-229, :256-285;
        test/compile_fail_from_be_bytes_extent.cpp, compile_fail_from_le_bytes_extent.cpp
Oracle: round trip; TU fails to compile; exception on wrong dynamic size

---

## 8. CHARCONV

### C.CHARCONV.TO.1: integer to_chars
Applies to: `boost::charconv::to_chars(first, last, value, base)` for every integer safe type
            (U, S, `bounded_uint`, `bounded_int`, policy forms)
Statement: Writes the value in `base` (2 to 36, default 10) into `[first, last)` exactly as
           `boost::charconv::to_chars` does for the underlying integer (DERIVED from that function's
           specification: lowercase digits, a leading `-` for negative values, no prefix, no
           terminator). On success `ptr` is one past the last
           character written and `ec == std::errc{}`. When the buffer is too small
           `ec == std::errc::value_too_large` and `ptr == last`. Nothing is written outside
           `[first, last)`. The function is `constexpr`.
Status: DOC
Source: doc/charconv.adoc:13-15, :67-93, :124-153
Oracle: `std::to_chars` on the underlying value (cpp_int for 128-bit); ASan for the buffer

### C.CHARCONV.FROM.1: integer from_chars on success
Applies to: `boost::charconv::from_chars(first, last, value, base)` for every integer safe type
Statement: Parses `[first, last)` with the `from_chars` pattern of the underlying type (DERIVED from
           Boost.Charconv and `std::from_chars`: no leading whitespace, no `+`, `-` only for signed
           types, no base prefix). On success `value` holds the parsed number,
           `ptr` points at the first character not matching the pattern, and `ec == std::errc{}`.
           `from_chars(to_chars(x)) == x` for every value and base.
Status: DOC
Source: doc/charconv.adoc:155-184
Oracle: `std::from_chars` on the underlying type; round trip

### C.CHARCONV.FROM.2: integer from_chars error codes
Applies to: as C.CHARCONV.FROM.1
Statement: `ec == std::errc::invalid_argument` when no valid conversion exists.
           `ec == std::errc::result_out_of_range` when the parsed number does not fit the underlying type.
           The function reports these through the return value.
Status: DOC
Source: doc/charconv.adoc:117-122, :181-184
Oracle: `std::from_chars` on the underlying type

### C.CHARCONV.FROM.3: the output argument on failure
Applies to: integer and float `from_chars`, every target type
Statement: Answer (Q-06): `from_chars` must match the behavior of `std::from_chars`.
           (a) When `ec != std::errc{}` (`invalid_argument` or `result_out_of_range`), `value` is
               unmodified: it holds exactly the value it had before the call.
           (b) Failure is reported through the return value only. `from_chars` does not throw.
           (c) `ptr` follows `std::from_chars`: `ptr == first` on `invalid_argument`; on
               `result_out_of_range` it points at the first character that does not match the
               pattern.
           The float overloads are included (the question listed "xyz" and "1e400" into `f64`). Note
           for validators: Boost.Charconv documents a deliberate difference from the standard for
           its own floating-point `from_chars` on `result_out_of_range`, where it stores +/-0 or
           +/-HUGE_VAL (libs/charconv/doc/charconv/from_chars.adoc:104-105). The answer names
           `std::from_chars`, so the standard rule (a) is what this clause states for that case too.
           Observed today (lead, see D-07): the wrapper assigns `T{0}` (or `T{0.0}`) to `value` on
           `invalid_argument` and on `result_out_of_range`.
Status: ANSWERED(Q-06)
Source: OPEN_QUESTIONS.md Q-06; C++ standard [charconv.from.chars]; inc/charconv.hpp:26-28, :47-49;
        review/scratch/contract/p03_multi.cpp (TEST 6)
Oracle: set `value` to a nonzero sentinel, call with failing text, compare `value`, `ec` and `ptr` with
        `std::from_chars` on the underlying type

### C.CHARCONV.FROM.4: bounded targets
Applies to: `from_chars` into `bounded_uint`, `bounded_int`, `bounded_float`
Statement: Answer (Q-06): `from_chars` matches `std::from_chars` for bounded targets too, with `[Min, Max]`
           as the range representable by the type of `value`.
           (a) Text that parses to a number inside `[Min, Max]`: success, and `value` holds the number.
           (b) Invalid text: `ec == std::errc::invalid_argument`, `value` unmodified, no exception.
           (c) Text that parses to a number outside `[Min, Max]`, whether or not it fits the
               underlying type: `ec == std::errc::result_out_of_range`, `value` unmodified, no
               exception.
           `from_chars` throws for no input, and C.BOUNDED.INVARIANT.1 holds afterwards.
           Not settled: the error code for "nan" text into a `bounded_float`. It must not be stored
           and must not throw; do not file on the code alone.
           Observed today (lead, see D-07): cases (b) and (c) throw `std::domain_error` from inside
           `from_chars`; case (b) does so only when 0 is outside the bounds.
Status: ANSWERED(Q-06)
Source: OPEN_QUESTIONS.md Q-06 (its option (a) spells out the bounded case); doc/charconv.adoc:136, :167,
        :256-259; inc/charconv.hpp:28, :49; review/scratch/contract/p03_multi.cpp (TEST 6)
Oracle: sentinel value, failing text, then check `ec`, the absence of an exception and the unchanged
        value; the raw range check always applies

### C.CHARCONV.FLOAT.1: floating-point conversions
Applies to: `to_chars` and `from_chars` for `f32`, `f64`, `bounded_float` with a `chars_format`
Statement: Delegate to the Boost.Charconv floating-point routines on the underlying `float` or `double`:
           the characters written and the value parsed are those of Boost.Charconv for the same
           arguments. `fmt` is one of `scientific`, `fixed`, `hex`, `general` (default); the third
           `to_chars` overload takes a precision. The result structs are as for integers. These overloads
           are not `constexpr`. Text such as "inf" or "nan" parsed into `f32` or `f64` is stored when
           Boost.Charconv accepts it, because construction does not validate (C.FLOAT.TYPES.1).
           Answer (Q-06): on failure the output argument follows `std::from_chars` (unmodified,
           C.CHARCONV.FROM.3). The delegation stated above covers successful parses. It does not
           carry over Boost.Charconv's documented difference for `result_out_of_range`.
Status: DOC; ANSWERED(Q-06)
Source: doc/charconv.adoc:186-235; floats.adoc:86; OPEN_QUESTIONS.md Q-06
Oracle: `boost::charconv` on the underlying type; a guarantee that fails inside Boost.Charconv is
        filed with `upstream: charconv`

### C.CHARCONV.BASE.1: base precondition
Applies to: integer `to_chars`, `from_chars`
Statement: `base` "must be between 2 and 36". Behavior for other bases is not specified and is not a
           finding by itself.
Status: DOC
Source: doc/charconv.adoc:145, :176
Oracle: none

---

## 9. IO

### C.IO.OUT.1: stream insertion
Applies to: `operator<<` for every library type (U, S, F, bounded, policy forms), any `charT`
Statement: Writes the numeric value. 8-bit types print as numbers, never as characters (`u8{10}` prints
           "10"). `u16 u32 u64` and the signed counterparts are written as the underlying type; `u128` and
           `i128` through the Boost.Int128 stream support; floats through the standard floating-point
           insertion. Integer output honors `std::hex`, `std::oct`, `std::dec`, `std::showbase`,
           `std::setw`; float output honors `std::setprecision`, `std::fixed`, `std::scientific`.
           The 8-bit signed case and the bounded types are DERIVED (inc/iostream.hpp:66-88).
Status: DOC
Source: doc/iostream.adoc:13-15, :41-59
Oracle: the same manipulators applied to a wide enough builtin value

### C.IO.IN.1: stream extraction of valid input
Applies to: `operator>>` for every library type
Statement: A valid number that the target can hold is parsed and stored. A value written with
           `operator<<` and read back with `operator>>` compares equal to the original.
           Signed integer types and float types read negative values normally.
Status: DOC
Source: doc/iostream.adoc:61-78, :101
Oracle: round trip; builtin extraction

### C.IO.IN.2: negative input into an unsigned type
Applies to: `operator>>` for every unsigned library type (U, policy forms, `bounded_uint`)
Statement: "Attempting to read a negative value into an unsigned safe integer throws `std::domain_error`."
           The throw happens under every policy (C.POLICY.CONV.1).
           Answer (Q-07): the rule is not limited to a `-` at the first position of the stream, as
           the synopsis comment suggests. A `-` that follows leading whitespace, which a formatted
           extraction skips, must throw the same `std::domain_error`: `u32 >> " -5"` throws exactly
           as `u32 >> "-5"` does. A wrapped value stored with the stream still good is a finding.
           Observed today (lead, see D-08): `u32 >> " -5"` stores 4294967291 with no fail bit and no
           exception.
Message: "Attempting to construct negative value with unsigned safe integer" (DERIVED)
Status: DOC; ANSWERED(Q-07)
Source: doc/iostream.adoc:17, :31, :69-70; policies.adoc:106; OPEN_QUESTIONS.md Q-07;
        inc/iostream.hpp:34
Oracle: exception check with "-5", "-0", " -5" and a tab or newline before the `-`

### C.IO.IN.3: invalid input
Applies to: `operator>>` for every library type
Statement: Input that is not a number sets the stream's fail bit "as with any standard stream extraction"
           and does not throw (unless the stream's exception mask asks for it).
Status: DOC
Source: doc/iostream.adoc:72-73
Oracle: `is.fail()` after extraction

### C.IO.IN.4: out-of-range input and the value after failure
Applies to: `operator>>` for every library type
Statement: Answer (Q-07), option (a): extraction is checked.
           (1) A number that does not fit the target type must fail: the extraction sets the
               stream's fail bit or throws `std::domain_error` (either is accepted). It must never
               store a truncated or wrapped value with the stream still good. This holds for every
               width, and in particular for the 8-bit types, which are read through a 32-bit
               temporary: "300" into `u8`, "200" and "-200" into `i8`.
           (2) A `-` after leading whitespace, read into an unsigned type, must throw
               `std::domain_error` (C.IO.IN.2).
           (3) After a failed extraction that does not throw, the standard behavior for the target
               is acceptable: 0 on a parse failure, the type's maximum or minimum on a range error.
               Not settled: any other value after a reported failure; do not file on that value
               alone.
           (4) Bounded targets: a number outside `[Min, Max]` throws `std::domain_error`. Invalid
               text sets the fail bit and never throws. In both cases the target satisfies
               C.BOUNDED.INVARIANT.1 afterwards. Which in-domain value it then holds is not
               specified; it cannot be the 0, maximum or minimum of item (3) when that lies outside
               `[Min, Max]`.
           Observed today (leads, see D-08):
           (1) `u8 >> "300"` stores 44 and `i8 >> "200"` stores -56, both with no fail bit;
               `u32 >> "99999999999"` stores 4294967295 and sets the fail bit, which conforms;
           (2) `u32 >> " -5"` stores 4294967291 with no fail bit and no exception;
           (3) `u32 >> "abc"` stores 0 and sets the fail bit, which conforms;
           (4) `bounded_uint<10U, 20U> >> "25"` throws `std::domain_error`, which conforms;
               `bounded_uint<10U, 20U> >> "abc"` throws `std::domain_error`, which does not.
Status: ANSWERED(Q-07)
Source: OPEN_QUESTIONS.md Q-07; doc/iostream.adoc:17, :72-73, :78; policies.adoc:106; design.adoc:66;
        inc/iostream.hpp:32-57; review/scratch/contract/p03_multi.cpp (TEST 7);
        test/test_bounded_float_streaming.cpp:51-57; test/test_unsigned_streaming.cpp:250-251
Oracle: for each text: `is.fail()`, the exception if any, and the stored value against the exact
        number (cpp_int); raw range check for bounded targets

---

## 10. FMT

### C.FMT.STD.1: std::format for integers
Applies to: `std::formatter<T>` for every integer safe type, including bounded and policy forms
Statement: The formatter delegates to the underlying type's formatter: for every format spec the
           standard accepts for the underlying integer, the output equals `std::format` of the same spec
           applied to the underlying value. Documented specs: types `d x X o b B`, alternate form `#`,
           width, alignment `< > ^`, fill, zero padding, sign `+ - space`, locale `L`.
           Values print as numbers by default, including 8-bit types. Available when the compiler has
           `<format>` (GCC 13, Clang 18, MSVC 19.40 or later).
Status: DOC
Source: doc/format.adoc:13-118, :138-144
Oracle: `std::format` on the underlying value (a wider builtin for 8-bit types)

### C.FMT.STD.2: std::format for floats
Applies to: `std::formatter<T>` for `f32`, `f64`, `bounded_float`, float policy forms
Statement: Forwards to the `float` or `double` formatter: default (shortest round trip), `f`, `e`, `g`, `a`,
           precision, fill, alignment, width, sign and locale behave as for the underlying type.
           `{:.2f}` of `f64{3.14159}` is "3.14".
Status: DOC
Source: doc/format.adoc:120-136
Oracle: `std::format` on the underlying value

### C.FMT.FMT.1: {fmt}
Applies to: `fmt::formatter<T>` for every library type, from `<boost/safe_numbers/fmt_format.hpp>`
Statement: Same contract as C.FMT.STD.1 and C.FMT.STD.2 with `fmt::format` as the reference. The header is
           not part of the convenience header.
Status: DOC
Source: doc/format.adoc:13-24, :148-192
Oracle: `fmt::format` on the underlying value, when {fmt} is installed

### C.FMT.ERR.1: invalid specs and other character types
Applies to: both formatters
Statement: A spec the underlying formatter rejects is rejected the same way (compile-time format error or
           `std::format_error`). Formatting never changes or validates the value. Only the `char`
           format context is provided: wide format strings are not supported (observed).
Status: DERIVED
Source: inc/format.hpp:21-31; inc/fmt_format.hpp:22-32; review/scratch/contract/cc/format_wide.cpp
Oracle: differential against the underlying formatter

---

## 11. SIMD

### C.SIMD.RULE.1: the semantic rule
Applies to: every operation on `simd::vec<T, N>`, every policy, both backends
Statement: Lane `i` of a vector operation equals the scalar operation of `T` on lane `i` of the operands.
Status: DOC
Source: doc/simd.adoc:29-31
Oracle: scalar loop (PLAN 2.4)

### C.SIMD.RULE.2: errors come from the lowest failing lane
Applies to: every throwing or exiting vector operation
Statement: When the scalar loop over lanes `0 ... N - 1` would throw or exit, the vector operation throws
           the same exception type with the same message as the lowest failing lane, and produces no
           result. The classification, message and handler arguments come from the scalar types.
Status: DOC
Source: doc/simd.adoc:32, :39-40
Oracle: scalar loop: first failing lane's exception type and `what()`

### C.SIMD.POLICY.1: policies of the element type
Applies to: `vec<T, N>` for each policy form of `T`
Statement: `throw_exception` lanes throw exactly what the scalar type throws. `saturate` integer lanes
           clamp every failing lane; division and modulo by zero still throw `std::domain_error`.
           `sat_f32` and `sat_f64` lanes are raw IEEE: no mask, no throw, `noexcept` operators.
           `strict` lanes call `std::exit(EXIT_FAILURE)`. A user handler is called once for every
           failing lane, in increasing lane order, with exactly the scalar arguments, and its return
           values become those lanes; it is not called for lanes that do not fail.
Status: DOC
Source: doc/simd.adoc:34-37, :326
Oracle: scalar loop with a recording handler (order, count, arguments)

### C.SIMD.STRONG.1: a vector that throws is unchanged
Applies to: compound assignment and `++ --` on integer element vectors
Statement: The result is computed before it is stored, so when the operation throws, every lane of the
           vector holds its prior value. Float element vectors have neither operation.
Status: DOC
Source: doc/simd.adoc:42-43
Oracle: compare all lanes before and after a caught exception

### C.SIMD.TYPES.1: element types
Applies to: `simd::vec<T, N>`
Statement: Supported `T`: `u8 u16 u32 u64`, `i8 i16 i32 i64`, `f32 f64` and their policy forms.
           `u128`, `i128` and the bounded types are rejected with a `static_assert`. `N >= 1`; the default
           `N` is implementation defined. `value_type`, `basis_type`, `mask_type`, `error_policy` and
           `size` are as in the synopsis. Default construction yields zero in every lane.
Status: DOC
Source: doc/simd.adoc:27, :83-101, :201, :427-432; test/compile_fail_simd_u128.cpp, _i128, _bounded, _bounded_float
Oracle: TU compiles; TU fails to compile

### C.SIMD.MIX.1: mixing rules
Applies to: binary operators, comparisons and free functions on vectors
Statement: Operands are two vectors of the same element type and lane count, or a vector and one value
           of its element type (broadcast, either side). Mixed widths, mixed signedness, mixed policies,
           mixed lane counts and builtin operands (`v + 1U`) are compile errors. Unary minus on unsigned
           elements, bitwise and shift operators on signed elements, and every operation the scalar
           float types lack (`%`, compound assignment, `++ --`, unary `+ -`, bitwise, shifts, the
           `saturating_ checked_ strict_ widening_` families and `add<Policy>`) are compile errors.
Status: DOC
Source: doc/simd.adoc:195-203, :329-331; test/compile_fail_simd_*.cpp
Oracle: TU fails to compile

### C.SIMD.CTOR.1: construction and conversion
Applies to: `vec` constructors and conversion operators
Statement: Broadcast accepts only the exact element type. The generator constructor sets lane `i` to
           `gen(std::integral_constant<int, i>{})` and the generator must return exactly `T`.
           Construction from and conversion to `std::array<basis_type, N>` never check and are `noexcept`.
           The converting constructor converts between widths and policies of one signedness, or
           between the policies of one float width; a lane out of range for the target throws
           `std::domain_error` whatever the policy; float policy conversions copy every lane unchanged
           including infinities and NaNs. Conversions between signed and unsigned, `f32` and `f64`, or
           integer and float are compile errors. `operator[]` is read only with precondition `0 <= i < N`.
Status: DOC
Source: doc/simd.adoc:100-125, :203, :215, :338; test/compile_fail_simd_sign_conversion.cpp,
        compile_fail_simd_float_conversion.cpp, compile_fail_simd_float_int_conversion.cpp
Oracle: scalar conversion per lane; TU fails to compile

### C.SIMD.UNSIGNED.1: unsigned lanes
Applies to: vectors of U element types (8 to 64 bit)
Statement: Error lanes are: `+ ++` the sum wraps; `- --` the difference would be negative; `*` the product
           exceeds MAX; `/ %` the divisor is zero; `<<` by the C.UINT.SHL.1 condition; `>>` `rhs >= N`;
           `& | ^ ~` never. Every lane computation is free of undefined behavior: shift counts are
           sanitized and a zero divisor lane takes the error path before any lane is divided.
           The 64-bit product check must agree with the exact product for every operand pair.
           Answer (Q-01): the `<<` condition is the formula `bit_width(lhs) + rhs >= N` per lane, not
           representability: a lane `u8{1} << u8{7}` is an error lane (simd.adoc:239-241).
Status: DOC; ANSWERED(Q-01)
Source: doc/simd.adoc:217-261; OPEN_QUESTIONS.md Q-01
Oracle: scalar loop; cpp_int; UBSan

### C.SIMD.SIGNED.1: signed lanes
Applies to: vectors of S element types (8 to 64 bit)
Statement: Error lanes are as C.SINT.TABLE.1 per lane, including `min / -1`, `min % -1` and `-min`
           (`std::domain_error` under `throw_exception`, handler kind `overflow`). `saturate` clamps
           toward the side the exact result left the range on; `min / -1` and `-min` clamp to MAX and
           `min % -1` yields 0. No lane computation has undefined behavior. `min * 1` fits and
           `min * -1` does not. `overflowing_div` and `overflowing_mod` flag the `min / -1` lanes and
           return the wrapped values (`min` and 0). There are no shift functions.
Status: DOC
Source: doc/simd.adoc:263-297
Oracle: scalar loop; cpp_int; UBSan

### C.SIMD.FLOAT.1: float lanes
Applies to: vectors of F element types and policy forms
Statement: A lane is an error lane exactly when its IEEE result is not finite. The lowest failing lane is
           classified as the scalar type classifies it (C.FLOAT.CLASSIFY.1, C.FLOAT.THROW.1). A handler
           receives the scalar arguments for every failing lane. `overflowing_add sub mul div` return the
           raw lanes and the mask of the lanes the operator would have reported, for every policy, and
           are the only free function family.
           Documented exception: on x87 targets a signaling NaN may be reported as "Operation with NAN",
           and with `-fexcess-precision=fast` a result just beyond `max` may throw for the scalar type
           but not for the vector lane.
           Answer (Q-03): these two x87 effects are in contract as described and are not findings.
           Otherwise the clause holds in the environment of C.FLOAT.ENV.1.
Status: DOC; ANSWERED(Q-03)
Source: doc/simd.adoc:299-342; OPEN_QUESTIONS.md Q-03
Oracle: scalar loop; ieee

### C.SIMD.FLOAT.2: float comparisons and lane algorithms
Applies to: comparisons, `select min max clamp reduce_min reduce_max` on float vectors
Statement: Comparisons are IEEE: a NaN lane compares unequal to everything, `-0.0 == +0.0`. Lane `i` of
           `min`, `max`, `clamp` is `std::min`, `std::max`, `std::clamp` of lane `i`: `min(a, b)` and
           `max(a, b)` return `a` when the lanes are unordered or equal (so the sign of zero of `a` is
           kept), and `clamp` leaves a NaN lane NaN. `select` returns the chosen lane bit for bit,
           including `-0.0`. `reduce_min` and `reduce_max` require that no lane is NaN; when both zeros
           are the extreme, which one is returned is unspecified.
Status: DOC
Source: doc/simd.adoc:74-76, :162-172, :333-336
Oracle: scalar loop with bit comparison; both backends

### C.SIMD.FREE.1: free function families
Applies to: `saturating_* overflowing_* checked_* strict_* widening_* add<P> ...` on integer vectors
Statement: Each applies the scalar function lane by lane. `overflowing_*` return the wrapped lanes and
           the error mask. `checked_*` return `std::nullopt` when any lane fails. `saturating_div mod` and
           `overflowing_div mod` throw `std::domain_error` on a zero divisor lane. `widening_add` and
           `widening_mul` return exact results in lanes twice as wide for 8, 16 and 32 bit lanes.
           `shl` and `shr` families exist for unsigned elements only.
Status: DOC
Source: doc/simd.adoc:146-160, :260-261, :296-297
Oracle: scalar loop

### C.SIMD.REDUCE.1: reductions
Applies to: `reduce reduce_min reduce_max` and the mask reductions
Statement: `reduce` folds left in lane order with the element's operation (default `+`), so it reports
           what the scalar left fold reports. `reduce_min` and `reduce_max` return the extreme lane and
           are `noexcept`. `all_of any_of none_of reduce_count reduce_min_index reduce_max_index` have
           their `std::simd` meaning on both backends.
Status: DOC
Source: doc/simd.adoc:168-180
Oracle: scalar left fold

### C.SIMD.LOAD.1: loads and stores
Applies to: `unchecked_load partial_load unchecked_store partial_store`
Statement: Ranges and iterators must have exactly the element type. `unchecked_load` and
           `unchecked_store` require at least `N` elements; a static extent shorter than `N` is a compile
           error. `partial_load` reads `min(size, N)` elements and zero fills the remaining lanes.
           `partial_store` writes `min(size, N)` lanes and nothing beyond.
Status: DOC
Source: doc/simd.adoc:182-190, :207-215
Oracle: scalar copy; ASan for out-of-range access

### C.SIMD.BACKEND.1: backends agree
Applies to: every vec operation
Statement: The `std::simd` backend and the portable array backend
           (`BOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND`) run the same safe number logic and give the
           same values, errors and handler calls. Lane counts that are not a power of two, and padding
           lanes, never cause a spurious error or signal. A mask from a vector of one lane size cannot
           select between vectors of another lane size.
Status: DOC
Source: doc/simd.adoc:45-76, :205
Oracle: differential between backends (PLAN 2.4)

---

## 12. BIT

### C.BIT.STD.1: counting and power-of-two queries
Applies to: `has_single_bit bit_floor bit_width countl_zero countl_one countr_zero countr_one popcount`
            on every unsigned library type including `bounded_uint` and policy forms
Statement: Each returns what the `std::` function of the same name returns for the underlying value
           (Boost.Int128's for `u128`). `bit_floor(0) == 0`, `bit_width(0) == 0`. All are `noexcept` and
           `constexpr`. `bit_floor` returns the safe type; the others return `bool` or `int`.
           Answer (Q-12): for `bit_floor` of a `bounded_uint` whose result is below `Min`, C.BIT.CEIL.1
           governs: the result must be reported to the caller, and the `noexcept` is not a promise
           there.
Status: DOC; ANSWERED(Q-12)
Source: doc/bit.adoc:13-68, :98-153; OPEN_QUESTIONS.md Q-12
Oracle: `std::` function on the underlying value; cpp_int for 128-bit

### C.BIT.CEIL.1: bit_ceil
Applies to: `bit_ceil` on every unsigned library type; `bit_floor` on `bounded_uint` for the bounded rule
Statement: `bit_ceil(x)` returns the smallest power of two not less than `x`.
           DOC: "Undefined behavior if the result is not representable in the underlying type."
           Answer (Q-12), option (a):
           (a) for the non-bounded types that documented case stays out of scope: it is not a
               finding;
           (b) for a `bounded_uint`, a `bit_ceil` or `bit_floor` result that lies outside `[Min, Max]`
               must be reported to the caller. It must not be stored in the returned object
               (C.BOUNDED.INVARIANT.1) and the call must not end in `std::terminate`. The `noexcept`
               of the synopsis is therefore not a promise for bounded arguments;
           (c) the exemption of (a) covers the non-bounded types only. For a `bounded_uint`, a
               `bit_ceil` result that is not representable in the underlying type is in scope:
               undefined behavior or a silent wrong value there is S1.
           Not settled: the exception type of (b) (the bounded constructor throws
           `std::domain_error`); do not file on the type alone.
           Observed today (lead, see D-24): `bit_ceil(bounded_uint<0U, 50U>{40})` and
           `bit_floor(bounded_uint<10U, 20U>{12})` call `std::terminate` with `std::domain_error` in
           flight.
Status: ANSWERED(Q-12)
Source: OPEN_QUESTIONS.md Q-12; doc/bit.adoc:35-45, :47-56; inc/bit.hpp:56-106;
        review/scratch/contract/ex/extra.cpp (TEST 2, 3)
Oracle: `std::bit_ceil` for representable results; for a bounded result outside the domain: an
        exception reaches the caller, the process does not terminate, and no out-of-domain object
        exists (raw range check, UBSan)

### C.BIT.ROT.1: rotation
Applies to: `rotl rotr` on non-bounded unsigned types
Statement: Return `std::rotl` and `std::rotr` of the underlying value for every `int` count, including
           negative counts and counts `>= N`. `noexcept`. Not available for `bounded_uint` (compile error).
Status: DOC
Source: doc/bit.adoc:70-96
Oracle: `std::rotl`, `std::rotr`

### C.BIT.SWAP.1: byteswap and bitswap
Applies to: `byteswap bitswap` on non-bounded integer safe types (signed types DERIVED from the
            `non_bounded_integral_library_type` constraint)
Statement: `byteswap` reverses the bytes and `bitswap` reverses all `N` bits of the value's
           representation. Both are involutions and `noexcept`. Not available for bounded types.
Status: DOC
Source: doc/bit.adoc:155-182
Oracle: reference bit reversal

---

## 13. UTIL

### C.UTIL.ISQRT.1: isqrt
Applies to: non-bounded unsigned types
Statement: Returns the largest `r` with `r * r <= val`, for every `val` including MAX. Never errors.
Status: DOC
Source: doc/integer_utilities.adoc:21-44
Oracle: cpp_int `sqrt`

### C.UTIL.RTZ.1: remove_trailing_zeros, is_power_10, is_power_2
Applies to: non-bounded unsigned types
Statement: `remove_trailing_zeros(n)` returns `{trimmed_number, number_of_removed_zeros}` with
           `trimmed_number * 10^number_of_removed_zeros == n` and `trimmed_number % 10 != 0` when `n != 0`;
           for `n == 0` it returns `{0, 0}`. `is_power_10(n)` is true exactly for `n` in
           `{1, 10, 100, ...}`. `is_power_2(n)` is true exactly when one bit is set and is `noexcept`.
Status: DOC
Source: doc/integer_utilities.adoc:46-125, :246-262
Oracle: cpp_int

### C.UTIL.ILOG.1: integer logarithms
Applies to: `ilog2 ilog10 ilog` on non-bounded unsigned types
Statement: Return `floor(log_b(n))` as `int`. `ilog2(0)`, `ilog10(0)` and `ilog(0, base)` throw
           `std::domain_error`. `ilog(n, base)` throws `std::domain_error` when `base < 2` and returns 0
           when `n < base`.
Status: DOC
Source: doc/integer_utilities.adoc:127-211
Oracle: cpp_int

### C.UTIL.IPOW.1: ipow
Applies to: non-bounded unsigned types, all policy forms
Statement: Returns `a^b`, with `ipow(a, 0) == 1`. When `a^b` is representable the exact value is returned
           and no error is reported, whatever intermediate squarings exist. When it is not representable
           the behavior "follows the overflow policy of the safe integer type" (default:
           `std::overflow_error`). The synopsis marks the function `noexcept`, which contradicts this
           sentence; observed: it is not `noexcept` and throws (D-17).
Status: DOC
Source: doc/integer_utilities.adoc:213-244
Oracle: cpp_int plus policy-table

### C.UTIL.ABSDIFF.1: abs_diff
Applies to: every integer safe type (`integral_library_type`; the page names U and `bounded_uint`)
Statement: Returns `|a - b|`, computed as `a - b` when `a >= b` and `b - a` otherwise. Commutative.
           For unsigned non-bounded types it never errors.
           Answer (Q-11), option (a), "the noexcept should be removed":
           (a) when `|a - b|` cannot be returned (a signed type with `|a - b| > MAX`, a bounded type
               with `|a - b|` outside `[Min, Max]`), the error must reach the caller through the
               type's policy: an exception for the default types, the policy's response for
               `sat_*`, `strict_*` and handler types;
           (b) ending in `std::terminate` is a finding (S2);
           (c) the `noexcept` of the synopsis and of the code is to be removed. It is not a promise,
               and `noexcept(abs_diff(a, b))` being true for a type whose subtraction can throw is
               part of the same defect.
           DERIVED, not fixed by the answer: the exception is the one the type's subtraction throws
           (`std::overflow_error` for the default signed types by C.SINT.TABLE.1; C.BOUNDED.ARITH.2
           for bounded types). A wrong exception type alone is a lead.
           Observed today (lead, see D-15): `abs_diff(i8{127}, i8{-128})` calls `std::terminate`.
Status: ANSWERED(Q-11)
Source: OPEN_QUESTIONS.md Q-11; doc/integer_utilities.adoc:264-291; inc/integer_utilities.hpp:167-171;
        review/scratch/contract/p03_multi.cpp (TEST 2); test/test_signed_abs_diff.cpp has no error case
Oracle: cpp_int. For a result that cannot be returned, with the default types: an exception reaches
        the caller, with no termination and no returned value

### C.UTIL.DIVCEIL.1: div_ceil and next_multiple_of
Applies to: every integer safe type (`integral_library_type`; the page names U and `bounded_uint`)
Statement: `div_ceil(a, b)` returns the smallest integer not less than the exact quotient.
           `next_multiple_of(a, b)` returns the smallest `m >= a` with `m % b == 0`, equal to
           `div_ceil(a, b) * b`; it returns `a` when `a` is a multiple of `b` and 0 when `a == 0`.
           Answer (Q-11), option (a), "the noexcept should be removed":
           (a) `b == 0`, and a result that cannot be returned (`next_multiple_of(u8{255}, u8{2})`,
               `div_ceil(MIN, -1)`, a bounded result outside `[Min, Max]`), must reach the caller as
               an error through the type's policy: an exception for the default types. The page's
               "Must not be zero" does not make `b == 0` a precondition with unspecified behavior;
           (b) ending in `std::terminate` is a finding (S2);
           (c) the `noexcept` of the synopsis and of the code is to be removed and is not a promise;
           (d) both functions must compile for signed types and return the documented result
               (`div_ceil(i32{7}, i32{2}) == i32{4}`). Rejecting signed operands is an API finding.
               For a negative exact quotient the page's definition is the ceiling, stated at
               integer_utilities.adoc:295 and :317 (`div_ceil(i32{-7}, i32{2}) == i32{-3}`); its
               shorthand "Otherwise, returns `a / b + 1`" (:306) is written for a non-negative
               quotient and would give -2. A claim about a negative quotient must name which
               sentence it relies on.
           DERIVED, not fixed by the answer: the exception is the one the failing inner operation
           of the type throws (`std::domain_error` for `b == 0`, `std::overflow_error` for a result
           above MAX, by C.UINT.TABLE.1 and C.SINT.TABLE.1). A wrong exception type alone is a lead.
           Not settled: `next_multiple_of` with a negative `b`, where the page's two definitions
           disagree (for `a = 7`, `b = -2`: 8 by "smallest `m >= a`", 6 by `div_ceil(a, b) * b`). Do not
           file on that case alone.
           Observed today (leads, see D-15, D-16): `div_ceil(u32{10}, u32{0})` and
           `next_multiple_of(u8{255}, u8{2})` call `std::terminate`; `div_ceil(i32{7}, i32{2})` does not
           compile.
Status: ANSWERED(Q-11)
Source: OPEN_QUESTIONS.md Q-11; doc/integer_utilities.adoc:293-352; inc/integer_utilities.hpp:173-201;
        review/scratch/contract/p03_multi.cpp (TEST 3 to 5); test/test_div_ceil.cpp and
        test/test_next_multiple_of.cpp have no error case and no signed case
Oracle: cpp_int for the value; TU compiles for signed operands; for `b == 0` or a result that cannot
        be returned, with the default types: an exception reaches the caller, with no termination

### C.UTIL.HASH.1: std::hash
Applies to: `std::hash<T>` for every library type (U, S, F, bounded, policy forms)
Statement: `noexcept`. Values that compare equal hash equal. For hardware-backed types the hash equals
           `std::hash` of the underlying builtin value. `u128` and `i128` use the Boost.Int128 hash.
           Float types follow `std::hash<float>` and `std::hash<double>` exactly, including signed zeros;
           a NaN value can be hashed.
Status: DOC
Source: doc/functional.adoc:13-36
Oracle: `std::hash` on the underlying value

### C.UTIL.RANDOM.1: uniform_int_distribution
Applies to: `boost::random::uniform_int_distribution<SafeT>` for U, S and `bounded_uint`
            (`bounded_int` is admitted by the constraint: DERIVED)
Statement: Every generated value `v` satisfies `a() <= v <= b()`. The default range is
           `[numeric_limits<SafeT>::min(), numeric_limits<SafeT>::max()]`, which for a bounded type is
           its declared bounds, so a bounded result always satisfies C.BOUNDED.INVARIANT.1. Works with
           standard and Boost engines. `min max a b param reset`, `==`, `!=` and stream I/O behave as for
           the Boost distribution. `min <= max` is a precondition (`BOOST_ASSERT`: DERIVED).
           Not part of the convenience header.
Status: DOC
Source: doc/random.adoc:13-117; inc/random.hpp
Oracle: range check over many draws and engines

---

## 14. NUM

### C.NUM.GCD.1: gcd
Applies to: non-bounded integer safe types (the page names U; S is DERIVED from the constraint and
            test/test_signed_gcd.cpp)
Statement: Returns the greatest common divisor, a non-negative value; `gcd(0, 0) == 0`.
           Delegates to `std::gcd` (or `int128::gcd`).
           Answer (Q-12), option (a): the delegation does not turn the standard function's
           preconditions into preconditions of the safe function. When the mathematical result is
           not representable in `T` (`gcd(MIN, 0)`, `gcd(0, MIN)` and `gcd(MIN, MIN)`, whose result is
           `2^(N-1)`), a silent wrong value or undefined behavior is a finding (S1).
           Not settled by the answer: how the error is to be reported (the exception type, the
           response of `sat_*`, `strict_*` and handler types) and what becomes of the documented
           `noexcept`. A finding rests on the silent wrong value or the undefined behavior with the
           default types.
           Observed today (lead, see D-23): `gcd(i8{-128}, i8{0}) == i8{-128}`, a negative value with
           no error.
Status: ANSWERED(Q-12)
Source: OPEN_QUESTIONS.md Q-12; doc/numeric.adoc:21-46; inc/numeric.hpp;
        review/scratch/contract/p03_multi.cpp (TEST 10)
Oracle: cpp_int. For a result that is not representable: no value may come back without an error;
        UBSan

### C.NUM.LCM.1: lcm
Applies to: as C.NUM.GCD.1
Statement: Returns the least common multiple; 0 when either argument is 0. Delegates to `std::lcm` (or
           `int128::lcm`), whose behavior is undefined when the result is not representable.
           Answer (Q-12), option (a): that inherited undefined behavior is not a precondition of the
           safe function. When the least common multiple is not representable in `T`, a silent
           wrong value or undefined behavior is a finding (S1).
           Not settled by the answer: how the error is to be reported (the exception type, the
           response of `sat_*`, `strict_*` and handler types) and what becomes of the documented
           `noexcept`. A finding rests on the silent wrong value or the undefined behavior with the
           default types.
           Observed today (lead, see D-23): `lcm(u32{65536}, u32{65537}) == u32{65536}` and
           `lcm(i8{64}, i8{3}) == i8{-64}`, both with no error.
Status: ANSWERED(Q-12)
Source: OPEN_QUESTIONS.md Q-12; doc/numeric.adoc:48-73; inc/numeric.hpp;
        review/scratch/contract/ex/extra.cpp (TEST 1)
Oracle: cpp_int. For a result that is not representable: no value may come back without an error;
        UBSan

### C.NUM.MID.1: midpoint
Applies to: as C.NUM.GCD.1
Statement: Returns the midpoint of `a` and `b` without overflow for every pair, rounded toward `a` when
           the exact midpoint is not an integer (`midpoint(1, 4) == 2`, `midpoint(4, 1) == 3`). `noexcept`.
Status: DOC
Source: doc/numeric.adoc:75-101, :124-126
Oracle: cpp_int

---

## 15. CMATH

### C.CMATH.VALUE.1: value functions classify their result
Applies to: `sin cos tan asin acos atan atan2 sinh cosh tanh asinh acosh atanh exp exp2 expm1 log log2
            log10 log1p logb sqrt cbrt pow hypot erf erfc tgamma lgamma floor ceil trunc round nearbyint
            rint abs fabs fmod remainder fdim fmin fmax copysign nextafter fma ldexp scalbn scalbln`
            on `f32` and `f64`
Statement: The `std::` function is evaluated on the underlying value and its result is classified:
           finite: returned as the same safe type; `+inf`: `std::overflow_error`; `-inf`:
           `std::underflow_error`; NaN: `std::domain_error`. The result is validated, not the input.
           Documented cases: `sqrt(-1.0)` domain; `pow(2.0, 2000.0)` overflow; `pow(0.0, -1.0)` overflow;
           `fmod(1.0, 0.0)` domain; `fmax(NaN, 3.0) == 3.0` without throwing; `fmax(+inf, 3.0)` overflow;
           `copysign(+inf, -1.0)` underflow; a `tgamma` pole throws; a scaled result that becomes an
           infinity throws. By the same rule `log(0.0)` (result `-inf`) throws `std::underflow_error`.
Message: "<Category> detected in fN <function>", for example "Domain error detected in f64 sqrt" (DERIVED)
Status: DOC
Source: doc/cmath.adoc:13-15, :28, :36-65, :141, :154, :188, :197-198, :234; examples.adoc cmath output
Oracle: classify `std::fn(underlying)` with the ieee result classifier

### C.CMATH.VALUE.2: fidelity of the returned value
Applies to: as C.CMATH.VALUE.1
Statement: DOC: "Each wrapper ... delegates to the corresponding `std::` function", so at runtime the
           finite value returned equals the `std::` result on the same platform.
           Answer (Q-13), option (a): a constant-evaluated call need not equal the runtime call bit
           for bit; a last-bit difference between compile time and runtime is not a finding. A
           different error outcome is a finding: one of the two reports an error (a compile error
           in constant evaluation, an exception at runtime) where the other returns a value.
           Whether a call is usable in constant expressions at all is C.CMATH.CONSTEXPR.1.
Status: ANSWERED(Q-13)
Source: OPEN_QUESTIONS.md Q-13; doc/cmath.adoc:14, :73-75; inc/cmath.hpp:35-52;
        review/scratch/contract/cc/constexpr_sqrt.cpp
Oracle: `std::fn` on the underlying value at runtime; differential constexpr vs runtime on error
        versus no error only

### C.CMATH.TYPES.2: policy forms of the float types
Applies to: every `<cmath>` wrapper called with `sat_f32`, `sat_f64` or `basic_fN<H>`
Statement: Answer (Q-20), option (c): the wrappers accept the saturating and handler forms and always
           throw on a non-finite result, exactly as for `f32` and `f64` (C.CMATH.VALUE.1): `+inf`
           throws `std::overflow_error`, `-inf` throws `std::underflow_error`, NaN throws
           `std::domain_error`. The type's policy does not decide the outcome: a `sat_f32` or `sat_f64`
           argument does not get the raw non-finite result back, and a handler's return value does
           not replace the exception. `sqrt(sat_f64{-1.0})` throws `std::domain_error`. A finite
           result is returned in the argument's type.
           That the page names only `f32` and `f64` (cmath.adoc:13, :22) is a doc gap (D-21, at most
           S4). Accepting the other forms is not an API finding.
Status: ANSWERED(Q-20)
Source: OPEN_QUESTIONS.md Q-20; doc/cmath.adoc:13, :22, :28; inc/cmath.hpp:35-52;
        inc/detail/float_basis.hpp:652-676; review/scratch/contract/p03_multi.cpp (TEST 10)
Oracle: classify `std::fn(underlying)` with the ieee result classifier, for `sat_*` and handler
        arguments; the exception type must match C.CMATH.VALUE.1

### C.CMATH.TYPES.1: not for bounded_float
Applies to: every `<cmath>` wrapper
Statement: The wrappers accept `f32` and `f64` and are not provided for `bounded_float` (compile error).
           For the `sat_*` and handler forms of the float types see C.CMATH.TYPES.2.
Status: DOC
Source: doc/cmath.adoc:22-24
Oracle: TU fails to compile

### C.CMATH.CLASSIFY.1: classification predicates
Applies to: `isnan isinf isfinite isnormal signbit fpclassify` on `f32`, `f64`
Statement: Never throw; `noexcept` and `constexpr`. Each returns what the `std::` function returns for the
           underlying value, for every bit pattern: `signbit` is true for `-0.0` and negative infinity;
           `fpclassify` returns one of `FP_ZERO FP_SUBNORMAL FP_NORMAL FP_INFINITE FP_NAN`;
           `isnormal` is false for zero, subnormal, infinite and NaN.
Status: DOC
Source: doc/cmath.adoc:236-272
Oracle: `std::` predicates on every class of value including subnormals and signaling NaNs

### C.CMATH.COMPARE.1: comparison predicates
Applies to: `isgreater isgreaterequal isless islessequal islessgreater isunordered`
Statement: Never throw; `noexcept` and `constexpr`. Each returns the ordered comparison, and `false` when
           either operand is NaN, except `isunordered`, which is `true` exactly when either is NaN.
Status: DOC
Source: doc/cmath.adoc:274-309
Oracle: `std::` predicates

### C.CMATH.INT.1: integer-returning functions
Applies to: `lround llround lrint llrint` (return `i64`), `ilogb` (returns `i32`) on `f32`, `f64`
Statement: A NaN or infinite input throws `std::domain_error`. `ilogb` also throws `std::domain_error` for
           zero. For a finite input whose rounded value fits the standard function's return type the
           result equals the `std::` result (`lround`: halfway cases away from zero, `lround(2.5) == 3`;
           `lrint`: current rounding mode; `ilogb(8.0) == 3`). Not `constexpr`.
Status: DOC
Source: doc/cmath.adoc:31, :69, :75, :311-347
Oracle: `std::` function for in-range inputs

### C.CMATH.INT.2: finite input out of range, and the result width
Applies to: `lround llround lrint llrint`
Statement: The page says the return type "matches the corresponding standard return type"; all four
           return `i64`.
           Answer (Q-12), option (a): the unspecified result of the standard function is not a
           precondition of the safe function. For a finite input whose rounded value is outside
           the range the function can return, a silent wrong value or undefined behavior is a
           finding (S1). The call must not return an integer other than the correctly rounded
           value without reporting an error. This holds on every target, including those where
           `long` is 32 bits while the result type is `i64`.
           Not settled by the answer: how the error is to be reported (non-finite inputs throw
           `std::domain_error`, C.CMATH.INT.1), and whether a rounded value that fits `i64` but not
           `long` must be returned or may be reported as an error. Do not file on those alone.
           Observed today (lead, see D-22): `lround(f64{1e30}) == i64{INT64_MAX}` with no error on
           arm64.
Status: ANSWERED(Q-12)
Source: OPEN_QUESTIONS.md Q-12; doc/cmath.adoc:314-316; inc/cmath.hpp:251-259;
        review/scratch/contract/p03_multi.cpp (TEST 10)
Oracle: exact rounding of the input with cpp_int or MPFR: the result equals the correctly rounded
        value, or an error is reported

### C.CMATH.CONSTEXPR.1: constant evaluation
Applies to: value functions and predicates
Statement: DOC: the value functions and the classification and comparison predicates are `constexpr`,
           and an exceptional result in constant evaluation is a compile error.
           Answer (Q-13), option (a): usability in a constant expression is promised only where the
           standard library function the wrapper delegates to is itself usable in constant
           expressions on that compiler and standard library. A compiler that rejects
           `constexpr auto r = sqrt(f64{4.0});` for that reason (observed: Clang 21 rejects `sqrt` and
           `floor`, GCC 16 accepts them) is not an `api` or `diagnostics` finding. The unconditional
           sentence of cmath.adoc:73 is at most a `doc` item (D-20).
           Where a call is usable in constant evaluation, an exceptional result must be a compile
           error, and the error outcome must match the runtime call (C.CMATH.VALUE.2).
Status: DOC; ANSWERED(Q-13)
Source: doc/cmath.adoc:73-74; OPEN_QUESTIONS.md Q-13; review/scratch/contract/cc/constexpr_sqrt.cpp,
        constexpr_floor.cpp
Oracle: constant-evaluability probe on compilers whose `std::` function is `constexpr`; see D-20

---

## 16. LIMITS

### C.LIMITS.INT.1: integer specializations delegate
Applies to: `std::numeric_limits<T>` for U and S (policy forms through the partial specialization: DERIVED)
Statement: Every static constant equals the same member of `std::numeric_limits<basis_type>`.
           `min() max() lowest()` return the basis limits wrapped in `T`. `epsilon round_error infinity
           quiet_NaN signaling_NaN denorm_min` return `T{0}`. `is_specialized` is true.
           Answer (Q-16): where the page's tables disagree with delegation, delegation is the
           contract (C.LIMITS.INT.2).
Status: DOC; ANSWERED(Q-16)
Source: doc/limits.adoc:13-14, :46-100, :143-206; OPEN_QUESTIONS.md Q-16
Oracle: member-by-member comparison with the basis type

### C.LIMITS.INT.2: values the tables state
Applies to: `std::numeric_limits<T>` for U
Statement: Answer (Q-16), option (a): delegation to the basis type (C.LIMITS.INT.1) is the contract and
           the page's tables are doc errors (D-06, at most S4). The required values are those of
           `std::numeric_limits<basis_type>`: for the unsigned types `is_modulo == true` and
           `max_digits10 == 0`, and `digits10 == 19` for `u64`. The table values (`is_modulo == false`,
           `max_digits10` of 3, 5, 10, 20, 39, `digits10` of 18 for `u64`) are not required. This
           includes `is_modulo`, although the table gives a reason for `false`.
Status: ANSWERED(Q-16)
Source: OPEN_QUESTIONS.md Q-16; doc/limits.adoc:75-78 against :121, :133-141; inc/limits.hpp:45, :48;
        review/scratch/contract/p02_conv.cpp
Oracle: member-by-member comparison with the basis type

### C.LIMITS.FLOAT.1: float specializations
Applies to: `std::numeric_limits<f32>`, `std::numeric_limits<f64>` and policy forms
Statement: Every member delegates to `float` or `double`: `is_iec559`, `has_infinity`, `has_quiet_NaN`,
           `has_signaling_NaN` true, `is_modulo` false, `round_style == std::round_to_nearest`, digits and
           exponents as the table. `min()` is the smallest positive normal value, `lowest() == -max()`.
           `infinity() quiet_NaN() signaling_NaN()` return non-finite values without throwing.
Status: DOC
Source: doc/limits.adoc:208-254
Oracle: member-by-member comparison with the basis type

### C.LIMITS.BOUNDED.1: bounded integer specializations
Applies to: `std::numeric_limits<bounded_uint<Min, Max>>` (documented) and `bounded_int` (DERIVED)
Statement: Constants delegate to the underlying builtin type. `min()` is `Min`, `max()` is `Max`,
           `lowest() == min()`. `epsilon round_error infinity quiet_NaN signaling_NaN denorm_min` return
           `min()`. Every returned object satisfies C.BOUNDED.INVARIANT.1.
Status: DOC
Source: doc/limits.adoc:256-319; inc/limits.hpp (bounded_int specialization)
Oracle: raw value comparison with the bounds

### C.LIMITS.BFLOAT.1: bounded_float specialization
Applies to: `std::numeric_limits<bounded_float<Min, Max>>`
Statement: `min()` is `Min` (not the smallest positive value), `max()` is `Max`, `lowest() == min()`; the
           non-applicable functions return `min()`. `is_integer`, `is_exact`, `has_infinity`,
           `has_quiet_NaN`, `has_signaling_NaN`, `is_iec559`, `is_modulo` are false; `is_bounded` is true.
Status: DOC
Source: doc/limits.adoc:321-373; bounded_float.adoc:148
Oracle: member checks

---

## 17. API

### C.API.MECH.1: how rejections are implemented
Applies to: every "compile error" clause in this file
Statement: Observed mechanism, which decides the oracle:
           (a) mixed-width, mixed-policy and mixed-bounds operators, and unary minus on unsigned
               types, have a deduced return type and a `static_assert` in the body: using them is a
               hard error, also inside a `requires` expression;
           (b) construction from `bool`, and bitwise or shift operators on signed types, have a
               declared signature and a `static_assert` in the body: a `requires` expression and
               `std::is_constructible` report them as valid, and the error appears only when the
               function body is instantiated;
           (c) float construction from a non-basis type is `= delete`: traits report it as invalid.
           Answer (Q-09), option (a): a hard error with a `static_assert` message at the point of use
           is the documented design, and none of the above is a finding. A disabled operation need
           not be SFINAE-friendly. It is not a finding when a trait or concept reports a disabled
           operation as valid (`std::is_constructible_v<u8, bool>` is true; `requires { a & a; }` is
           satisfied for `i32`), nor when probing one in a `requires` expression is a hard error
           instead of `false` (mixed widths, `-u32{}`). The contract of every rejection clause is
           that a translation unit which uses the construct fails to compile.
Status: ANSWERED(Q-09)
Source: OPEN_QUESTIONS.md Q-09; doc/design.adoc:112-113, :242-252;
        inc/detail/unsigned_integer_basis.hpp:65-70, :193-197, :895-1030;
        inc/detail/signed_integer_basis.hpp:112-146; inc/detail/float_basis.hpp:67-69;
        review/scratch/contract/cc/ (mixed_requires, unsigned_neg_requires, signed_bitand_requires,
        u8_from_bool_trait)
Oracle: `TU fails to compile` for every rejection clause, as a whole-TU check. Never a `requires`
        expression or a trait, unless the clause names one

### C.API.IMPLICIT.1: no implicit conversions
Applies to: every safe type and every builtin type, both directions, every width
Statement: There is no implicit conversion from a builtin to a safe type or from a safe type to a
           builtin, also at equal width: copy initialization (`u8 x = 1;`), passing a builtin where a
           safe type is expected, returning one for the other, and `std::uint8_t y = u8{1};` are
           ill-formed. There is no implicit conversion between different safe types; the direct
           conversions of C.CONV.SAFE2SAFE.1 are explicit (`static_cast`) only.
           Answer (Q-05): there must be no implicit truthy value. A safe value used where the
           language converts contextually to `bool` (`if (x)`, `while (x)`, `!x`, `x && y`, `x || y`,
           `x ? a : b`) must not compile (C.CONV.TARGETS.1).
           Observed today (lead, see D-04): `if (u8{2})` compiles and takes the true branch.
Status: DOC; ANSWERED(Q-05)
Source: doc/design.adoc:36-39, :256-257; comparisons.adoc:68-69; OPEN_QUESTIONS.md Q-05
Oracle: `std::is_convertible_v` is false in both directions; TU fails to compile. The contextual
        conversion to `bool` needs a whole-TU check, because `std::is_convertible_v<u8, bool>` does
        not see an explicit conversion operator

### C.API.MIXWIDTH.1: mixed-width operations
Applies to: arithmetic, shift, bitwise and comparison operators, compound assignment, and the named
            free functions, between safe types of different width (U with U, S with S, `f32` with `f64`)
Statement: Compile error. Examples: `u32 + u64`, `u16 < u32`, `u8 += u16`, `saturating_add(u8, u16)`,
           `f32 + f64`.
Status: DOC
Source: doc/design.adoc:41-43, :246-248; unsigned_integers.adoc:557-560; signed_integers.adoc:168-180;
        floats.adoc:289-304; test/compile_fail_unsigned_addition.cpp, compile_fail_float_mixed_ops.cpp
Oracle: TU fails to compile

### C.API.MIXSIGN.1: mixed signedness and mixed family
Applies to: any operator between a U type and an S type, or between an integer and a float safe type
Statement: Compile error, for arithmetic and for comparison (`i32(-1) < u32(1)` does not compile).
           The integer with float case is DERIVED (review/scratch/contract/cc/f32_plus_u32.cpp).
Status: DOC
Source: partials/probe_results.adoc (P6); comparisons.adoc:135; test/cve_corpus/cwe681/compile_fail_*.cpp
Oracle: TU fails to compile

### C.API.MIXPOLICY.1: mixed policies
Applies to: operators, comparisons and named functions between the same width with different policies
            (`u8` with `sat_u8`, `sat_u8` with `strict_u8`, any handler type with any other)
Statement: Compile error. The documented fix is an explicit conversion through `basis_type`.
Status: DOC
Source: doc/policies.adoc:195, :223-234; test/compile_fail_mixed_policy_ops.cpp,
        compile_fail_mixed_policy_compare.cpp, compile_fail_handler_mixed_policy.cpp
Oracle: TU fails to compile

### C.API.MIXBUILTIN.1: safe with builtin operands
Applies to: any operator with one safe operand and one builtin operand
Statement: Compile error: `u8{1} + 1`, `u32{1} < 2U`, `u8{1} == 1`. DERIVED: this also holds when the
           safe operand is wrapped in `std::reference_wrapper` (`std::ref(a) + 1` is rejected).
Status: DOC
Source: doc/comparisons.adoc:172-173; design.adoc:36-37; review/scratch/contract/cc/u8_plus_int.cpp,
        review/scratch/contract/ex/refwrap_builtin.cpp
Oracle: TU fails to compile

### C.API.BOOL.1: construction from bool
Applies to: U and S, all policy forms (floats through C.API.FLOATCTOR.1); bounds of bounded types
Statement: Constructing a safe integer from an argument of type `bool` is a compile error.
Status: DOC
Source: doc/design.adoc:242-244; unsigned_integers.adoc:313-322; signed_integers.adoc:60-62;
        test/compile_fail_unsigned_construction_from_bool.cpp, compile_fail_bounded_bool_bounds.cpp
Oracle: TU fails to compile

### C.API.UNARYMINUS.1: unary minus on unsigned
Applies to: U, `bounded_uint`, all policy forms; unsigned SIMD vectors
Statement: Any use of unary minus is a compile error.
Status: DOC
Source: doc/design.adoc:250-254; unsigned_integers.adoc:553-555;
        test/compile_fail_unsigned_unary_operators.cpp, compile_fail_simd_unary_minus.cpp
Oracle: TU fails to compile

### C.API.SIGNEDBIT.1: bitwise and shift operators on signed types
Applies to: `~ & | ^ << >>` and `&= |= ^= <<= >>=` on S, `bounded_int`, all policy forms; signed vectors
Statement: Any use is a compile error.
Status: DOC
Source: doc/signed_integers.adoc:148-166; bounded_int.adoc:127; test/compile_fail_signed_bitwise.cpp,
        compile_fail_simd_signed_bitwise.cpp, compile_fail_simd_signed_shift.cpp
Oracle: TU fails to compile

### C.API.FLOATCTOR.1: float construction from another type
Applies to: every float policy form
Statement: Construction from any type other than the exact basis type is a compile error: `f32{1.5}`,
           `f64{1.5f}`, `f32{1}`, `f32{true}`. `f32{1.5f}` and `f64{1.5}` compile.
Status: DOC
Source: doc/floats.adoc:111-132; design.adoc:184
Oracle: TU fails to compile; `std::is_constructible_v`

### C.API.FLOATOPS.1: operations the float types do not have
Applies to: `f32 f64` and policy forms; `bounded_float` for unary and `++ --`
Statement: Compile errors: compound assignment (`+= -= *= /= %=`), `++ --`, unary `+` and unary `-`,
           `%`, bitwise and shift operators, and the `saturating_* checked_* strict_* widening_*` and
           generic `add<Policy>` families. Only `+ - * /`, comparisons and `overflowing_*` exist.
Status: DOC
Source: doc/floats.adoc:193, :272-287; design.adoc:192; bounded_float.adoc:102
Oracle: TU fails to compile

### C.API.BOUNDEDMIX.1: bounded types do not mix
Applies to: `bounded_uint`, `bounded_int`, `bounded_float`
Statement: Operations and comparisons between bounded types with different `Min` or `Max` are compile
           errors. Mixing a bounded type with its basis type or with a builtin is a compile error
           (DERIVED: review/scratch/contract/cc/bounded_plus_basis.cpp).
Status: DOC
Source: doc/bounded_uint.adoc:209-212; bounded_int.adoc:115-127; bounded_float.adoc:123-133;
        test/compile_fail_bounded_mixed_ops.cpp, compile_fail_bounded_int_mixed_ops.cpp,
        compile_fail_bounded_float_mixed_ops.cpp
Oracle: TU fails to compile

### C.API.VALID.1: usage that must compile
Applies to: the documented examples
Statement: The following compile and run as documented: every host file in `examples/` that the docs
           include (checked: all pass a GCC 16 syntax check except the two `compile_fail_*` examples,
           which must fail, and the SYCL examples, which need a SYCL toolchain);
           `u8{255}`, `u32{42U}`, `static_cast<std::uint32_t>(u32)`, `static_cast<u32::basis_type>(x)`;
           the `wrapping_handler` example; `compute<Policy>` with `add<Policy>`;
           `sat_u8{static_cast<std::uint8_t>(b)}`; the literal examples; `bounded_uint<0u, 100u> x {100};`;
           `f64{static_cast<double>(static_cast<float>(a))}`; `std::min`, `std::max` and unordered
           containers with operands of one safe type. DERIVED (probe): `std::sort` and
           `std::accumulate` over one safe type compile and run.
           The types are regular, totally ordered (integers), trivially copyable, standard layout, and
           have the size and alignment of the basis type (DERIVED:
           test/compile_integer_type_properties.cpp).
           Answer (Q-17): the two examples of signed_integers.adoc that convert directly between
           safe types are valid usage and must compile: `static_cast<i32>(a) + b` with `a` an `i16`
           (:175-179), and `static_cast<i32>(static_cast<u32>(s) & u32{0xFF})` with `s` an `i32`
           (:160-165). Observed today (lead, see D-03): the conversions they need are rejected
           (C.CONV.SAFE2SAFE.1).
Status: DOC; ANSWERED(Q-17)
Source: doc/examples.adoc; policies.adoc:141-161, :510-525; functional.adoc:13; examples/std_numeric_usage.cpp;
        review/scratch/contract/ex/results.txt, ex/extra.cpp; signed_integers.adoc:160-165, :175-179;
        OPEN_QUESTIONS.md Q-17
Oracle: TU compiles and prints the documented output

### C.API.REFWRAP.1: operators through reference_wrapper
Applies to: same-type operators of U, S, F and bounded types
Statement: The operators are hidden friends, so an operand of type `std::reference_wrapper<T>` (or
           `std::reference_wrapper<const T>`) converts implicitly to `T` and the operation behaves as for
           `T`. Mixed types stay rejected through the wrapper.
Status: DERIVED
Source: test/test_reference_wrapper_operators.cpp; inc/detail/unsigned_integer_basis.hpp:80-81
Oracle: TU compiles; same result as the unwrapped operation

### C.API.HEADERS.1: headers
Applies to: the public headers listed in api_reference.adoc
Statement: Each public header compiles on its own. `<boost/safe_numbers.hpp>` includes every header except
           `fmt_format.hpp`, `random.hpp` and `simd.hpp`. `to_chars` and `from_chars` live in
           `boost::charconv`; everything else in `boost::safe_numbers`; SIMD in `boost::safe_numbers::simd`.
Status: DOC
Source: doc/api_reference.adoc:11-20, :498-569; simd.adoc:20; random.adoc:18; format.adoc:148;
        test/compile_tests/
Oracle: TU compiles with only that header

### C.API.DEVICE.1: device code
Applies to: CUDA and SYCL builds
Statement: On device, an error is recorded in a `device_error_context` and rethrown on the host by
           `synchronize()` with the host exception type. Out of scope unless lane L13 runs (PLAN 1, 7).
Status: DOC
Source: doc/cuda.adoc; sycl.adoc
Oracle: none in this review by default

---

## 18. CA (compile-time precondition checks)

### C.CA.SCOPE.1: when the checks are active
Applies to: builds that define `BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT`
Statement: Off by default. Active only on GCC, or Clang 14 or later, with optimization (`-O1` or higher).
           Inert at `-O0` and on MSVC. On a compiler without the `error` attribute (Clang 13) defining the
           macro is a `#error`.
Status: DOC
Source: doc/compile_time_checks.adoc:17-19, :88, :104-105
Oracle: build with and without the macro at `-O0` and `-O2`

### C.CA.DIAG.1: what is diagnosed
Applies to: integer operations with compile-time-constant operands the optimizer can prove
Statement: A build error is produced when a constant operand:
           (a) makes the divisor zero in `/` or `%` on U or S: policies `throw_exception`, `saturate`,
               `overflow_tuple`, `strict`;
           (b) forms `MIN / -1` or `MIN % -1` on S: policies `throw_exception`, `strict`;
           (c) shifts past the type width on U (`<<`, `>>`): policies `throw_exception`, `strict`.
               Answer (Q-01): for `<<` this is the formula of C.UINT.SHL.1, the same set that fails
               at runtime, so a constant `u8{1} << u8{7}` is diagnosed like any other input of that
               set and that is not a false positive;
           (d) overflows or underflows `+ - *`: policies `throw_exception`, `strict`;
           (e) makes the divisor zero in `div_ceil` or `next_multiple_of`.
           GCC is the reference: it reports every case as a compile error that names the condition
           ("unsigned division by zero", "unsigned addition overflow", "unsigned left shift past type
           width", "signed division overflow (min / -1)"). Clang 14 or later catches the common cases and
           may report through a link error against `_compile_assert_fail`. A few toolchains (Cygwin gcc)
           may miss (d).
Status: DOC; ANSWERED(Q-01)
Source: doc/compile_time_checks.adoc:23-73, :89-92; test/compile_fail_ca_*.cpp; OPEN_QUESTIONS.md Q-01
Oracle: GCC `-O2` build with the macro must fail (PLAN L11)

### C.CA.EXEMPT.1: what is not diagnosed
Applies to: as C.CA.DIAG.1
Statement: No diagnostic for: `saturate` on `+ - *` and shifts; `checked` on anything; `overflow_tuple` on
           `+ - *` and shifts; user handler types; the float types; operands that are not compile-time
           constants; operations that are not reachable with the constant values (inferred from
           "fires only where the operation would otherwise fail at runtime", :25).
           `saturating_add(u8{200}, u8{100})` and `checked_div(u32{10U}, u32{0U})` must build.
Status: DOC
Source: doc/compile_time_checks.adoc:25-26, :53-58, :71-72, :91; policies.adoc:195, :246;
        test/compile_ca_saturating_add.cpp, compile_ca_checked_div_by_zero.cpp
Oracle: GCC `-O2` build with the macro must succeed

### C.CA.NOCHANGE.1: no effect on behavior
Applies to: every program that builds with the macro defined
Statement: The feature "never changes program behavior": runtime results, exceptions and exits are
           identical with the macro on and off, and the runtime checks always apply.
Status: DOC
Source: doc/compile_time_checks.adoc:15, :78, :85, :88
Oracle: differential, macro on vs off (PLAN 2.4)

---

## 19. Coverage table

### Doc pages (33)

| Source | Clauses |
|---|---|
| api_reference.adoc | C.API.HEADERS.1; index page for every family |
| benchmarks.adoc | none: performance is a non-goal (PLAN 1) |
| bit.adoc | C.BIT.STD.1, C.BIT.CEIL.1, C.BIT.ROT.1, C.BIT.SWAP.1 |
| bounded_float.adoc | C.BOUNDED.TYPE.1, .INVARIANT.1, .CTOR.1, .ARITH.1, .DIV.1, .COMPOUND.1, .CONV.1, .CONV.2, .CMP.1, .FLOAT.1; C.API.BOUNDEDMIX.1; C.LIMITS.BFLOAT.1 |
| bounded_int.adoc | C.BOUNDED.TYPE.1, .BOUNDTYPES.1, .CTOR.1, .ARITH.1, .ARITH.2, .DIV.1, .NEG.1, .COMPOUND.1, .CONV.1, .CONV.2, .ASSUME.1, .CMP.1; C.API.BOUNDEDMIX.1, C.API.SIGNEDBIT.1 |
| bounded_uint.adoc | C.BOUNDED.TYPE.1, .BOUNDTYPES.1, .INVARIANT.1, .CTOR.1, .CTOR.2, .ARITH.1, .ARITH.2, .DIV.1, .COMPOUND.1, .CONV.1, .CONV.2, .ASSUME.1, .CMP.1; C.API.BOUNDEDMIX.1 |
| byte_conversions.adoc | C.CONV.BYTES.1, .BYTES.2, .BYTES.3 |
| charconv.adoc | C.CHARCONV.TO.1, .FROM.1, .FROM.2, .FROM.3, .FROM.4, .FLOAT.1, .BASE.1 |
| cmath.adoc | C.CMATH.VALUE.1, .VALUE.2, .TYPES.1, .TYPES.2, .CLASSIFY.1, .COMPARE.1, .INT.1, .INT.2, .CONSTEXPR.1 |
| comparisons.adoc | C.API.IMPLICIT.1, .MIXSIGN.1, .MIXBUILTIN.1; C.BOUNDED.INVARIANT.1, .ARITH.2; C.CONV.UINT.1 |
| compile_time_checks.adoc | C.CA.SCOPE.1, .DIAG.1, .EXEMPT.1, .NOCHANGE.1 |
| cuda.adoc | C.API.DEVICE.1 (out of scope unless L13) |
| design.adoc | C.API.IMPLICIT.1, .MIXWIDTH.1, .BOOL.1, .UNARYMINUS.1, .MECH.1; C.POLICY.CONSTEXPR.1; C.FLOAT.SAT.1; C.BOUNDED.ASSUME.1; C.UINT.ADD.1 |
| empirical_evaluation.adoc | C.BOUNDED.CTOR.1 (example); otherwise none: it reports a study, not behavior |
| examples.adoc | C.API.VALID.1; documented outputs used as message evidence |
| floats.adoc | C.FLOAT.TYPES.1, .THROW.1, .PRESTORED.1, .OVF.1, .SAT.1, .CMP.1, .CONSTEXPR.1; C.CONV.FLOAT.1; C.API.FLOATCTOR.1, .FLOATOPS.1, .MIXWIDTH.1 |
| format.adoc | C.FMT.STD.1, .STD.2, .FMT.1 |
| functional.adoc | C.UTIL.HASH.1 |
| integer_utilities.adoc | C.UTIL.ISQRT.1, .RTZ.1, .ILOG.1, .IPOW.1, .ABSDIFF.1, .DIVCEIL.1 |
| iostream.adoc | C.IO.OUT.1, .IN.1, .IN.2, .IN.3, .IN.4 |
| limits.adoc | C.LIMITS.INT.1, .INT.2, .FLOAT.1, .BOUNDED.1, .BFLOAT.1 |
| literals.adoc | C.CONV.LIT.1, .LIT.2, .LIT.3, .LIT.4 |
| numeric.adoc | C.NUM.GCD.1, .LCM.1, .MID.1 |
| overview.adoc | none: summary and supported compilers; no behavior beyond other pages |
| policies.adoc | C.POLICY.*, C.HANDLER.*, C.UINT.TABLE.1, C.UINT.SHL.1, .SHL.2, .SHR.1, C.SINT.TABLE.1, C.API.MIXPOLICY.1 |
| pretty_printers.adoc | none: debugger visualizers are outside the library's runtime contract |
| random.adoc | C.UTIL.RANDOM.1; C.BOUNDED.BOUNDTYPES.1 |
| reference.adoc | none: bibliography |
| signed_integers.adoc | C.SINT.*; C.CONV.SINT.1, C.CONV.SAFE2SAFE.1; C.API.SIGNEDBIT.1, .MIXWIDTH.1 |
| simd.adoc | C.SIMD.*; C.CONV.SIGN.1; C.FLOAT.SNAN.1 (x87 note) |
| sycl.adoc | C.API.DEVICE.1 (out of scope unless L13) |
| unsigned_integers.adoc | C.UINT.*; C.CONV.UINT.1; C.API.BOOL.1, .UNARYMINUS.1, .MIXWIDTH.1 |
| verification.adoc | C.UINT.MUL.1, .DIV.1; C.SINT.ADDSUB.1, .MUL.1, .DIV.1; C.FLOAT.CLASSIFY.1, .CLASSIFY.2, .VALUE.1, .SOUND.1, .SNAN.1, .ZERO.1, .CMP.1, .ENV.1 |

### Headers (41)

| Source | Clauses |
|---|---|
| include/boost/safe_numbers.hpp | C.API.HEADERS.1 |
| bit.hpp | C.BIT.* |
| bounded_floats.hpp | C.BOUNDED.FLOAT.1, .CTOR.1, .CONV.1, .CONV.2, .CMP.1; C.API.BOUNDEDMIX.1 |
| bounded_integers.hpp | C.BOUNDED.TYPE.1, .INVARIANT.1, .ASSUME.1, .CTOR.1, .CTOR.2, .ARITH.1, .ARITH.2, .DIV.1, .NEG.1, .COMPOUND.1, .CONV.1, .CONV.2, .POLICY.1 |
| byte_conversions.hpp | C.CONV.BYTES.* |
| charconv.hpp | C.CHARCONV.* |
| cmath.hpp | C.CMATH.* |
| detail/compile_assert.hpp | C.CA.* |
| detail/config.hpp | C.BOUNDED.ASSUME.1 (`BOOST_SAFE_NUMBERS_ASSUME`); C.BOUNDED.TYPE.1 (`HAS_BOUNDED_FLOAT`) |
| detail/cuda_error_reporting.hpp | C.API.DEVICE.1 |
| detail/device_error_common.hpp | C.API.DEVICE.1 |
| detail/float_basis.hpp | C.FLOAT.*; C.CMATH.VALUE.1 (result check); C.CONV.FLOAT.1 |
| detail/num_digits.hpp | C.UTIL.ILOG.1 (`ilog10`) |
| detail/rtz.hpp | C.UTIL.RTZ.1 |
| detail/signed_integer_basis.hpp | C.SINT.*; C.CONV.SINT.1; C.API.SIGNEDBIT.1 |
| detail/simd/array_backend.hpp | C.SIMD.BACKEND.1 |
| detail/simd/config.hpp | C.SIMD.BACKEND.1 |
| detail/simd/float_ops.hpp | C.SIMD.FLOAT.1, .FLOAT.2 |
| detail/simd/signed_ops.hpp | C.SIMD.SIGNED.1 |
| detail/simd/std_backend.hpp | C.SIMD.BACKEND.1 |
| detail/simd/unsigned_ops.hpp | C.SIMD.UNSIGNED.1 |
| detail/simd/vec.hpp | C.SIMD.RULE.1, .RULE.2, .POLICY.1, .STRONG.1, .TYPES.1, .MIX.1, .CTOR.1, .FREE.1, .REDUCE.1, .LOAD.1 |
| detail/sycl_error_reporting.hpp | C.API.DEVICE.1 |
| detail/throw_exception.hpp | exception types of every throwing clause; C.API.DEVICE.1 for the device branch |
| detail/type_traits.hpp | C.POLICY.TYPE.1, C.HANDLER.CONCEPT.1, C.POLICY.NOEXCEPT.1, C.CONV.TARGETS.1, C.BOUNDED.BOUNDTYPES.1 |
| detail/unsigned_integer_basis.hpp | C.UINT.*; C.CONV.UINT.1; C.API.MIXWIDTH.1, .UNARYMINUS.1, .BOOL.1 |
| device_error_reporting.hpp | C.API.DEVICE.1 |
| floats.hpp | C.FLOAT.TYPES.1; C.POLICY.ALIAS.1 |
| fmt_format.hpp | C.FMT.FMT.1, C.FMT.ERR.1 |
| format.hpp | C.FMT.STD.1, .STD.2, .ERR.1 |
| functional.hpp | C.UTIL.HASH.1 |
| integer_utilities.hpp | C.UTIL.ISQRT.1, .RTZ.1, .ILOG.1, .IPOW.1, .ABSDIFF.1, .DIVCEIL.1 |
| iostream.hpp | C.IO.* |
| limits.hpp | C.LIMITS.* |
| literals.hpp | C.CONV.LIT.* |
| numeric.hpp | C.NUM.* |
| overflow_policy.hpp | C.POLICY.ENUM.1; C.HANDLER.KIND.1 |
| random.hpp | C.UTIL.RANDOM.1 |
| signed_integers.hpp | C.SINT.TYPES.1; C.POLICY.ALIAS.1 |
| simd.hpp | C.SIMD.* |
| unsigned_integers.hpp | C.UINT.TYPES.1; C.POLICY.ALIAS.1 |

### Why3 models (3)

| Source | Clauses |
|---|---|
| test/theorems/unsigned_integers.why | C.UINT.ADD.1, .SUB.1, .MUL.1, .DIV.1 (detection predicates `result < lhs`, `result > lhs`, `a > max / b`) |
| test/theorems/signed_integers.why | C.SINT.ADDSUB.1, .MUL.1, .DIV.1, .NEG.1, .INCDEC.1 |
| test/theorems/floats.why | C.FLOAT.CLASSIFY.1, .CLASSIFY.2, .VALUE.1, .SOUND.1, .CMP.1 |
