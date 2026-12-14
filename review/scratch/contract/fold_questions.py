#!/usr/bin/env python3
"""Append "Folded into:" to OPEN_QUESTIONS.md and "After answers" to DISCREPANCIES.md.

Reads the pre-answers backups and writes the live files, so the script can be re-run.
Usage: python3 -I fold_questions.py <backup dir> <spec dir>
"""
import re
import sys

bak, spec = sys.argv[1], sys.argv[2]

# ---------------------------------------------------------------- OPEN_QUESTIONS.md

folded = {
    "Q-01": ["Folded into: C.UINT.SHL.1, C.UINT.SHL.2, C.UINT.TABLE.1, C.SIMD.UNSIGNED.1, C.CA.DIAG.1"],
    "Q-02": [
        "Folded into: C.FLOAT.FASTMATH.1",
        "Reading: option (a). C.FLOAT.FASTMATH.1 is the hub clause; CONTRACT section 0 applies it to every",
        "C.FLOAT.*, C.CMATH.* and C.SIMD.FLOAT.* clause. The silence of the docs stays as lead D-19.",
    ],
    "Q-03": [
        "Folded into: C.FLOAT.ENV.1, C.FLOAT.VALUE.1, C.FLOAT.CLASSIFY.1, C.FLOAT.ZERO.1, C.SIMD.FLOAT.1",
        "Reading: option (b) with the rule of its proposed default: a value difference that the bare",
        "operation built with the same flags shows as well is not a finding; a classification that",
        "disagrees with the delivered value is. A changed rounding mode and FTZ are out of contract.",
    ],
    "Q-04": ["Folded into: C.UINT.CTOR.2, C.BOUNDED.CTOR.1"],
    "Q-05": [
        "Folded into: C.CONV.TARGETS.1, C.CONV.SIGN.1, C.API.IMPLICIT.1",
        "Reading: option (a). The added sentence is read as: no contextual conversion to `bool` either, so",
        "`if (x)`, `while (x)`, `!x`, `x && y`, `x || y` and `x ? a : b` must not compile.",
    ],
    "Q-06": [
        "Folded into: C.CHARCONV.FROM.3, C.CHARCONV.FROM.4, C.CHARCONV.FLOAT.1, C.BOUNDED.INVARIANT.1",
        "Reading: option (a). `value` is unmodified on any failure, `ptr` is as in `std::from_chars`, and the",
        "function never throws. For a bounded target `[Min, Max]` is the representable range, so a number",
        "outside it gives `std::errc::result_out_of_range`.",
        "Residual (does not block the hunt): the rule is applied to float `result_out_of_range` too, where",
        "Boost.Charconv documents a deliberate difference from the standard (it stores +/-0 or +/-HUGE_VAL).",
        "Say so if the Boost.Charconv behavior is wanted there.",
    ],
    "Q-07": [
        "Folded into: C.IO.IN.4, C.IO.IN.2, C.POLICY.CONV.1, C.BOUNDED.INVARIANT.1",
        "Reading: option (a). Item (1) accepts either the fail bit or `std::domain_error`. Item (3) is read as",
        "permitted, not required. A bounded target stays inside its domain after any failure.",
    ],
    "Q-08": ["Folded into: C.UINT.COMPOUND.2, C.SINT.COMPOUND.1, C.BOUNDED.COMPOUND.1"],
    "Q-09": [
        "Folded into: C.API.MECH.1",
        "Reading: option (a). C.API.MECH.1 is the hub clause; CONTRACT section 0 applies it to every clause",
        "whose oracle is \"TU fails to compile\".",
    ],
    "Q-10": ["Folded into: C.BOUNDED.ARITH.2, C.BOUNDED.COMPOUND.1"],
    "Q-11": [
        "Folded into: C.UTIL.ABSDIFF.1, C.UTIL.DIVCEIL.1",
        "Reading: option (a). In addition the `noexcept` of `abs_diff`, `div_ceil` and `next_multiple_of` is",
        "treated as a defect to be removed, not as a promise.",
        "Residual (does not block the hunt): the answer does not fix the exception type; the clauses derive",
        "it from the failing inner operation and mark it DERIVED. `next_multiple_of` with a negative `b` is",
        "left unsettled because the page's two definitions disagree there.",
    ],
    "Q-12": [
        "Folded into: C.BIT.CEIL.1, C.BIT.STD.1, C.NUM.GCD.1, C.NUM.LCM.1, C.CMATH.INT.2",
        "Residual (does not block the hunt): the answer fixes \"no silent wrong value, no undefined behavior,",
        "no termination\". It does not say how `gcd`, `lcm` and the `lround` family report the error",
        "(exception type, policy forms, the documented `noexcept`), nor the exception type for a bounded",
        "`bit_ceil` or `bit_floor` result outside the domain.",
    ],
    "Q-13": ["Folded into: C.CMATH.VALUE.2, C.CMATH.CONSTEXPR.1"],
    "Q-14": [
        "Folded into: C.POLICY.WIDEN.2, C.POLICY.WIDEN.1, C.POLICY.EQUIV.2, C.UINT.TABLE.1",
        "Reading: neither option as written. `shr<overflow_policy::widen>` must be a compile error.",
        "`shl<overflow_policy::widen>` must compile, must not have undefined behavior and must not return a",
        "wrong value silently.",
        "Residual (does not block the hunt): the result type of `shl<widen>`, its error condition and its",
        "response when `lhs * 2^rhs` does not fit the wider type, whether the Q-01 formula applies to it, its",
        "`noexcept`, the 128-bit types, and whether a named `widening_shl` is wanted.",
    ],
    "Q-15": [
        "Folded into: C.BOUNDED.BOUNDTYPES.1, C.BOUNDED.TYPE.1",
        "Reading: both kinds of bounds are valid: builtin integers (they work today) and the library's safe",
        "types (rejected today, so an API finding). Floating bounds for `bounded_int` are not addressed by the",
        "answer; bounded_int.adoc:14 (\"any signed integer type\") stands, so accepting them stays a lead.",
        "Residual (does not block the hunt): policy forms as bounds, a safe bound mixed with a builtin",
        "bound, character types as bounds.",
    ],
    "Q-16": ["Folded into: C.LIMITS.INT.2, C.LIMITS.INT.1"],
    "Q-17": [
        "Folded into: C.CONV.SAFE2SAFE.1, C.CONV.SIGN.1, C.API.VALID.1, C.POLICY.CONV.1",
        "Reading: option (b): widening and checked narrowing between safe integer types of one signedness",
        "must compile. Added rule: `static_cast` from signed to unsigned and from unsigned to signed between",
        "safe integer types must compile and check that the value is representable.",
        "Residual (does not block the hunt): \"throw (or follow the policy)\" admits two responses for",
        "`sat_*`, `strict_*` and handler types, so the clause requires a throw only for the default types and",
        "names no exception type. The answer is not extended to `f32` with `f64`, to conversions between",
        "policy forms, or to a safe type converting to a builtin type of the other signedness.",
    ],
    "Q-18": ["Folded into: C.BOUNDED.CTOR.2"],
    "Q-19": [
        "Folded into: C.BOUNDED.POLICY.1",
        "Reading: option (b), including its \"out of scope for bug hunting either way\". The missing policy",
        "options are recorded once as a feature gap, and the other C.BOUNDED.* clauses keep describing the",
        "throwing behavior that exists.",
        "Residual (does not block the hunt): what each policy means for a bounded type.",
    ],
    "Q-20": ["Folded into: C.CMATH.TYPES.2"],
}

