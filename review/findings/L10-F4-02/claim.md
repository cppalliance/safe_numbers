---
id: L10-F4-02
lane: L10
framing: F4
title: The arithmetic compound assignments (+= -= *= /= %=) of the safe integer types do not compile with an operand that converts implicitly to the same type (std::reference_wrapper, std::atomic, a class with a conversion operator), although the binary operators, the bitwise compound assignments and the bounded types accept that operand
contract: C.API.REFWRAP.1
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.API.REFWRAP.1 (DERIVED from `test/test_reference_wrapper_operators.cpp` and the comment at
`detail/unsigned_integer_basis.hpp:80-81`), applies to "same-type operators of U, S, F and bounded
types": "an operand of type `std::reference_wrapper<T>` (or `std::reference_wrapper<const T>`)
converts implicitly to `T` and the operation behaves as for `T`."

The DOC clauses that the divergence touches:

- C.UINT.COMPOUND.1 (`+= -= *= /= %= <<= >>=` on U, all policy forms): "`x op= y` stores what
  `x op y` returns and has the same error behavior." Oracle: "differential against the binary
  operator".
- C.SINT.COMPOUND.1 (`+= -= *= /= %=` on S, all policy forms): the same statement.

So where `x op y` is accepted with `y` a `std::reference_wrapper<T>`, `x op= y` must be accepted
and store the same value.

`test/test_reference_wrapper_operators.cpp`, from which the clause is derived, exercises the binary
operators and the comparisons through `std::ref` and `std::cref` only: the file contains no compound
assignment at all (no `+=`, `-=`, `*=`, `/=`, `%=`, `&=`, `|=`, `^=`, `<<=` or `>>=`), so neither the
accepted bitwise forms nor the rejected arithmetic forms are covered by a library test.

The clause is DERIVED, and the synopsis of unsigned_integers.adoc:73-92 shows the five operators
as member templates on `unsigned_integer_basis<OtherBasis>`. If a validator reads the synopsis as
the whole promise, this is a SPEC-GAP: no page says that the compound forms accept fewer operands
than the binary forms.

## Observed

Each row is a separate build of `repro.cpp` (`-DSN_FORM=n`). Every one of them is rejected, in all
ten configs, with "no match for 'operator+='" (GCC) or "no viable overloaded '+='" (Clang).

| form | statement | the binary form that compiles (control) |
|---|---|---|
| 1 | `u32 += std::ref(u32)` | `a + std::ref(b)` |
| 2 | `u32 -= std::cref(u32)` | `a - std::cref(b)` |
| 3 | `u32 *= std::ref(u32)` | `a * std::ref(b)` |
| 4 | `u32 /= std::ref(u32)` | `a / std::ref(b)` |
| 5 | `u32 %= std::ref(u32)` | `a % std::ref(b)` |
| 6 | `u32 += std::atomic<u32>` | `a + shared` |
| 7 | `u32 *= sensor` (a class with `operator u32() const`) | `a * s` |
| 8 | `i64 %= std::ref(i64)` | `c % std::ref(d)` |
| 9 | `sat_u8 += std::ref(sat_u8)` | `c + std::ref(d)` |
| 10 | `u128 -= std::ref(u128)` | `c - std::ref(d)` |

Control (form 0), which builds and returns 0 in every config, with the same operands:

- the binary operators: `a + std::ref(b)`, `a - std::cref(b)`, `a * shared`, `a / s`;
- the bitwise compound assignments of the same type: `c &= std::ref(b)`, `c |= std::cref(a)`,
  `c ^= shared`, `c <<= std::ref(b)`, `c >>= s`;
- the compound assignments of a bounded type: `x += std::ref(y)`, `x -= std::cref(y)`,
  `x *= std::ref(y)`, `x /= std::ref(y)` with `x`, `y` of type `bounded_uint<0U, 100U>`.

Cause, for orientation only: `operator+=`, `-=`, `*=`, `/=` and `%=` of `unsigned_integer_basis` and
`signed_integer_basis` are member templates on `unsigned_integer_basis<OtherBasis, OtherPolicy>`
(`detail/unsigned_integer_basis.hpp:147-165`, `detail/signed_integer_basis.hpp:153-171`), and a
template parameter is not deduced through a conversion. The binary operators are non-template
hidden friends, and `&= |= ^= <<= >>=` and the bounded compound assignments are non-template
members, so those accept the conversion.

Not part of this claim: the float types (they have no compound assignment, C.API.FLOATOPS.1) and
`%=` of the bounded types (not in their synopsis).

## Reproduce
review/findings/L10-F4-02/run.sh
