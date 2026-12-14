---
id: L01-F2-01
lane: L01
framing: F2
title: from_chars into a bounded target throws std::domain_error instead of returning result_out_of_range or invalid_argument
contract: C.CHARCONV.FROM.4
class: completeness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: HX-02, L01-F1-06, D-07
---
## Expected (per contract)

C.CHARCONV.FROM.4 (ANSWERED(Q-06)): "`from_chars` matches `std::from_chars` for bounded targets too,
with `[Min, Max]` as the range representable by the type of `value`."

- "(b) Invalid text: `ec == std::errc::invalid_argument`, `value` unmodified, no exception."
- "(c) Text that parses to a number outside `[Min, Max]`, whether or not it fits the underlying
  type: `ec == std::errc::result_out_of_range`, `value` unmodified, no exception."
- "`from_chars` throws for no input".
- "Not settled: the error code for "nan" text into a `bounded_float`. It must not be stored and
  must not throw".

C.CHARCONV.FROM.3 (b): "Failure is reported through the return value only. `from_chars` does not
throw."

## Observed

`boost::charconv::from_chars` lets a `std::domain_error` (as `boost::wrapexcept<std::domain_error>`)
escape for every text of case (c) and, when 0 is outside the bounds, for every text of case (b).
No `from_chars_result` is returned. The target keeps its prior value in every throwing row.

| target (prior value) | text | expected | observed |
|---|---|---|---|
| `bounded_uint<0U, 20U>` (12) | `"25"`, `"255"` | `result_out_of_range` | throws `std::domain_error("bounded_uint value out of range")` |
| `bounded_int<-5, 5>` (3) | `"6"`, `"-6"` | `result_out_of_range` | throws `std::domain_error("bounded_int value out of range")` |
| `bounded_float<-1.0, 2.0>` (1.25) | `"2.5"`, `"-1.5"` | `result_out_of_range` | throws `std::domain_error("bounded_float value out of range")` |
| `bounded_uint<10U, 20U>` (12) | `"25"`, `"5"`, `"300"` | `result_out_of_range` | throws `std::domain_error` |
| `bounded_uint<1000U, 5000U>` (1500) | `"5001"`; `"3e7"` in base 16 | `result_out_of_range` | throws `std::domain_error` |
| `bounded_float<1.0, 2.0>` (1.25) | `"2.5"`, `"0.5"`, `"1e400"`; `"2.5"` with `chars_format::fixed` | `result_out_of_range` | throws `std::domain_error` |
| `bounded_float<1.0f, 2.0f>` (1.25) | `"2.5"` | `result_out_of_range` | throws `std::domain_error` |
| `bounded_uint<10U, 20U>` (12) | `"abc"`, `""` | `invalid_argument` | throws `std::domain_error("bounded_uint value out of range")` |
| `bounded_int<10, 20>` (12) | `"abc"` | `invalid_argument` | throws `std::domain_error("bounded_int value out of range")` |
| `bounded_float<1.0, 2.0>` (1.25), `bounded_float<1.0f, 2.0f>` (1.25) | `"abc"` | `invalid_argument` | throws `std::domain_error("bounded_float value out of range")` |
| `bounded_float<1.0, 2.0>`, `bounded_float<-1.0, 2.0>` (1.25) | `"nan"` | no exception | throws `std::domain_error("bounded_float NaN value")` |
| `bounded_float<1.0, 2.0>` (1.25) | `"inf"` | no exception | throws `std::domain_error("bounded_float value out of range")` |

Controls in the same run: `"20"` into `bounded_uint<0U, 20U>`, `"10"` into `bounded_uint<10U, 20U>`,
`"-5"` into `bounded_int<-5, 5>` and `"1.5"` into `bounded_float<1.0, 2.0>` succeed with `ec` ok.

The reproducer counts a row as a violation when an exception leaves `from_chars`, or when no
exception is thrown and `ec` is not the expected code. For the `"nan"` and `"inf"` rows only the
exception counts. It does not count the value of the target after a reported failure.

Code: `include/boost/safe_numbers/charconv.hpp:28` (integer overload) and `:49` (floating-point
overload) execute `value = T{result};` after the underlying parse. `T{result}` is the checked
constructor of the bounded type (`bounded_integers.hpp:133-157`, `:723-747`,
`bounded_floats.hpp:57-96`), which throws for a value outside `[Min, Max]` and for a NaN. There is
no range test against `[Min, Max]` that produces `result_out_of_range`.

Relation to HX-02 and L01-F1-06: those report that a failed parse overwrites a non-bounded target
with 0. The rows with `bounded_uint<0U, 20U>`, `bounded_int<-5, 5>` and `bounded_float<-1.0, 2.0>`
above do not depend on that: the underlying parse succeeds (25 fits `std::uint8_t`), so assigning
only on success would still throw. The rows with invalid text come from the same unconditional
assignment as HX-02: the 0 of the failed parse is outside `[10, 20]`.

Same defect in constant evaluation (GCC 16 and Apple Clang 21, checked with
`SN_IS_CONSTANT`): `from_chars` of `"15"` into `bounded_uint<0U, 20U>` and of `"300"` into `u8` are
constant expressions, the second with `ec == result_out_of_range`; `from_chars` of `"25"` into
`bounded_uint<0U, 20U>` and of `"abc"` into `bounded_uint<10U, 20U>` are not constant expressions.
The reproducer does not test this.

## Reproduce

review/findings/L01-F2-01/run.sh
