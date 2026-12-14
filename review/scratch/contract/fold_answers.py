#!/usr/bin/env python3
"""Fold Matt's answers (Q-01..Q-20) into review/spec/CONTRACT.md.

Reads the pre-answers backup and writes the live file, so the script can be re-run.
Usage: python3 -I fold_answers.py <backup CONTRACT.md> <output CONTRACT.md>
"""
import re
import sys

src_path, out_path = sys.argv[1], sys.argv[2]
text = open(src_path, encoding="ascii").read()


def sub_once(old, new):
    """Replace exactly one occurrence of old."""
    global text
    n = text.count(old)
    if n != 1:
        raise SystemExit("sub_once: expected 1 match, got %d for:\n%s" % (n, old[:200]))
    text = text.replace(old, new)


def replace_block(cid, new_block):
    """Replace the whole clause cid (header through Oracle line) with new_block."""
    global text
    pat = re.compile(r"^### " + re.escape(cid) + r":.*?(?=^### |^---$|^## )", re.S | re.M)
    ms = pat.findall(text)
    if len(ms) != 1:
        raise SystemExit("replace_block: %s matched %d times" % (cid, len(ms)))
    if not new_block.startswith("### " + cid + ":"):
        raise SystemExit("replace_block: header mismatch for " + cid)
    text = pat.sub(lambda m: new_block.rstrip("\n") + "\n\n", text, count=1)


# ---------------------------------------------------------------- section 0

sub_once(
    "Library commit: bf074d6 (branch develop). Extracted in mode `extract`.\n",
    "Library commit: bf074d6 (branch develop). Extracted in mode `extract`.\n"
    "Answers to Q-01 through Q-20 were folded in on 2026-12-11 (mode `answers`). No clause is `OPEN`.\n",
)

sub_once(
    """- `OPEN(Q-nn)`: not settled. See `OPEN_QUESTIONS.md`. Do not file a finding that depends only on an
  `OPEN` clause; file it as `SPEC-GAP` and name the question.
- A `DOC` clause may contain a sentence or parenthesis marked `DERIVED`. That part has `DERIVED`
  standing only: the docs do not state it. Validators must check which part a claim relies on.
""",
    """- `OPEN(Q-nn)`: not settled. See `OPEN_QUESTIONS.md`. Do not file a finding that depends only on an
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
""",
)

sub_once(
    "- `ieee`: PLAN 2.3 independent classifier plus bare operation built with `-ffp-contract=off`.\n",
    "- `ieee`: PLAN 2.3 independent classifier plus the bare operation. Both sides are built with the same\n"
    "  FP contraction setting, `-ffp-contract=off` unless a clause says otherwise (Q-03, C.FLOAT.ENV.1).\n",
)

sub_once(
    "**Evidence precedence.** docs > Why3 models > tests > implementation.\n",
    "**Evidence precedence.** Matt's answers (`ANSWERED`) > docs > Why3 models > tests > implementation.\n",
)

sub_once(
    """- Messages are stated where the docs or an example output show them. Other messages are `DERIVED`
  and a wrong message alone is at most S4.
""",
    """- Messages are stated where the docs or an example output show them. Other messages are `DERIVED`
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
""",
)

# ---------------------------------------------------------------- POLICY

sub_once(
    """           `std::optional<T>` for `checked`; the next wider type for `widen` (add and mul only).
           The call-site policy wins over the type's policy:
           `add<overflow_policy::throw_exception>(sat_a, sat_b)` throws on overflow.
Status: DOC
Source: doc/policies.adoc:458-508, :237
""",
    """           `std::optional<T>` for `checked`; the next wider type for `widen` (`add` and `mul`).
           Answer (Q-14): `shl<overflow_policy::widen>` is meant to be supported as well, and
           `shr<overflow_policy::widen>` must not compile. C.POLICY.WIDEN.2 says what is and what is
           not settled about them.
           The call-site policy wins over the type's policy:
           `add<overflow_policy::throw_exception>(sat_a, sat_b)` throws on overflow.
Status: DOC; ANSWERED(Q-14)
Source: doc/policies.adoc:458-508, :237; OPEN_QUESTIONS.md Q-14
""",
)