q = open(bak + "/OPEN_QUESTIONS.md", encoding="ascii").read()

old_head = """Answer inline on the `Answer:` line of each entry, then run `/sn-review answers`.
Hunting does not start until that has happened (PLAN 6.1).
"""
if q.count(old_head) != 1:
    raise SystemExit("questions header not found")
q = q.replace(old_head, old_head + """
Status after `/sn-review answers` (2026-12-11): all 20 questions are answered and folded into
`CONTRACT.md`. Each entry ends with `Folded into:` and the clause ids that carry `ANSWERED(Q-nn)`.
`Reading:` says how an answer that is not a bare option letter was read. `Residual:` lists points the
answer left open; the clauses mark them "Not settled" and none of them blocks the hunt.
""")

parts = re.split(r"(?m)^(?=## Q-\d\d: )", q)
out = [parts[0]]
seen = []
for part in parts[1:]:
    qid = part[3:7]
    if qid not in folded:
        raise SystemExit("no folded entry for " + qid)
    m = re.search(r"(?m)^Answer:[ \t]*\n", part)
    if not m:
        raise SystemExit("no Answer line in " + qid)
    answer = part[m.end():].strip()
    if not answer:
        raise SystemExit("unanswered question " + qid)
    seen.append(qid)
    out.append(part.rstrip("\n") + "\n\n" + "\n".join(folded[qid]) + "\n\n")
if sorted(seen) != sorted(folded):
    raise SystemExit("question set mismatch")
q = "".join(out).rstrip("\n") + "\n"
q.encode("ascii")
open(spec + "/OPEN_QUESTIONS.md", "w", encoding="ascii").write(q)
print("questions folded:", len(seen))

# ---------------------------------------------------------------- DISCREPANCIES.md

