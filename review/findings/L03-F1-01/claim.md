---
id: L03-F1-01
lane: L03
framing: F1
title: The _u128 and _i128 literals return a value that is not the value of the token for hexadecimal, binary, digit-separator and floating-form tokens, with no error
contract: C.CONV.LIT.3
class: soundness
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: D-09
---
## Expected (per contract)

C.CONV.LIT.3 (DOC, literals.adoc:19, :22, :70-72, :90-92): the literal "accepts an integer-form
token, parses the digit string, returns its value, throws `std::overflow_error` when the value does
not fit and `std::invalid_argument` on invalid input. A decimal token returns its value. A token
that is not a plain digit string (a `0x` or `0b` prefix, a digit separator) must therefore either
return its language value or throw `std::invalid_argument`; it must not return another value."

The leading-zero case (`017_u128`) is "not settled" in the clause and is not part of this claim.

## Observed

`operator""_u128` and `operator""_i128` are raw literal operators (`const char*`). They pass the
whole token to the base 10 parser `boost::int128::detail::from_chars` and treat only the return
codes `EDOM` and `EINVAL` as errors (`include/boost/safe_numbers/literals.hpp:68-84`, `:126-142`).
The parser stops at the first character that is not a decimal digit and reports how many
characters it consumed; the literal operators ignore that count, so the digits before the first
such character are returned as the value. When the first character is not a digit the parser
consumes nothing and the zero-initialized local is returned.

The output is the same in all ten configs, for `_u128` and `_i128` alike:

| token | language value | returned | exception |
|---|---|---|---|
| `0xFF` | 255 | 0 | none |
| `0XFF` | 255 | 0 | none |
| `0b101` | 5 | 0 | none |
| `1'000` | 1000 | 1 | none |
| `1'000'000` | 1000000 | 1 | none |
| `1e3` | 1000.0 (floating-form token) | 1 | none |
| `1.5` | 1.5 (no integer value) | 1 | none |
| `.5` | 0.5 (no integer value) | 0 | none |

Each row holds in three forms, all checked by the reproducer:

- the literal expression evaluated at runtime;
- a direct call `operator""_u128(p)` with a pointer the optimizer cannot see;
- constant evaluation: the literal is a constant expression (no compile error) and its constant
  value is the value in the "returned" column.

Controls in the same program, all conforming: `255_u128`, `1000_u128`, `255_i128`, `1000_i128`
return their values.

The floating-form rows exist because a raw literal operator is also selected for a
floating-point literal token; no other overload rejects `1.5_u128`.

Not claimed: decimal tokens. `340282366920938463463374607431768211455_u128` returns its value,
`340282366920938463463374607431768211456_u128` and `170141183460469231731687303715884105728_i128`
throw `std::overflow_error`, and a decimal token with more than 39 digits throws
`std::overflow_error`.

Not an upstream defect: `boost::int128::detail::from_chars` behaves like `std::from_chars` (it
reports a partial parse through its return value). Boost.Int128 has a separate entry point for
literal tokens (`parse_literal`, same header) which the safe_numbers operators do not call.

## Reproduce

review/findings/L03-F1-01/run.sh
