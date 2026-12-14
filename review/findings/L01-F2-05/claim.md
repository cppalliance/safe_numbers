---
id: L01-F2-05
lane: L01
framing: F1
title: from_chars with chars_format::hex scales the hexadecimal significand by a power of 10, so hex text written by to_chars reads back as another value with no error, or as result_out_of_range
contract: SPEC-GAP
class: soundness
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: charconv
---
## Expected (per contract)

No clause states the value that the `hex` format must produce. C.CHARCONV.FLOAT.1 says the
floating-point overloads "delegate to the Boost.Charconv floating-point routines", lists `hex` among
the formats and gives as oracle "`boost::charconv` on the underlying type; a guarantee that fails
inside Boost.Charconv is filed with `upstream: charconv`". The wrapper does delegate, so that clause
holds as written, hence `SPEC-GAP`.

Closest doc lines:

- doc/modules/ROOT/pages/charconv.adoc:216: "`chars_format::hex` | Hexadecimal floating-point
  notation". The page gives one `fmt` table for `to_chars` and `from_chars` together (:209-218).
- charconv.adoc:14: "These functions convert between the safe types and their string
  representations."
- charconv.adoc:184: `ec` is "`std::errc::result_out_of_range` if the value overflows".

Not relied on: C.CHARCONV.FROM.3 ("`from_chars` must match the behavior of `std::from_chars`") is
about the output argument on failure, and C.CHARCONV.FLOAT.1 says a successful parse takes the
value of Boost.Charconv. The claim stands on charconv.adoc:216 and on the round trip of the
library's own `to_chars` and `from_chars` in the same format.

In hexadecimal floating-point notation (C99 `%a`, `std::chars_format::hex`, and what `to_chars`
with `chars_format::hex` writes) the digits after the point are hexadecimal fractions and the
exponent after `p` is a power of 2: `1.8p+3` is 1.5 * 2^3 = 12. So `from_chars` of the text
`to_chars` wrote must return the original value, and text for a representable value must not
give `result_out_of_range`.

## Observed

`from_chars(first, last, value, chars_format::hex)` reads the significand digits in base 16 as
one integer, then scales by a power of 10: each digit after the point counts as a factor 10^-1 and
the exponent after `p` as a power of 10.

Round trip `to_chars(x, hex)` then `from_chars(text, hex)`:

| type | x | text written | read back |
|---|---|---|---|
| `f64` | 1.0 | `1p+0` | 1.0 (the only row that holds) |
| `f64` | 0.5 | `1p-1` | 0.1, `ec` ok |
| `f64` | 2.0 | `1p+1` | 10.0, `ec` ok |
| `f64` | 8.0 | `1p+3` | 1000.0, `ec` ok |
| `f64` | 1.5 | `1.8p+0` | 2.4, `ec` ok |
| `f64` | -0.75 | `-1.8p-1` | -0.24, `ec` ok |
| `f64` | 3.141592653589793 | `1.921fb54442d18p+1` | 70.742377520284407, `ec` ok |
| `f64` | 1.7976931348623157e308 (max) | `1.fffffffffffffp+1023` | `result_out_of_range` |
| `f64` | 2.2250738585072014e-308 (min) | `1p-1022` | `result_out_of_range` |
| `f32` | 0.5 | `1p-1` | 0.1, `ec` ok |
| `f32` | 1.5 | `1.8p+0` | 2.4, `ec` ok |
| `f32` | 3.4028235e38 (max) | `1.fffffep+127` | `result_out_of_range` |
| `bounded_float<0.0, 10000.0>` | 8.0 | `1p+3` | 1000.0, `ec` ok |

Hand-written text into `f64`, against `std::strtod("0x" + text)`:

| text | hexadecimal floating-point value | `from_chars(..., hex)` |
|---|---|---|
| `a`, `ff` | 10, 255 | 10, 255 (hold) |
| `1p3` | 8 | 1000, `ec` ok |
| `1.8p3` | 12 | 2400, `ec` ok |
| `1.8` | 1.5 | 2.4, `ec` ok |
| `0.8` | 0.5 | 0.8, `ec` ok |
| `1p-1` | 0.5 | 0.1, `ec` ok |
| `1.fffffffffffffp1023` | 1.7976931348623157e308 | `result_out_of_range` |
| `1p-1022` | 2.2250738585072014e-308 | `result_out_of_range` |

Controls in the same run: 0.5 and 3.141592653589793 round trip in `general`, `f64` max round trips
in `scientific`. On GCC, `std::from_chars` with `std::chars_format::hex` agrees with `std::strtod` on
`1p3`, `1.8p3`, `1.8`, `0.8`, `1.fffffffffffffp1023` and `1p-1022` (checked in the hunt, not in the
reproducer).

The wrapper returns the `ec` and, on success, the value that plain `boost::charconv::from_chars`
returns for `double` (compared on 34 texts), so the defect is not in
`include/boost/safe_numbers/charconv.hpp`.

Code (Boost.Charconv, commit aa2bcaf): `src/from_chars.cpp:35-52` routes `hex` to
`from_chars_float_impl`. `src/from_chars_float_impl.hpp:41-92` takes `significand` (parsed in base
16, `include/boost/charconv/detail/parser.hpp:197-198`) and `exponent` from the parser and calls
`compute_float32`/`compute_float64(exponent, significand, sign, success)`, which compute
`significand * 10^exponent`.

Facts a validator should know:

- Boost.Charconv states this scaling as its expected result: `libs/charconv/test/from_chars_float.cpp:163-176`
  expects `"1.3a2bp-10"` to equal `80427e-14`, and `libs/charconv/doc/charconv/from_chars.adoc:173-178`
  shows `"1.3a2bp-10"` as `8.0427e-18`. The hexadecimal floating-point value of that text is
  0.0011984556913375854.
- The library's own test file excludes `hex` from its round trip test with the comment "hex is
  intentionally excluded here: boost::charconv's own hex to_chars/from_chars do not round-trip a raw
  double, which is a charconv-level concern, not a property of this wrapper"
  (`test/test_float_charconv.cpp:27-30`). No doc page of Boost.SafeNumbers mentions it.

## Reproduce

review/findings/L01-F2-05/run.sh
