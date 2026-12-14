---
id: L03-F4-02
lane: L03
framing: F4
title: Unsigned safe types (u8 to u128, sat_, bounded_uint) are usable as conditions (if, while, !, &&, ||, ?:) and convert to bool, char8_t, char16_t and char32_t; signed safe types convert to char, wchar_t, float, double and long double
contract: C.CONV.TARGETS.1
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L03-F1-03, L06-F3-02
---
## Expected (per contract)

C.CONV.TARGETS.1 (ANSWERED(Q-05)), applies to `static_cast<B>(x)` and contextual conversion of an
integer safe type `x`, with `B` in `bool`, `char`, `char8_t`, `char16_t`, `char32_t`, `wchar_t`,
`float`, `double`, `long double`: "none of these conversions is part of the API. A safe integer type
must not convert to `bool`, to a character type or to a floating-point type."

- (a) "A safe value must not be usable as a condition: `if (x)`, `while (x)`, `!x`, `x && y`,
  `x || y`, `x ? a : b` and `static_cast<bool>(x)` must not compile."
- (b) "That one of these conversions compiles is an API hole (class `api`, S3)."

C.API.IMPLICIT.1 (DOC; ANSWERED(Q-05)): "there must be no implicit truthy value. A safe value used
where the language converts contextually to `bool` (`if (x)`, `while (x)`, `!x`, `x && y`, `x || y`,
`x ? a : b`) must not compile".

The answer to Q-05 (OPEN_QUESTIONS.md): "a, we don't want to have implicit truthy values".

Oracle of the clause: "TU fails to compile, one TU per target type and per contextual form".

## Observed

Each row is a separate build of `repro.cpp` (`-DSN_FORM=n`). Every one of them compiles, in all ten
configs. The last column is what the program printed; it is information only, because clause (d)
leaves the result of such a conversion unspecified.

| form | use | source type | printed at run time |
|---|---|---|---|
| 1 | `if (x)` | `u8` | `u8 {2}` takes the true branch |
| 2 | `while (x)` | `u8` | `u8 {0}` does not enter the loop |
| 3 | `!x` | `u8` | `!u8 {2}` is false |
| 4 | `x && y` | `u8` | `u8 {2} && u8 {0}` is false |
| 5 | `x \|\| y` | `u8` | `u8 {2} \|\| u8 {0}` is true |
| 6 | `x ? a : b` | `u8` | `u8 {2}` selects the first operand |
| 7 | `static_cast<bool>(x)` | `u8` | true |
| 8 | `if (x)` | `u32` | `if (u32 {2})` throws `std::domain_error` "Overflow in unsigned integer conversion" |
| 9 | `if (x)` | `u128` | `u128 {1}` takes the true branch |
| 10 | `if (x)` | `sat_u8` | `sat_u8 {1}` takes the true branch |
| 11 | `if (x)` | `bounded_uint<0U, 100U>` | takes the true branch |
| 12 | `static_cast<char8_t>(x)` | `u8` | `char8_t` 1 |
| 13 | `static_cast<char16_t>(x)` | `u32` | `char16_t` 2 |
| 14 | `static_cast<char32_t>(x)` | `u32` | `char32_t` 2 |
| 15 | `static_cast<char>(x)` | `i32` | `'A'` for 65 |
| 16 | `static_cast<wchar_t>(x)` | `i32` | `L'A'` for 65 |
| 17 | `static_cast<float>(x)` | `i32` | 65.0F |
| 18 | `static_cast<double>(x)` | `i64` | 65.0 |
| 19 | `static_cast<long double>(x)` | `i8` | 65.0L |

Controls, checked by `run.sh` in every config:

- positive: `if (x != u8 {})` builds and runs;
- negative: `if (x)` with `x` an `i32` is rejected (GCC: "could not convert 'sixty_five' from
  'const boost::safe_numbers::i32' ... to 'bool'"), so a signed safe type is not truthy while an
  unsigned one is.

Where it comes from: the conversion operator templates
`template <fundamental_unsigned_integral OtherBasis> explicit constexpr operator OtherBasis() const`
(`include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:72-73`,
`signed_integer_basis.hpp:72-73`) and the bounded ones (`bounded_integers.hpp:159-161`, `:749-751`)
are constrained by `std::is_unsigned_v<T>` and `std::is_signed_v<T>`
(`detail/type_traits.hpp:26`, `:29`). `std::is_unsigned_v` is true for `bool`, `char8_t`, `char16_t`
and `char32_t`; `std::is_signed_v` is true for the floating-point types and, on this target, for
`char` and `wchar_t`. An explicit conversion function to `bool` is what the language uses for a
contextual conversion, so every unsigned safe type is a condition.

Forms 15 and 16 depend on the target: `char` and `wchar_t` are signed on this host (darwin-arm64).
Where they are unsigned the unsigned safe types convert to them instead. Seen outside the harness
configs, in the local Docker image `clion/ubuntu-arm64/cpp-env:1.0` (Linux arm64, GCC 13.3,
`-std=c++20 -O2`): `static_cast<char>(u8)` and `static_cast<wchar_t>(u32)` compile there, and
`static_cast<char>(i8)` and `static_cast<wchar_t>(i32)` do not. So which of these conversions exist
changes with the platform.

Relation to L03-F1-03 and L06-F3-02: those findings report the undefined behavior inside the `i64`
to `float` and `bounded_int` to `float` conversions (C.CONV.TARGETS.1 (c)). This one reports that
the conversions exist at all, for the
unsigned side (the truthy value and the character targets, `type_traits.hpp:26`) and for the
remaining signed targets, which do not have that undefined behavior.

Not claimed: what any of these conversions returns or throws (clause (d)); a safe integer
converting to a builtin integer type of the other signedness (not settled in C.CONV.SIGN.1).

## Reproduce

review/findings/L03-F4-02/run.sh