sub_once(
    """           `div<P> mod<P>` are `noexcept` exactly when `P` is `checked` or `strict`.
Status: DERIVED
""",
    """           `div<P> mod<P>` are `noexcept` exactly when `P` is `checked` or `strict`.
           This clause makes no statement for `P == widen` on `shl` and `shr`: see C.POLICY.WIDEN.2.
Status: DERIVED
""",
)

replace_block("C.POLICY.CONV.1", """### C.POLICY.CONV.1: conversions and extraction ignore the policy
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
""")

sub_once(
    """           There is no `widening_sub`, `widening_div`, `widening_mod` or widening shift.
Status: DOC
Source: doc/policies.adoc:368-388; signed_integers.adoc:245-255
""",
    """           There is no `widening_sub`, `widening_div` or `widening_mod`, and no named widening shift
           function (policies.adoc:393).
           Answer (Q-14): the generic `shl<overflow_policy::widen>` is meant to be supported
           (C.POLICY.WIDEN.2). The answer does not say that a named `widening_shl` must exist: its
           absence is not a finding.
Status: DOC; ANSWERED(Q-14)
Source: doc/policies.adoc:368-388, :393; signed_integers.adoc:245-255; OPEN_QUESTIONS.md Q-14
""",
)

replace_block("C.POLICY.WIDEN.2", """### C.POLICY.WIDEN.2: widen with the generic functions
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
""")

# ---------------------------------------------------------------- UINT

replace_block("C.UINT.CTOR.2", """### C.UINT.CTOR.2: construction from a builtin that is not the basis type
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
""")

sub_once(
    "| `<<` | see C.UINT.SHL.1 |",
    "| `<<` | the formula of C.UINT.SHL.1 |",
)

sub_once(
    """           `widen` (add and mul only): the exact `R` in the next wider type, never an error.
           Exception types, clamp values, flags and `nullopt` are DOC. Handler kinds and fallbacks are
""",
    """           `widen` (`add` and `mul`): the exact `R` in the next wider type, never an error.
           Answer (Q-01): the `<<` row is entered on the formula of C.UINT.SHL.1, not on
           representability, so its cells also apply to inputs whose exact result fits
           (`u8{1} << u8{7}`).
           Answer (Q-14): for `shl<widen>` and `shr<widen>` see C.POLICY.WIDEN.2.
           Exception types, clamp values, flags and `nullopt` are DOC. Handler kinds and fallbacks are
""",
)

sub_once(
    """Status: DOC
Source: doc/policies.adoc:46-80, :249-456, :527-577; unsigned_integers.adoc:379-385, :456-459, :492-512,
        :541-542; design.adoc:123; cuda.adoc:91; simd.adoc:375;
        messages: inc/detail/unsigned_integer_basis.hpp:229-452
Oracle: cpp_int plus this table
""",
    """Status: DOC; ANSWERED(Q-01, Q-14)
Source: doc/policies.adoc:46-80, :249-456, :527-577; unsigned_integers.adoc:379-385, :456-459, :492-512,
        :541-542; design.adoc:123; cuda.adoc:91; simd.adoc:375;
        messages: inc/detail/unsigned_integer_basis.hpp:229-452; OPEN_QUESTIONS.md Q-01, Q-14
Oracle: cpp_int plus this table; for `<<` the error set is the formula of C.UINT.SHL.1
""",
)

replace_block("C.UINT.SHL.1", """### C.UINT.SHL.1: left shift error condition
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
""")

replace_block("C.UINT.SHL.2", """### C.UINT.SHL.2: left shift responses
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
""")

replace_block("C.UINT.COMPOUND.2", """### C.UINT.COMPOUND.2: state of the left operand when the operation throws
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
""")

# ---------------------------------------------------------------- SINT

replace_block("C.SINT.COMPOUND.1", """### C.SINT.COMPOUND.1: compound assignment
Applies to: `+= -= *= /= %=` on S, all policy forms
Statement: `x op= y` stores what `x op y` returns and has the same error behavior.
           Answer (Q-08): when the operation throws, `x` keeps its prior value (strong guarantee,
           C.UINT.COMPOUND.2).
Status: DOC; ANSWERED(Q-08)
Source: doc/signed_integers.adoc:76-90; policies.adoc:105; OPEN_QUESTIONS.md Q-08
Oracle: differential against the binary operator; read the object after a throw
""")

# ---------------------------------------------------------------- FLOAT

