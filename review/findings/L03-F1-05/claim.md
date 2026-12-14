---
id: L03-F1-05
lane: L03
framing: F4
title: bounded_uint and bounded_int can be constructed from bool, although constructing a safe integer from bool is documented as a compile error
contract: C.API.BOOL.1
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L03-F1-04
---
## Expected (per contract)

C.API.BOOL.1 (DOC, design.adoc:242-244): "Constructing a safe integer from an argument of type
`bool` is a compile error." Its "Applies to" line names "U and S, all policy forms" and the bounds
of bounded types; it does not name the bounded constructors.

C.UINT.CTOR.2 (ANSWERED(Q-04)), which applies to "U and S, all policy forms; `bounded_uint`,
`bounded_int` underlying constructors": other builtin arguments are allowed, but "Unchanged:
construction from `bool` is rejected (C.API.BOOL.1)".

design.adoc:242-244, section "Deliberately Disabled Operations": "**Construction from `bool`**:
Prevents conflation of boolean logic and integer arithmetic. [...] Constructing a safe integer
from `bool` is a compile-time error with a `static_assert` message stating this."

## Observed

`u8`, `i8` and the other scalar types have a constructor template for `bool` whose body is
`static_assert(dependent_false<T>, "Construction from bool is not allowed")`
(`include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:65-70`,
`signed_integer_basis.hpp:65-70`). `bounded_uint` and `bounded_int` have no such overload; their
`explicit bounded_X(const underlying_type val)` constructors
(`include/boost/safe_numbers/bounded_integers.hpp:157`, `:747`) take the builtin integer by value,
and `bool` converts to it implicitly.

In all ten configs the following compiles and runs:

| construction | holds |
|---|---|
| `bounded_uint<0U, 100U> a(true);` | 1 |
| `bounded_uint<0U, 100U> b {true};` | 1 |
| `bounded_int<-100, 100> c(true);` | 1 |
| `bounded_int<-100, 100> d {false};` | 0 |

The brace forms compile because `bool` to an 8-bit integer is not a narrowing conversion.

Control, checked by `run.sh` in every config: `u8 x(true);` fails to compile with "Construction
from bool is not allowed".

Further observation, not part of the reproducer: `bounded_float<0.0f, 1.0f>(true)` compiles too
and holds 1.0f, while `f32(true)` is a compile error (see L03-F1-04 for the floating constructor).

## Reproduce

review/findings/L03-F1-05/run.sh
