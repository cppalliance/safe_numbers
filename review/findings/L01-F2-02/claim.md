---
id: L01-F2-02
lane: L01
framing: F2
title: Stream extraction of invalid text into a bounded target whose range excludes 0 throws std::domain_error instead of only setting the fail bit
contract: C.IO.IN.4
class: completeness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L06-F3-01, D-08
---
## Expected (per contract)

C.IO.IN.4 (ANSWERED(Q-07)), item (4): "Bounded targets: a number outside `[Min, Max]` throws
`std::domain_error`. Invalid text sets the fail bit and never throws. In both cases the target
satisfies C.BOUNDED.INVARIANT.1 afterwards."

C.IO.IN.3 (DOC, iostream.adoc:72-73), which applies to every library type: input that is not a
number "sets the stream's fail bit 'as with any standard stream extraction' and does not throw
(unless the stream's exception mask asks for it)".

The contract lists this case under "Observed today": "`bounded_uint<10U, 20U> >> "abc"` throws
`std::domain_error`, which does not [conform]".

## Observed

`operator>>` on a `std::istringstream` with the default exception mask (`goodbit`) throws
`std::domain_error` (as `boost::wrapexcept<std::domain_error>`) for text that is not a number, for
every bounded type whose range does not contain 0. The fail bit is also set. The target keeps its
prior value.

| target (prior value) | text | expected | observed |
|---|---|---|---|
| `bounded_uint<10U, 20U>` (12) | `"abc"`, `"x15"`, `"."` | fail bit, no exception | throws `std::domain_error("bounded_uint value out of range")` |
| `bounded_uint<1000U, 5000U>` (1500) | `"abc"` | fail bit, no exception | throws `std::domain_error` |
| `bounded_uint<100000U, 200000U>` (150000) | `"abc"` | fail bit, no exception | throws `std::domain_error` |
| `bounded_uint<5000000000ULL, 6000000000ULL>` (5500000000) | `"abc"` | fail bit, no exception | throws `std::domain_error` |
| `bounded_int<10, 20>` (12) | `"abc"` | fail bit, no exception | throws `std::domain_error("bounded_int value out of range")` |
| `bounded_int<-20, -10>` (-12) | `"abc"`, `"-x"` | fail bit, no exception | throws `std::domain_error` |
| `bounded_int<1000, 5000>` (1500) | `"abc"` | fail bit, no exception | throws `std::domain_error` |
| `bounded_float<1.0, 2.0>` (1.25) | `"abc"`, `"x1.5"` | fail bit, no exception | throws `std::domain_error("bounded_float value out of range")` |
| `bounded_float<1.0f, 2.0f>` (1.25) | `"abc"` | fail bit, no exception | throws `std::domain_error` |

Controls in the same run (printed, not counted):

- `bounded_uint<10U, 20U> >> "15"`: no exception, fail bit clear, target 15.
- `bounded_uint<10U, 20U> >> "25"`: throws `std::domain_error`. This is the in-contract throw of
  item (4), with the same exception type and message as the invalid-text rows, so a caller cannot
  tell "not a number" from "number outside the bounds".
- `bounded_uint<0U, 20U> >> "abc"`, `bounded_int<-5, 5> >> "abc"`, `bounded_float<-1.0, 2.0> >> "abc"`:
  no exception, fail bit set, target 0. The throw depends only on whether 0 is inside the bounds.

Every text in the reproducer is non-empty and starts with a non-space character. The standard
extractor's sentry therefore succeeds and the extractor writes 0 to the library's temporary when the
parse fails (C++11 `num_get` rule). No indeterminate value is read on this path.

Code: `include/boost/safe_numbers/iostream.hpp:43-44`, `:49-50`, `:55-56`. After `is >> temp;` the
operator executes `v = static_cast<LibType>(temp);` without testing the stream state. For a bounded
`LibType` that cast is the checked constructor, which rejects the 0 that the failed standard
extraction stored.

Relation to L06-F3-01: that finding covers streams on which the sentry fails (empty, exhausted or
already failed), where `temp` is never written and is read uninitialized. Its claim states that it
is distinct from this case. Both come from the same unconditional assignment.

## Reproduce

review/findings/L01-F2-02/run.sh