sub_once(
    """           The Why3 classifiers `classify_add`, `classify_sub`, `classify_mul`, `classify_div` use exactly
           this order.
Status: DOC
""",
    """           The Why3 classifiers `classify_add`, `classify_sub`, `classify_mul`, `classify_div` use exactly
           this order.
           Answer (Q-03): this holds in the contract environment of C.FLOAT.ENV.1. On x87 targets a
           signaling operand may be reported as `nan_op` (C.FLOAT.SNAN.1); that is not a finding.
Status: DOC; ANSWERED(Q-03)
""",
)

replace_block("C.FLOAT.VALUE.1", """### C.FLOAT.VALUE.1: delivered value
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
""")

replace_block("C.FLOAT.ZERO.1", """### C.FLOAT.ZERO.1: true-zero test in division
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
""")

replace_block("C.FLOAT.FASTMATH.1", """### C.FLOAT.FASTMATH.1: finite-math and fast-math builds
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
""")

replace_block("C.FLOAT.ENV.1", """### C.FLOAT.ENV.1: floating-point environment and evaluation method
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
""")

# ---------------------------------------------------------------- BOUNDED

sub_once(
    """           `bounded_float` exists only when `BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT` is 1.
Status: DOC
""",
    """           `bounded_float` exists only when `BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT` is 1.
           Answer (Q-15): the bounds of `bounded_uint` and `bounded_int` may be builtin integers or the
           library's safe integer types, and both must work (C.BOUNDED.BOUNDTYPES.1).
Status: DOC; ANSWERED(Q-15)
""",
)

replace_block("C.BOUNDED.BOUNDTYPES.1", """### C.BOUNDED.BOUNDTYPES.1: types usable as bounds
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
""")

replace_block("C.BOUNDED.INVARIANT.1", """### C.BOUNDED.INVARIANT.1: the domain invariant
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
""")

sub_once(
    """           documented for `bounded_int` and `bounded_float` and is DERIVED for `bounded_uint`
           (inc/bounded_integers.hpp:157).
Message: "bounded_uint value out of range", "bounded_int value out of range",
         "bounded_float value out of range", "bounded_float NaN value" (DERIVED)
Status: DOC
""",
    """           documented for `bounded_int` and `bounded_float` and is DERIVED for `bounded_uint`
           (inc/bounded_integers.hpp:157).
           Answer (Q-04): for `bounded_uint` and `bounded_int`, an argument of another builtin type is
           first converted to the underlying type by the language (C.UINT.CTOR.2), and the check
           applies to the converted value: `bounded_uint<0U, 100U>(300)` holds 44 and does not throw.
           That is not a finding.
Message: "bounded_uint value out of range", "bounded_int value out of range",
         "bounded_float value out of range", "bounded_float NaN value" (DERIVED)
Status: DOC; ANSWERED(Q-04)
""",
)

replace_block("C.BOUNDED.CTOR.2", """### C.BOUNDED.CTOR.2: default construction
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
""")

replace_block("C.BOUNDED.ARITH.2", """### C.BOUNDED.ARITH.2: which exception an out-of-domain result throws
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
""")

replace_block("C.BOUNDED.COMPOUND.1", """### C.BOUNDED.COMPOUND.1: compound assignment and increment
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
""")

replace_block("C.BOUNDED.POLICY.1", """### C.BOUNDED.POLICY.1: bounded types and policies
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
""")

# ---------------------------------------------------------------- CONV

replace_block("C.CONV.TARGETS.1", """### C.CONV.TARGETS.1: other builtin targets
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
""")

replace_block("C.CONV.SAFE2SAFE.1", """### C.CONV.SAFE2SAFE.1: direct conversion between safe types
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
""")

replace_block("C.CONV.SIGN.1", """### C.CONV.SIGN.1: conversions across signedness and across families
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
""")

# ---------------------------------------------------------------- CHARCONV

replace_block("C.CHARCONV.FROM.3", """### C.CHARCONV.FROM.3: the output argument on failure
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
""")

replace_block("C.CHARCONV.FROM.4", """### C.CHARCONV.FROM.4: bounded targets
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
""")

sub_once(
    """           Boost.Charconv accepts it, because construction does not validate (C.FLOAT.TYPES.1).
Status: DOC
Source: doc/charconv.adoc:186-235; floats.adoc:86
""",
    """           Boost.Charconv accepts it, because construction does not validate (C.FLOAT.TYPES.1).
           Answer (Q-06): on failure the output argument follows `std::from_chars` (unmodified,
           C.CHARCONV.FROM.3). The delegation stated above covers successful parses. It does not
           carry over Boost.Charconv's documented difference for `result_out_of_range`.
Status: DOC; ANSWERED(Q-06)
Source: doc/charconv.adoc:186-235; floats.adoc:86; OPEN_QUESTIONS.md Q-06
""",
)

