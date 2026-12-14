---
id: L01-F2-04
lane: L01
framing: F2
title: Floating-point to_chars without a precision reports value_too_large for a buffer that holds the output (f64 1.0 needs 17 bytes to print "1")
contract: C.CHARCONV.FLOAT.1
class: completeness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: charconv
related: L01-F2-03
---
## Expected (per contract)

C.CHARCONV.FLOAT.1 (DOC; ANSWERED(Q-06)), for `to_chars` of `f32`, `f64`, `bounded_float`: "The
result structs are as for integers."

C.CHARCONV.TO.1 (DOC): "On success `ptr` is one past the last character written and
`ec == std::errc{}`. When the buffer is too small `ec == std::errc::value_too_large` and
`ptr == last`."

doc/modules/ROOT/pages/charconv.adoc:92 (referenced for the float overloads at :233): `ec` is
"`std::errc{}` on success, `std::errc::value_too_large` if buffer is too small".

A buffer of exactly the number of characters that `to_chars` writes for the value is not too
small, so the call must succeed. `std::to_chars` does (checked with libstdc++ 16 for every row
below).

## Observed

For the overloads without a precision argument, `to_chars` returns `value_too_large` whenever the
buffer is below a fixed size that depends on the type and format and not on the text:

| value, format | output (length) | exact-fit buffer | smallest buffer accepted |
|---|---|---|---|
| `f64{1.0}`, default (`general`) | `1` (1) | `value_too_large` | 17 |
| `f64{1.5}`, `general` | `1.5` (3) | `value_too_large` | 17 |
| `f64{123456.0}`, `general` | `123456` (6) | `value_too_large` | 17 |
| `f64{0.0}`, `fixed` | `0` (1) | `value_too_large` | 17 |
| `f64{1.5}`, `fixed` | `1.5` (3) | `value_too_large` | 17 |
| `f64{1.0}`, `scientific` | `1e+00` (5) | `value_too_large` | 12 |
| `f64{1e22}`, `scientific` | `1e+22` (5) | `value_too_large` | 14 |
| `f64{1.0}`, `hex` | `1p+0` (4) | `value_too_large` | 21 |
| `f64{1.5}`, `hex` | `1.8p+0` (6) | `value_too_large` | 21 |
| `f32{1.0f}`, default (`general`) | `1` (1) | `value_too_large` | 9 |
| `f32{1.5f}`, `fixed` | `1.5` (3) | `value_too_large` | 9 |
| `f32{1.0f}`, `scientific` | `1e+00` (5) | `value_too_large` | 12 |
| `f32{1.0f}`, `hex` | `1p+0` (4) | `value_too_large` | 13 |
| `bounded_float<0.0, 10.0>{1.5}`, default | `1.5` (3) | `value_too_large` | 17 |

As user code: `char buffer[16]; to_chars(buffer, buffer + 16, f64{1.0})` returns `value_too_large`.

Controls in the same run, all accepted with an exact-fit buffer: `u64` max in base 10 (20 bytes),
`i8{-128}` in base 2 (9 bytes), `f64{3.14}` with `fixed` and with `scientific` at precision 2 (4 and 8
bytes), `f64` max in `general` (23 bytes).

Scope from a sweep of about 6000 values per type, each tried with a buffer of exactly its output
length: about 18500 rejections for `f64` and 14500 for `f32`, in all four formats, only for the
overloads without a precision. With a precision argument no exact-fit buffer was rejected. No
integer type is affected (bases 2 to 36).

Code: the wrapper (`include/boost/safe_numbers/charconv.hpp:54-60`) forwards the buffer unchanged.
In Boost.Charconv (commit aa2bcaf):

- `src/to_chars_float_impl.hpp:550-555` (`to_chars_fixed_impl`, used for `fixed` and for `general`
  when the value is in the range printed in fixed notation, `:689-694`) and `:252-263`
  (`to_chars_hex`) return `value_too_large` when
  `last - first` is below `get_real_precision<Real>()`, which is `max_digits10` (17 or 9) when no
  precision is given (`include/boost/charconv/detail/buffer_sizing.hpp:22-35`); `to_chars_hex` then
  also requires `total_buffer_length(...)` (`:437-441`).
- `src/to_chars.cpp:273-277`, `:334-338` (Dragonbox, `scientific` and large or small `general`):
  the test uses `total_buffer_length(9 or 17, exponent, false)`, that is the length of a
  significand with 9 or 17 digits, whatever the number of digits the value has.

The same size tests are too low in other cases, which is finding L01-F2-03 (bytes written past
`last`).

## Reproduce

review/findings/L01-F2-04/run.sh
