---
id: L03-F1-02
lane: L03
framing: F1
title: On GCC a literal token of 2^64 or more with a _u8 to _u64 or _i8 to _i64 suffix is accepted and returns the token's value modulo 2^64 instead of throwing std::overflow_error or failing to compile
contract: C.CONV.LIT.1
class: soundness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array]
upstream: none
---
## Expected (per contract)

C.CONV.LIT.1 (DOC, literals.adoc:17-18, :54-68, :127-128): "`_u8 _u16 _u32` return the value when
it is `<=` the target maximum and throw `std::overflow_error` otherwise. `_u64` performs no check
and is `noexcept`. All are `constexpr`; an out-of-range literal in a constant expression is a
compile error."

C.CONV.LIT.2 (DOC, literals.adoc:20-21, :74-88): `_i8 _i16 _i32 _i64` "return the value when the
magnitude is `<=` the signed maximum; throw `std::overflow_error` otherwise."

literals.adoc:127-128: "When used in a `constexpr` context, an out-of-range value produces a
compile error rather than a runtime exception."

## Observed

The eight suffixes are cooked literal operators taking `unsigned long long`
(`include/boost/safe_numbers/literals.hpp:28-66`, `:86-124`). With GCC 16.2 a token of 2^64 or
more reaches the operator already reduced modulo 2^64, so the range check sees a small value.
The literal returns that value, throws nothing, and is accepted as a constant expression.

Output in gcc-O0, gcc-O2, gcc-ubsan, gcc-ca and simd-array (identical):

| literal | value of the token | returned | exception | constant expression |
|---|---|---|---|---|
| `18446744073709551871_u8` | 2^64 + 255 | 255 | none | yes |
| `18446744073709551616_u8` | 2^64 | 0 | none | yes |
| `18446744073709551616_u16` | 2^64 | 0 | none | yes |
| `18446744073709551616_u32` | 2^64 | 0 | none | yes |
| `18446744073709551616_u64` | 2^64 | 0 | none | yes |
| `18446744073709551617_i8` | 2^64 + 1 | 1 | none | yes |
| `18446744073709551617_i16` | 2^64 + 1 | 1 | none | yes |
| `18446744073709551617_i32` | 2^64 + 1 | 1 | none | yes |
| `18446744073709551617_i64` | 2^64 + 1 | 1 | none | yes |
| `340282366920938463463374607431768211463_u8` | 2^128 + 7 | 7 | none | yes |

Controls in the same program, all conforming: `255_u8` and `18446744073709551615_u64` return their
values; `256_u8`, `18446744073709551615_u32` and `9223372036854775808_i64` throw
`std::overflow_error`.

For the `_u64` row the clause gives no runtime check ("performs no check and is `noexcept`"); the
returned 0 is still not the value of the token, and the literal is accepted in a constant
expression.

Compiler diagnostics, GCC 16.2, `-std=c++20`:

- Default flags: one warning per literal, "integer literal exceeds range of
  'long long unsigned int' type [-Woverflow]". The build succeeds.
- `-pedantic-errors`: the same warning, no error; the build succeeds. (For the builtin literal
  `18446744073709551616ULL` the same flag gives an error.)
- `-Wno-overflow -Wall -Wextra -pedantic`: no diagnostic at all.
- `-Werror=overflow`: build error.
- The harness configs pass `-w`, so the reproducer builds without any message.

Clang (Apple clang 21 in clang-O0, clang-O2, clang-ubsan, clang-asan; Homebrew clang 23 in
clang-fuzz) rejects every such token: "error: integer literal is too large to be represented in
any integer type". `run.sh` reports that build error as exit 0 (the out-of-range literal is a
compile error, which satisfies the clauses).

The `_u128` and `_i128` literals do not share this behavior: they are raw literal operators and
throw `std::overflow_error` for a decimal token that does not fit.

## Reproduce

review/findings/L03-F1-02/run.sh