# ---------------------------------------------------------------- IO

replace_block("C.IO.IN.2", """### C.IO.IN.2: negative input into an unsigned type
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
""")

replace_block("C.IO.IN.4", """### C.IO.IN.4: out-of-range input and the value after failure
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
""")

# ---------------------------------------------------------------- SIMD

sub_once(
    """           The 64-bit product check must agree with the exact product for every operand pair.
Status: DOC
Source: doc/simd.adoc:217-261
""",
    """           The 64-bit product check must agree with the exact product for every operand pair.
           Answer (Q-01): the `<<` condition is the formula `bit_width(lhs) + rhs >= N` per lane, not
           representability: a lane `u8{1} << u8{7}` is an error lane (simd.adoc:239-241).
Status: DOC; ANSWERED(Q-01)
Source: doc/simd.adoc:217-261; OPEN_QUESTIONS.md Q-01
""",
)

sub_once(
    """           and with `-fexcess-precision=fast` a result just beyond `max` may throw for the scalar type
           but not for the vector lane.
Status: DOC
Source: doc/simd.adoc:299-342
""",
    """           and with `-fexcess-precision=fast` a result just beyond `max` may throw for the scalar type
           but not for the vector lane.
           Answer (Q-03): these two x87 effects are in contract as described and are not findings.
           Otherwise the clause holds in the environment of C.FLOAT.ENV.1.
Status: DOC; ANSWERED(Q-03)
Source: doc/simd.adoc:299-342; OPEN_QUESTIONS.md Q-03
""",
)

# ---------------------------------------------------------------- BIT

sub_once(
    """           `constexpr`. `bit_floor` returns the safe type; the others return `bool` or `int`.
Status: DOC
Source: doc/bit.adoc:13-68, :98-153
""",
    """           `constexpr`. `bit_floor` returns the safe type; the others return `bool` or `int`.
           Answer (Q-12): for `bit_floor` of a `bounded_uint` whose result is below `Min`, C.BIT.CEIL.1
           governs: the result must be reported to the caller, and the `noexcept` is not a promise
           there.
Status: DOC; ANSWERED(Q-12)
Source: doc/bit.adoc:13-68, :98-153; OPEN_QUESTIONS.md Q-12
""",
)

replace_block("C.BIT.CEIL.1", """### C.BIT.CEIL.1: bit_ceil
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
""")

# ---------------------------------------------------------------- UTIL

replace_block("C.UTIL.ABSDIFF.1", """### C.UTIL.ABSDIFF.1: abs_diff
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
""")

replace_block("C.UTIL.DIVCEIL.1", """### C.UTIL.DIVCEIL.1: div_ceil and next_multiple_of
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
""")

# ---------------------------------------------------------------- NUM

replace_block("C.NUM.GCD.1", """### C.NUM.GCD.1: gcd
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
""")

replace_block("C.NUM.LCM.1", """### C.NUM.LCM.1: lcm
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
""")

# ---------------------------------------------------------------- CMATH

replace_block("C.CMATH.VALUE.2", """### C.CMATH.VALUE.2: fidelity of the returned value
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
""")

replace_block("C.CMATH.TYPES.2", """### C.CMATH.TYPES.2: policy forms of the float types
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
""")

replace_block("C.CMATH.INT.2", """### C.CMATH.INT.2: finite input out of range, and the result width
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
""")

replace_block("C.CMATH.CONSTEXPR.1", """### C.CMATH.CONSTEXPR.1: constant evaluation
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
""")

# ---------------------------------------------------------------- LIMITS

sub_once(
    """           quiet_NaN signaling_NaN denorm_min` return `T{0}`. `is_specialized` is true.
Status: DOC
Source: doc/limits.adoc:13-14, :46-100, :143-206
""",
    """           quiet_NaN signaling_NaN denorm_min` return `T{0}`. `is_specialized` is true.
           Answer (Q-16): where the page's tables disagree with delegation, delegation is the
           contract (C.LIMITS.INT.2).
Status: DOC; ANSWERED(Q-16)
Source: doc/limits.adoc:13-14, :46-100, :143-206; OPEN_QUESTIONS.md Q-16
""",
)

