---
id: L01-F3-04
lane: L01
framing: F4
title: std::format of u128 and i128 rejects the documented locale modifier L (a compile error with a literal format string), and also a width taken from an argument and type c, all of which u8 to u64 and i8 to i64 accept
contract: C.FMT.STD.1
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: int128
related: L02-F2-02
---
## Expected (per contract)

C.FMT.STD.1 (DOC), for `std::formatter<T>` of every integer safe type: "for every format spec the
standard accepts for the underlying integer, the output equals `std::format` of the same spec
applied to the underlying value. Documented specs: types `d x X o b B`, alternate form `#`, width,
alignment `< > ^`, fill, zero padding, sign `+ - space`, locale `L`."

doc/modules/ROOT/pages/format.adoc:

- :14-15: "all standard format specifiers for that type are supported. Formatting is available for
  every safe number type: the safe integers (`u8`, `u16`, `u32`, `u64`, `u128`, `i8`, `i16`, `i32`,
  `i64`, `i128`)".
- :110-112, "Locale Modifier": "Use `L` to apply locale-specific formatting".
- :138-143, "Format Specifier Order": `{[fill][align][sign][#][0][width][.precision][L][type]}`.

Reference: the same spec on `unsigned long long` / `long long`, and on `u64` / `i64`, which inherit
the standard parser.

## Observed

`std::vformat(spec, std::make_format_args(v, width))` with the value 65 and `width == 6`:

| spec | `unsigned long long`, `long long`, `u64`, `i64` | `u128`, `i128` |
|---|---|---|
| `{:L}` | `"65"` | `std::format_error("Unsupported format specifier")` |
| `{:Ld}` | `"65"` | `std::format_error` |
| `{:6L}` | `"    65"` | `std::format_error` |
| `{:#Lx}` | `"0x41"` | `std::format_error` |
| `{:{}}` | `"    65"` | `std::format_error` |
| `{0:>{1}}` | `"    65"` | `std::format_error` |
| `{:c}` | `"A"` | `std::format_error` |

Controls in the same run: `{:#x}` on `u128` gives `"0x41"` and `{:>6}` on `i128{-65}` gives
`"   -65"`, equal to the builtin output.

With a literal format string the same specs do not compile for the 128-bit types
(`std::format("{:L}", u128{65U})`: "call to consteval function ... is not a constant expression",
from the `throw` at Boost.Int128 `format.hpp:186`; build `repro.cpp` with `-DL01_F3_04_LITERAL`).
`std::format("{:L}", u64{65U})` compiles and prints `65`.

Of the seven rows, `L` is documented by name. A width from an argument and type `c` are covered by
"all standard format specifiers for that type are supported" (format.adoc:14) and by the first
sentence of C.FMT.STD.1.

Through {fmt} 12.2.1 (`<boost/safe_numbers/fmt_format.hpp>`, checked in scratch, header-only mode):
`fmt::format(fmt::runtime("{:L}"), u128{65U})`, `"{:{}}"` and `"{:c}"` throw
`std::logic_error("Unsupported format specifier")`, which is not a `fmt::format_error`, while
`unsigned long long` and `u64` give `"65"`, `"    65"` and `"A"`.

Code: `include/boost/safe_numbers/format.hpp:21-31` inherits `parse` from the formatter of the
underlying type. For `u128` / `i128` that is the hand-written parser of Boost.Int128 (commit
b00074c), `include/boost/int128/format.hpp:54-197`: after the digits of the width it accepts only
`b B o d x X` (`:158-188`) and throws for anything else, so `L`, `{` and `c` end in the `default`
branch at `:185-186`. The {fmt} counterpart is `include/boost/int128/fmt_format.hpp:53-195`
(`parse_impl`, `throw` at `:185`).

Duplicate note: L02-F2-02 was filed 14 minutes earlier in the same wave with the same root cause
and the `L` and argument-width rows (it lists this finding as `related`). What this finding adds
to it: the type `c` row, and the exception type through {fmt} (`std::logic_error`, not
`fmt::format_error`).

## Reproduce

review/findings/L01-F3-04/run.sh
