---
id: L02-F2-02
lane: L02
framing: F2
title: std::format of u128 and i128 throws std::format_error for the documented locale modifier L (and for a dynamic width), while u8 to u64 and i8 to i64 format the same specs
contract: C.FMT.STD.1
class: completeness
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: int128
related: L01-F3-04
---
## Expected (per contract)

C.FMT.STD.1 (DOC): "for every format spec the standard accepts for the underlying integer, the
output equals `std::format` of the same spec applied to the underlying value. Documented specs:
types `d x X o b B`, alternate form `#`, width, alignment `< > ^`, fill, zero padding, sign
`+ - space`, locale `L`." The clause applies to "every integer safe type".

doc/modules/ROOT/pages/format.adoc:

- :15 "Formatting is available for every safe number type: the safe integers (`u8`, `u16`, `u32`,
  `u64`, `u128`, `i8`, `i16`, `i32`, `i64`, `i128`)".
- :49 "The following type modifiers are supported (same as built-in integer types)".
- :110-118, section "Locale Modifier": "Use `L` to apply locale-specific formatting", with no
  exception for the 128-bit types.
- :143 the specifier order `{[fill][align][sign][#][0][width][.precision][L][type]}`.

The clause's oracle is "`std::format` on the underlying value". For `u128` the underlying type is
`boost::int128::uint128`, which has the same formatter and fails in the same way (see Observed),
so that comparison cannot decide. The expectation rests on the clause's list of documented specs
("locale `L`") and on the doc lines above, with the builtin integer of the same value as the
reference.

So `std::vformat("{:L}", std::make_format_args(x))` with `x` a `u128` holding 1234567 must return
what the same call returns for `unsigned long long{1234567}`: "1234567" in the classic locale. The
same holds for `{:Ld}`, `{:12L}`, `{:#Lx}` and for an `i128`.

## Observed

`std::vformat` (runtime format string), value 1234567 (`u128`) and -1234567 (`i128`), classic
locale, GCC 16.2 with libstdc++ and Apple Clang 21 with libc++:

| Spec | builtin, `u64`, `i64` | `u128`, `i128` |
|---|---|---|
| `{:L}` | "1234567" / "-1234567" | throws `std::format_error` "Unsupported format specifier" |
| `{:Ld}` | "1234567" / "-1234567" | throws `std::format_error` "Unsupported format specifier" |
| `{:12L}` | "     1234567" / "    -1234567" | throws `std::format_error` "Unsupported format specifier" |
| `{:#Lx}` | "0x12d687" / "-0x12d687" | throws `std::format_error` "Unsupported format specifier" |
| `{:{}}` with width argument 12 | "     1234567" / "    -1234567" | throws `std::format_error` "Unsupported format specifier" |
| `{0:>{1}}` with width argument 12 | "     1234567" / "    -1234567" | throws `std::format_error` "Unsupported format specifier" |
| `{}`, `{:x}`, `{:>12}`, `{:+}` (controls) | formatted | formatted, same text |

With a literal format string the same specs do not compile:
`std::format("{:L}", u128{...})` is rejected with "call to consteval function
'std::basic_format_string<...>' is not a constant expression" (the throw at Boost.Int128
`format.hpp:186`), while `std::format("{:L}", u64{1234567ULL})` compiles and prints "1234567".

A bare `boost::int128::uint128` holding 1234567 gives the same result as `u128`: `{}` formats,
`{:L}` and `{:{}}` throw `std::format_error` "Unsupported format specifier".

L01-F3-04, filed later in the same wave, reports the same root cause.

The dynamic width rows are a second symptom of the same parser. Width is a documented spec, but
format.adoc:80 speaks of "a fixed width", so the claim rests on the `L` rows.

Code: `std::formatter<T>` in include/boost/safe_numbers/format.hpp:21-31 derives from
`std::formatter<underlying_type_t<T>>`. For `u128` and `i128` that is the formatter of
Boost.Int128, whose `parse_impl` (boost/int128/format.hpp:54-197) reads fill, alignment, sign,
`#`, `0`, a literal width and one of `b B o d x X`, and throws for any other character, `L` and
`{` included.

## Reproduce
review/findings/L02-F2-02/run.sh

(`repro.cpp` formats each spec through `std::vformat` for `u64`, `i64`, `u128` and `i128` and
compares acceptance and text with the builtin integer of the same value.)