replace_block("C.LIMITS.INT.2", """### C.LIMITS.INT.2: values the tables state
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
""")

# ---------------------------------------------------------------- API

replace_block("C.API.MECH.1", """### C.API.MECH.1: how rejections are implemented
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
""")

replace_block("C.API.IMPLICIT.1", """### C.API.IMPLICIT.1: no implicit conversions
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
""")

sub_once(
    """           have the size and alignment of the basis type (DERIVED:
           test/compile_integer_type_properties.cpp).
Status: DOC
""",
    """           have the size and alignment of the basis type (DERIVED:
           test/compile_integer_type_properties.cpp).
           Answer (Q-17): the two examples of signed_integers.adoc that convert directly between
           safe types are valid usage and must compile: `static_cast<i32>(a) + b` with `a` an `i16`
           (:175-179), and `static_cast<i32>(static_cast<u32>(s) & u32{0xFF})` with `s` an `i32`
           (:160-165). Observed today (lead, see D-03): the conversions they need are rejected
           (C.CONV.SAFE2SAFE.1).
Status: DOC; ANSWERED(Q-17)
""",
)

# ---------------------------------------------------------------- CA

sub_once(
    """           (c) shifts past the type width on U (`<<`, `>>`): policies `throw_exception`, `strict`;
""",
    """           (c) shifts past the type width on U (`<<`, `>>`): policies `throw_exception`, `strict`.
               Answer (Q-01): for `<<` this is the formula of C.UINT.SHL.1, the same set that fails
               at runtime, so a constant `u8{1} << u8{7}` is diagnosed like any other input of that
               set and that is not a false positive;
""",
)

sub_once(
    """Status: DOC
Source: doc/compile_time_checks.adoc:23-73, :89-92; test/compile_fail_ca_*.cpp
""",
    """Status: DOC; ANSWERED(Q-01)
Source: doc/compile_time_checks.adoc:23-73, :89-92; test/compile_fail_ca_*.cpp; OPEN_QUESTIONS.md Q-01
""",
)

# ---------------------------------------------------------------- source lines of partly answered clauses

sub_once(
    """Source: doc/verification.adoc:75-86, :88-93, :99-102, :106-114; test/theorems/floats.why:123-167, :179-200
Oracle: ieee (independent classifier; signaling NaN detected at the bit level)
""",
    """Source: doc/verification.adoc:75-86, :88-93, :99-102, :106-114; test/theorems/floats.why:123-167, :179-200;
        OPEN_QUESTIONS.md Q-03
Oracle: ieee (independent classifier; signaling NaN detected at the bit level)
""",
)

sub_once(
    """        test/compile_fail_bounded_bool_bounds.cpp
Oracle: `std::is_same_v` on `basis_type`; TU fails to compile for bad bounds
""",
    """        test/compile_fail_bounded_bool_bounds.cpp; OPEN_QUESTIONS.md Q-15
Oracle: `std::is_same_v` on `basis_type`; TU fails to compile for bad bounds
""",
)

sub_once(
    """        empirical_evaluation.adoc:94-102
Oracle: raw range check
""",
    """        empirical_evaluation.adoc:94-102; OPEN_QUESTIONS.md Q-04
Oracle: raw range check
""",
)

sub_once(
    """        review/scratch/contract/ex/results.txt, ex/extra.cpp
Oracle: TU compiles and prints the documented output
""",
    """        review/scratch/contract/ex/results.txt, ex/extra.cpp; signed_integers.adoc:160-165, :175-179;
        OPEN_QUESTIONS.md Q-17
Oracle: TU compiles and prints the documented output
""",
)

sub_once(
    """Statement: The wrappers accept `f32` and `f64` and are not provided for `bounded_float` (compile error).
""",
    """Statement: The wrappers accept `f32` and `f64` and are not provided for `bounded_float` (compile error).
           For the `sat_*` and handler forms of the float types see C.CMATH.TYPES.2.
""",
)

# ---------------------------------------------------------------- checks and output

try:
    text.encode("ascii")
except UnicodeEncodeError as e:
    raise SystemExit("non-ASCII output: %s" % e)

open(out_path, "w", encoding="ascii").write(text)
print("written", out_path, len(text.splitlines()), "lines")