after = {
    "D-01": "After answers (Q-01): resolved, not a finding. The formula is the contract (C.UINT.SHL.1). What remains is any operator, named function, constant evaluation path, SIMD lane or compile-time check that deviates from the formula.",
    "D-02": "After answers (Q-09): the trait result is not a finding (C.API.MECH.1). The `= delete` of the synopsis against the `static_assert` of the code is at most a `doc` item.",
    "D-03": "After answers (Q-17): the lead stands and is now in contract. Direct `static_cast` between safe integer types is part of the API (C.CONV.SAFE2SAFE.1), so the doc examples are right and the missing conversions are the defect.",
    "D-04": "After answers (Q-05): the lead stands and is now in contract. These targets are not part of the API: that they compile is an API hole (S3), undefined behavior inside them is S1, and `if (u8)` must not compile (C.CONV.TARGETS.1, C.API.IMPLICIT.1).",
    "D-05": "After answers (Q-04): not a finding. The truncation is the caller's builtin conversion (C.UINT.CTOR.2); record it once as a design note.",
    "D-06": "After answers (Q-16): the code is right and the tables are doc errors (C.LIMITS.INT.2, at most S4).",
    "D-07": "After answers (Q-06): the lead stands and is now in contract. `from_chars` must match `std::from_chars`: `value` unmodified on failure and no exception, bounded targets included (C.CHARCONV.FROM.3, C.CHARCONV.FROM.4).",
    "D-08": "After answers (Q-07): the lead stands and is now in contract. The silent 8-bit narrowing and the missed minus after whitespace are S1 candidates, and a bounded target must not throw on invalid text (C.IO.IN.4, C.IO.IN.2).",
    "D-10": "After answers (Q-18): doc error only. There is deliberately no default constructor (C.BOUNDED.CTOR.2).",
    "D-11": "After answers (Q-15): the lead stands and is now in contract. Safe types must work as bounds, and their rejection is an API finding (C.BOUNDED.BOUNDTYPES.1).",
    "D-12": "After answers (Q-15): the answer does not address floating bounds. bounded_int.adoc:14 limits the bounds to signed integer types, so the lead stands under C.BOUNDED.BOUNDTYPES.1.",
    "D-13": "After answers (Q-10): the code, bounded_int.adoc and the tests are right. The bounded_uint.adoc entries are doc errors (C.BOUNDED.ARITH.2, at most S4).",
    "D-14": "After answers (Q-14): the lead stands and is now in contract. `shr<widen>` must be a compile error. `shl<widen>` is meant to be supported, so reaching the unreachable marker is undefined behavior in supported code, and the doc sentence is wrong for `shl` (C.POLICY.WIDEN.2).",
    "D-15": "After answers (Q-11): the lead stands and is now in contract. Termination is a finding (S2) and the `noexcept` is to be removed (C.UTIL.ABSDIFF.1, C.UTIL.DIVCEIL.1).",
    "D-16": "After answers (Q-11): the lead stands and is now in contract. The signed forms must compile (C.UTIL.DIVCEIL.1).",
    "D-18": "After answers (Q-03): the DAZ true-zero claim is in contract, so the lead stands (C.FLOAT.ZERO.1, C.FLOAT.ENV.1).",
    "D-19": "After answers (Q-02): out of contract. No finding about values or missed errors may rely on such a build (C.FLOAT.FASTMATH.1). What remains is the silence of the docs, a `doc` item.",
    "D-20": "After answers (Q-13): not an API finding. `constexpr` is promised only where the standard function is usable in constant expressions, so cmath.adoc:73 is at most a `doc` item. A different error outcome between constant evaluation and runtime stays a finding (C.CMATH.CONSTEXPR.1, C.CMATH.VALUE.2).",
    "D-21": "After answers (Q-20): the observed behavior is the contract (C.CMATH.TYPES.2). What remains is the doc gap.",
    "D-22": "After answers (Q-12): the lead stands and is now in contract. A silent wrong value is S1 (C.CMATH.INT.2).",
    "D-23": "After answers (Q-12): the lead stands and is now in contract. A silent wrong value or undefined behavior is S1 (C.NUM.GCD.1, C.NUM.LCM.1).",
    "D-24": "After answers (Q-12): the lead stands and is now in contract. An out-of-domain result must be reported, not stored and not terminated (C.BIT.CEIL.1).",
    "D-25": "After answers (Q-09): not a finding (C.API.MECH.1).",
}

d = open(bak + "/DISCREPANCIES.md", encoding="ascii").read()

old_note = "Where a discrepancy depends on an open question, the question is named. Lanes are from PLAN 7.\n"
if d.count(old_note) != 1:
    raise SystemExit("discrepancies header not found")
d = d.replace(old_note, old_note + """
Status after `/sn-review answers` (2026-12-11): every question is answered. An entry that named a
question now ends with an `After answers` line, which says whether the lead still stands under the
answered contract, is a doc error only, or is not a finding. That line outranks the rest of the
entry. It is not a verdict: nothing here has a reproducer.
""")

parts = re.split(r"(?m)^(?=## D-\d\d: )", d)
out = [parts[0]]
used = []
for part in parts[1:]:
    did = part[3:7]
    body = part.rstrip("\n")
    if did in after:
        body += "\n" + after[did]
        used.append(did)
    out.append(body + "\n\n")
if sorted(used) != sorted(after):
    raise SystemExit("discrepancy set mismatch: %s" % (set(after) - set(used)))
d = "".join(out).rstrip("\n") + "\n"
d.encode("ascii")
open(spec + "/DISCREPANCIES.md", "w", encoding="ascii").write(d)
print("discrepancies annotated:", len(used), "of", len(parts) - 1)
