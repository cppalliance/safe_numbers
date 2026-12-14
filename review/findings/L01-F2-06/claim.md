---
id: L01-F2-06
lane: L01
framing: F2
title: Stream extraction into i128 and u128 sets the fail bit for a number with a leading plus sign, so an i128 written with std::showpos does not read back
contract: C.IO.IN.1
class: completeness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: int128
---
## Expected (per contract)

C.IO.IN.1 (DOC, iostream.adoc:61-78, :101), which applies to `operator>>` for every library type:
"A valid number that the target can hold is parsed and stored. A value written with `operator<<`
and read back with `operator>>` compares equal to the original." Oracle: "round trip; builtin
extraction".

Under `std::showpos`, `operator<<` writes a leading `+` for a non-negative value of every signed
library type, `i128` included, as the builtin signed types do. That text is therefore output of
the library's own `operator<<`.

## Observed

`operator>>` into `i128` or `u128` sets the fail bit and stores 0 whenever the number starts with
`+`. The 8 to 64 bit types of the library, and the builtin types, read the same text.

Round trip with `os << std::showpos << v` and then `is >> back`:

| type | value | text written | read back |
|---|---|---|---|
| `i8`, `i32`, `i64` (controls) | 5 | `+5` | 5 |
| `i64` (control) | 9223372036854775807 | `+9223372036854775807` | same value |
| `i128` (control) | -5 | `-5` | -5 |
| `i128` | 5 | `+5` | fail bit |
| `i128` | 0 | `+0` | fail bit |
| `i128` | 2^64 | `+18446744073709551616` | fail bit |
| `i128` | 2^127 - 1 | `+170141183460469231731687303715884105727` | fail bit |

Direct extraction:

| type | text | result |
|---|---|---|
| `i64`, `u64`, `u8` (controls) | `+5` | 5 |
| `i128`, `u128` (controls) | `5` | 5 |
| `i128` | `+5`, ` +5` | fail bit |
| `i128` in `std::hex` mode | `+1a` | fail bit (26 expected) |
| `u128` | `+5` | fail bit |

The round trip rows rest on the DOC sentence of C.IO.IN.1. The `u128` row rests on its
"builtin extraction" oracle only: `operator<<` never writes a `+` for an unsigned type.

Scope from two sweeps in the hunt:

- 1878048 round trips over the ten default types, `sat_u8` and a `bounded_uint`, with dec/hex/oct,
  `showbase`, `uppercase`, `showpos` and four width settings: the only round trip that fails
  while the builtin control of the same value succeeds is `i128` with `showpos` in decimal and a
  value of 0 or more (16 flag combinations).
- 62100 texts (whitespace, sign, prefix, digits, suffix; dec, hex and oct) read into `u128` against
  `std::uint64_t` and into `i128` against `std::int64_t`: the only texts that the builtin reads and
  the 128-bit type rejects are the ones with a leading `+`.

Code: `include/boost/safe_numbers/iostream.hpp:54-56` extracts the underlying
`boost::int128::uint128` or `int128`. Boost.Int128 `iostream.hpp:50-51`, `:111` reads one token and
passes it to `detail::from_chars`, and `:134-138` turns any non-negative return into the fail bit.
`detail/mini_from_chars.hpp:110-116` accepts `-` only for signed types, and `:129-132` returns `EINVAL`
for a leading `+` on unsigned types; a `+` on a signed type is not a digit, so nothing is parsed.

## Reproduce

review/findings/L01-F2-06/run.sh
