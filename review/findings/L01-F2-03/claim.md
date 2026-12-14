---
id: L01-F2-03
lane: L01
framing: F3
title: Floating-point to_chars writes up to 4 bytes past last and returns success with ptr > last when the buffer is slightly too small (hex zero; shortest scientific and general output)
contract: C.CHARCONV.FLOAT.1
class: ub
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: charconv
related: L01-F2-04
---
## Expected (per contract)

C.CHARCONV.FLOAT.1 (DOC; ANSWERED(Q-06)), for `to_chars` of `f32`, `f64`, `bounded_float`: "The
result structs are as for integers."

C.CHARCONV.TO.1 (DOC), which defines those results: "When the buffer is too small
`ec == std::errc::value_too_large` and `ptr == last`. Nothing is written outside `[first, last)`."

doc/modules/ROOT/pages/charconv.adoc:91-92 (referenced for the float overloads at :233): `ptr` is
"Pointer to one past the last character written on success, or `last` on failure"; `ec` is
"`std::errc::value_too_large` if buffer is too small".

PLAN 2.5 names ASan as the oracle for charconv buffers; PLAN 3: undefined behavior reachable from
valid user code is S1.

## Observed

`boost::charconv::to_chars(first, last, value, fmt)` on a safe floating-point type returns
`ec == std::errc{}` with `ptr > last` and has written bytes at and after `last` in these cases. Each
row gives the text, its length, the buffer size passed and the number of bytes written past `last`:

| value, format | output (length) | buffer size | result | bytes past `last` |
|---|---|---|---|---|
| `f64{0.0}`, `hex` | `0p+0` (4) | 3, 2, 1 | ok, `ptr == first + 4` | 1, 2, 3 |
| `f64{-0.0}`, `hex` | `-0p+0` (5) | 1 | ok, `ptr == first + 5` | 4 |
| `f32{0.0f}`, `hex` | `0p+0` (4) | 1 | ok, `ptr == first + 4` | 3 |
| `f64{0.0}`, `hex`, precision 3 | `0p+0` (4) | 1 | ok, `ptr == first + 4` | 3 |
| `bounded_float<0.0, 1.0>{0.0}`, `hex` | `0p+0` (4) | 1 | ok, `ptr == first + 4` | 3 |
| `f64{1.2345678912345679e+08}`, `scientific` | `1.2345678912345679e+08` (22) | 21, 20 | ok, `ptr == first + 22` | 1, 2 |
| `f64{4.5308530756116623e+105}`, `general` and `scientific` | `4.5308530756116623e+105` (23) | 22 | ok, `ptr == first + 23` | 1 |
| `f32{-2.7638008e+07f}`, `scientific` | `-2.7638008e+07` (14) | 13 | ok, `ptr == first + 14` | 1 |
| `f32{1.11476983e+15f}`, `general` | `1.11476983e+15` (14) | 13 | ok, `ptr == first + 14` | 1 |

Controls in the same run: `u64` max in a 19 byte buffer and `f64{3.14}` with `fixed`, precision 2 in a
3 byte buffer return `value_too_large` with `ptr == last` and write nothing outside the buffer;
`f64{1.2345678912345679e+08}` `scientific` in a 22 byte buffer succeeds in bounds.

The reproducer passes `size` bytes of a larger array and checks 32 canary bytes on each side, so it
is deterministic and does not itself touch memory it does not own. It counts a row when a canary
byte changed or `ptr` is outside `[first, last]`.

AddressSanitizer corroboration (the write itself, on a heap block of exactly 1 byte):

```
review/harness/bin/sn-cxx clang-asan review/findings/L01-F2-03/repro.cpp -o /tmp/r && /tmp/r exact-heap
==ERROR: AddressSanitizer: heap-buffer-overflow ... WRITE of size 4
    #0 boost::charconv::detail::to_chars_float_impl<double>(char*, char*, double, chars_format, int) to_chars_float_impl.hpp:766
    #1 boost::charconv::to_chars<boost::safe_numbers::detail::float_basis<double, ...>>(...) charconv.hpp:59
```

Scope:

- `hex`: every `+0.0` and `-0.0`, with or without a precision, for every buffer of 1 to 3 (or 4)
  bytes.
- `scientific` and `general` without a precision: in a sweep of 200000 values per type (random bit
  patterns and decimal fractions), each tried with buffers 1 to 4 bytes shorter than its output,
  2616 calls for `f64` and 1418 calls for `f32` wrote past `last`, by at most 2 bytes. Every such
  value prints with an exponent and has 16 or 17 significant digits (`f64`) or 8 or 9 (`f32`).
- No hit for `fixed`, for `general`/`scientific`/`fixed` with a precision, or for any integer type in
  bases 2 to 36 (sweep of 681989 calls with exact and one-short buffers).

Code: the wrapper (`include/boost/safe_numbers/charconv.hpp:54-68`) forwards `first` and `last`
unchanged. In Boost.Charconv (commit aa2bcaf):

- `src/to_chars_float_impl.hpp:761-767`: for a zero in hex format, `std::memcpy(first, "0p+0", 4)`
  (after an optional `-`) with no test against `last`. The only test before it is `first >= last`
  (`:676`).
- `src/to_chars.cpp:273-277` and `:334-338` (shortest `scientific`/`general` through Dragonbox): the
  only size test is `total_buffer_length(9 or 17, exponent, false) > last - first`, where
  `total_buffer_length` is `1 + precision + 2 + num_digits(exponent)`
  (`include/boost/charconv/detail/buffer_sizing.hpp:58-62`). It is evaluated before `exponent` is
  adjusted for the digits of the first block (`exponent += 8`, `:378`), and the exponent is then
  printed with at least two digits. The observed threshold is 1 or 2 below the number of
  characters written.

## Reproduce

review/findings/L01-F2-03/run.sh
