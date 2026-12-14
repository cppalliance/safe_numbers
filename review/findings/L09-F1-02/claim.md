---
id: L09-F1-02
lane: L09
framing: F1
title: div_ceil with a zero divisor on a handler type returns the value on_error returned plus 1 (div_ceil(10, 0) is 11 with the documented wrapping handler), after two on_error calls, and a third call with error_kind::overflow when that value is MAX
contract: SPEC-GAP
class: soundness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L05-F2-05, L09-F1-03
---
## Expected (per contract)

No clause states the result of `div_ceil(a, 0)` on a handler type. The closest ones:

- C.UTIL.DIVCEIL.1 (ANSWERED(Q-11)) (a): "`b == 0` [...] must reach the caller as an error through the
  type's policy: an exception for the default types. The page's 'Must not be zero' does not make
  `b == 0` a precondition with unspecified behavior". C.UTIL.ABSDIFF.1 (a), from the same answer, spells
  the policy forms out: "the policy's response for `sat_*`, `strict_*` and handler types".
- C.HANDLER.RESULT.1 (doc/modules/ROOT/pages/policies.adoc:139, :167): "When an operation fails,
  `on_error` is called and the value it returns becomes the result of the operation." The page:
  "Whatever `on_error` returns becomes the result of the operation."
- C.HANDLER.KIND.1: "The `error_kind` argument is `overflow`, `underflow` or `divide_by_zero` for
  integers"; a zero divisor is reported as `divide_by_zero` (C.UINT.TABLE.1).
- C.HANDLER.FALLBACK.1 (b): for a division by zero the value handed to `on_error` is the dividend, "so
  that returning it unchanged gives wrapping semantics" (policies.adoc:170).
- doc/modules/ROOT/pages/compile_time_checks.adoc:48-50 describes the zero divisor of `div_ceil` and
  `next_multiple_of` as one error of the call: "n/a (these are always error-on-zero)".

Read together: for a handler type the response to the zero divisor of `div_ceil(a, 0)` is a call of
`on_error` with `error_kind::divide_by_zero`, and the call returns a value that `on_error` returned.
The only failure in the call is the zero divisor, so `on_error` sees no other `error_kind`.

## Observed

Same result in all ten configs. `H` is a handler whose `on_error` returns the fallback it is given
(the `wrapping_handler` of policies.adoc:146-155, here `sn::recording_handler`, which also records
the calls); `S` is a handler whose `on_error` returns 42 for every call.

| Call | `on_error` calls (kind, fallback, message) | Values `on_error` returned | Result |
|---|---|---|---|
| `basic_u32<H>{10} / basic_u32<H>{0}` (control) | 1: (divide_by_zero, 10) | 10 | 10 |
| `div_ceil(basic_u32<H>{10}, {3})` (control) | 0 | | 4 |
| `div_ceil(basic_u32<H>{10}, {0})` | 2: (divide_by_zero, 10, "Unsigned u32 division by zero"), (divide_by_zero, 10, "Unsigned u32 modulo by zero") | 10, 10 | 11 |
| `div_ceil(basic_u32<S>{10}, {0})` | 2 | 42, 42 | 43 |
| `div_ceil(basic_u8<H>{255}, {0})` | 3: (divide_by_zero, 255, "Unsigned u8 division by zero"), (divide_by_zero, 255, "Unsigned u8 modulo by zero"), (overflow, 0, "Overflow detected in u8 addition") | 255, 255, 0 | 0 |
| `next_multiple_of(basic_u32<H>{10}, {0})` | 2: the same two as `div_ceil(10, 0)` | 10, 10 | 0 |

So the result of `div_ceil(a, 0)` is not a value `on_error` returned for the zero divisor: it is
that value plus 1 whenever the second returned value is not zero. When the first returned value is
MAX, the added 1 overflows and `on_error` is called a third time with `error_kind::overflow` and
the message of an addition, for a call whose only fault is the zero divisor.

Same cause: `next_multiple_of(basic_u32<H>{10}, {0})` makes the same two calls and returns 0
(`(10 + 1) * 0`), which is not a value `on_error` returned either (last check of the reproducer).

Code: include/boost/safe_numbers/integer_utilities.hpp:184-185 evaluates `a / b` and `a % b` with the
operators of `T`, each of which reports the zero divisor to the handler on its own, and :193 returns
`d + T{r != 0 ? 1 : 0}` computed from the two values the handler returned. There is no test of
`b == 0` before the two operations.

The claim is about handler types whose `on_error` returns. A handler that throws, and the default
and `sat_` types, end in `std::terminate` on the same input: that is L05-F2-05. With
`BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT` and constant operands the same call is a build error:
that is L09-F1-03 (the reproducer here passes its operands through `sn::opaque`).

## Reproduce
review/findings/L09-F1-02/run.sh
