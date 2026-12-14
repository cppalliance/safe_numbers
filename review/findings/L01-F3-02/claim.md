---
id: L01-F3-02
lane: L01
framing: F1
title: to_chars with chars_format::hex writes another number for every negative subnormal f32, f64 and bounded_float value (the negative of the smallest subnormal prints as -1.0000000000001p-1023), with no error
contract: SPEC-GAP
class: soundness
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: charconv
---
## Expected (per contract)

No clause states the characters that the `hex` format must produce. C.CHARCONV.FLOAT.1 says the
floating-point overloads "delegate to the Boost.Charconv floating-point routines on the underlying
`float` or `double`" and gives as oracle "`boost::charconv` on the underlying type; a guarantee
that fails inside Boost.Charconv is filed with `upstream: charconv`". The wrapper does delegate,
so that clause holds as written, hence `SPEC-GAP`.

Closest doc lines:

- doc/modules/ROOT/pages/charconv.adoc:216: "`chars_format::hex` | Hexadecimal floating-point
  notation".
- charconv.adoc:14: "These functions convert between the safe types and their string
  representations."

The expectation used here is the weakest one those lines allow: the text written for a value
denotes that value. Two oracles, both independent of Boost.Charconv:

1. `std::strtod` of the text (with the `0x` prefix that C requires) returns the value.
2. The text of `-x` is `-` followed by the text of `x` (the decimal formats of the same values
   satisfy this, and so does `hex` for every normal value).

`std::to_chars(first, last, -x, std::chars_format::hex)` of libstdc++ 16 was used as a third
reference in the sweep below.

## Observed

`boost::charconv::to_chars(first, last, value, boost::charconv::chars_format::hex)` and the
overload with a precision, on a negative subnormal value, return `ec == std::errc{}` and write a
text with a leading `1.` and the exponent `-1023` (`-127` for `f32`), which is another number:

| value | text written | number the text denotes | text for the positive value |
|---|---|---|---|
| `f64{-0x0.0000000000001p-1022}` (-4.94e-324) | `-1.0000000000001p-1023` | about -1.11e-308 | `0.0000000000001p-1022` |
| `f64{-0x0.8p-1022}` (-1.11e-308) | `-1.8p-1023` | -1.67e-308 | `0.8p-1022` |
| `f64{-1e-310}` | `-1.012688b70e62bp-1023` | -1.12e-308 | `0.012688b70e62bp-1022` |
| `f64{-0x0.fffffffffffffp-1022}` | `-1.fffffffffffffp-1023` | -0x1.fffffffffffffp-1023 (not representable; reads back as -0x1p-1022) | `0.fffffffffffffp-1022` |
| `f32{-0x0.000002p-126f}` (-1.4e-45) | `-1.000002p-127` | -5.88e-39 | `0.000002p-126` |
| `f32{-1e-40f}` | `-1.022d84p-127` | -5.93e-39 | `0.022d84p-126` |
| `bounded_float<-1.0, 1.0>{-1e-310}` | `-1.012688b70e62bp-1023` | -1.12e-308 | `0.012688b70e62bp-1022` |
| `f64{-0x0.0000000000001p-1022}`, precision 3 | `-1.000p-1023` | -1.11e-308 | `0.000p-1022` |
| `f64{-0x0.8p-1022}`, precision 0 | `-2p-1023` | -2.23e-308 | `0p-1022` |

The error is up to a factor of 2^52 (`f64`) or 2^23 (`f32`) in magnitude.

Controls in the same run: `f64{-0x1p-1022}` (the smallest normal) gives `-1p-1022`, `f64{-1.5}`
gives `-1.8p+0`, `f32{-0x1p-126f}` gives `-1p-126`; every positive subnormal row reads back
exactly; `scientific` and `general` of the same negative subnormals are `-` followed by the text
of the positive value.

Scope, from sweeps with random bit patterns (GCC 16 and Apple Clang 21, same counts):

- without a precision: 400000 values per type, half of them subnormal. All 100189 negative
  subnormal `f64` values and all 100480 negative subnormal `f32` values read back as another
  number. No positive subnormal, no normal value of either sign is affected.
- with a precision 0 to 16 (`f64`) or 0 to 9 (`f32`), compared by value with
  `std::to_chars(..., std::chars_format::hex, precision)` (GCC 16 only): 205281 of 1699422 calls (`f64`) and
  119447 of 997380 calls (`f32`) differ in value; every one of them is a negative subnormal.

Code: the wrapper (`include/boost/safe_numbers/charconv.hpp:54-68`) forwards the underlying
value. In Boost.Charconv (commit aa2bcaf), `src/to_chars_float_impl.hpp`:

- `:226-230`: `extract_exp` returns `uint_value >> significand_bits`, which still contains the sign
  bit (0x800 for a negative `double` with a zero exponent field).
- `:366-375`: the subnormal test is `if (exponent == 0 && significand != 0)`. For a negative
  subnormal `exponent` is 0x800 (0x100 for `float`), so the `else` branch sets the implicit
  leading 1 and computes the exponent from the field.
- `:378-391`: `if (unbiased_exponent > 1023) unbiased_exponent -= 2048;` (`> 127` and `-= 256` for
  `float`) removes the sign bit afterwards. That repairs negative normal values and leaves -1023
  (-127) for a negative subnormal.

## Reproduce

review/findings/L01-F3-02/run.sh
