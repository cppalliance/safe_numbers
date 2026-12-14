---
id: L04-F3-01
lane: L04
framing: F3
title: gcd and lcm run std::gcd and std::lcm outside their preconditions, so an operand equal to MIN is undefined behavior even when the result is representable (gcd(i32{MIN}, i32{6}) is not a constant expression, is reported by UBSan and aborts at gcc -O0), and an lcm that does not fit aborts at gcc -O0 or returns another value with no error
contract: C.NUM.GCD.1
class: ub
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.NUM.GCD.1: "Returns the greatest common divisor, a non-negative value". Answer (Q-12): "the
delegation does not turn the standard function's preconditions into preconditions of the safe
function. When the mathematical result is not representable in `T` [...] a silent wrong value or
undefined behavior is a finding (S1)."

C.NUM.LCM.1: "Returns the least common multiple; 0 when either argument is 0." Answer (Q-12):
"that inherited undefined behavior is not a precondition of the safe function. When the least
common multiple is not representable in `T`, a silent wrong value or undefined behavior is a
finding (S1)." Oracle: "For a result that is not representable: no value may come back without an
error; UBSan".

doc/modules/ROOT/pages/numeric.adoc:28 and :55 declare both functions `constexpr` and `noexcept`
and state no precondition.

PLAN 2.5: constant evaluation rejects core-language undefined behavior.

So for every pair of operands of a non-bounded integer safe type: when the exact result is
representable, the call returns it without undefined behavior and is usable in a constant
expression; when it is not representable, no value comes back without an error, and the process
is not terminated.

This claim makes no statement about how the error of a non-representable result is to be reported
(the clauses list that as not settled). Rows 6 to 10 below are lead D-23 of
`review/spec/DISCREPANCIES.md` (suggested lane L09) with two further symptoms.

## Observed

`gcd` and `lcm` pass the underlying values straight to `std::gcd` and `std::lcm`
(include/boost/safe_numbers/numeric.hpp:35, :54). Those functions require that `|m|` and `|n|` are
representable in the common type, and `std::lcm` also that the result is. Both standard libraries
compute `|MIN|` as a negation in the signed type (libstdc++ 16 `<numeric>`:133, libc++
`__numeric/gcd_lcm.h`:42), and libstdc++ checks both preconditions with assertions, which
libstdc++ 16 enables by default in a build without optimization.

Exact results: `gcd(-2^31, 6) = 2`, `lcm(-2^31, 0) = 0`, `lcm(65536, 65537) = 4295032832`,
`lcm(16, 17) = 272`, `lcm(46341, 46342) = 2147534622`, `gcd(-2^31, 0) = 2^31`,
`lcm(2^64, 2^64 + 1) = 2^128 + 2^64`, `gcd(-2^127, 0) = 2^127`.

| # | Call | Exact result fits | Constant evaluation, GCC 16 | Constant evaluation, Clang 21 and 23 | gcc-O0 | gcc-ubsan | clang-ubsan, clang-fuzz | gcc-O2, gcc-ca, simd-array, clang-O0, clang-O2, clang-asan |
|---|---|---|---|---|---|---|---|---|
| 1 | `gcd(i32{MIN}, i32{6})`, `gcd(i32{6}, i32{MIN})` | yes (2) | not constant | not constant | SIGABRT | UBSan report | UBSan report | returns 2 |
| 2 | `gcd(i64{MIN}, i64{6})`, `gcd(i64{-10}, i64{MIN})` | yes (2) | not constant | not constant | SIGABRT | UBSan report | UBSan report | returns 2 |
| 3 | `gcd(sat_i32{MIN}, sat_i32{6})` | yes (2) | not constant | not constant | (not run) | (not run) | (not run) | (not run) |
| 4 | `gcd(i8{-128}, i8{6})`, `gcd(i16{-32768}, i16{6})` | yes (2) | constant | constant | SIGABRT | returns 2 | returns 2 | returns 2 |
| 5 | `lcm(i32{MIN}, i32{0})`, `lcm(i64{0}, i64{MIN})` | yes (0) | not constant | constant | SIGABRT | UBSan report | returns 0 | returns 0 |
| 6 | `lcm(u32{65536}, u32{65537})` | no | not constant | constant | SIGABRT | returns 65536 | returns 65536 | returns 65536 |
| 7 | `lcm(u8{16}, u8{17})` | no | (not probed) | (not probed) | SIGABRT | returns 16 | returns 16 | returns 16 |
| 8 | `lcm(i32{46341}, i32{46342})` | no | (not probed) | (not probed) | SIGABRT | returns -2147432674 | returns -2147432674 | returns -2147432674 |
| 9 | `gcd(i32{MIN}, i32{0})` | no | (not probed) | (not probed) | SIGABRT | UBSan report | UBSan report | returns -2147483648 |
| 10 | `lcm(u128{2^64}, u128{2^64 + 1})`, `gcd(i128{MIN}, i128{0})` | no | (not probed) | (not probed) | returns 2^64 and a negative value | the same | the same | the same |

Diagnostics:

- Constant evaluation of row 1, GCC 16.2: `<numeric>:133:38: error: overflow in constant expression`.
  Apple Clang 21 and Clang 23: `__numeric/gcd_lcm.h:42:14: note: value 2147483648 is outside the
  range of representable values of type 'int'`.
- gcc-ubsan: `<numeric>:133:38: runtime error: negation of -2147483648 cannot be represented in type
  'int'` (and `'long long int'` for `i64`). clang-ubsan and clang-fuzz: the same report at
  `__numeric/gcd_lcm.h:42:14`.
- gcc-O0, rows 1 to 5 and 9: `<numeric>:131: [...] std::__detail::__abs_r(_Tp) [...]: Assertion
  '__val != __gnu_cxx::__int_traits<_Res>::__min' failed.`, then SIGABRT. Rows 6 to 8:
  `<numeric>:213: [...] std::lcm(_Mn, _Nn) [...]: Assertion '!__overflow' failed.`, then SIGABRT.
  libstdc++ 16 defines `_GLIBCXX_ASSERTIONS` itself (`bits/c++config.h`) when the translation unit
  is compiled without optimization, and not at `-O2` (checked with `-dM -E -include numeric`).

Controls: `gcd(i32{-12}, i32{18})`, `lcm(u32{4}, u32{6})`, `gcd(i32{MIN + 1}, i32{6})` and
`gcd(i64{MIN + 1}, i64{6})` are constant expressions and return 6, 12, 1 at runtime in every config.
`gcd(i128{MIN}, i128{6})` and `lcm(i128{MIN}, i128{0})` (Boost.Int128 functions) are constant
expressions and return 2 and 0. Row 10 shows that the 128-bit forms have no abort and no sanitizer
report, but return a value for a result that does not fit (the reproducer prints the high 64 bits
of the `u128` result, 1, and the sign of the `i128` result, -1).

## Reproduce
review/findings/L04-F3-01/run.sh

(`run.sh` first builds `repro.cpp` with `-DSN_CONSTANT_SIDE`, one `constexpr` initializer of
`gcd(i32{MIN}, i32{6})`, and prints the compiler's reason for rejecting it. It then builds and runs
`repro.cpp` without the macro: the constant-evaluation probes of
rows 1, 2, 3 and 5, and every row with runtime operands in a forked child, so that an abort or a
sanitizer report ends the child only. The reproducer calls `gcd` and `lcm` and performs no
undefined operation of its own.)
