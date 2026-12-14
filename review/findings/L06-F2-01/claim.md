---
id: L06-F2-01
lane: L06
framing: F2
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, a shift (on Clang also a subtraction, multiplication or signed addition) of runtime values is a build error when the domain of a bounded type proves that it would fail, even in a program that never executes it, although runtime values are never to be diagnosed
contract: C.CA.EXEMPT.1
class: diagnostics
proposed-severity: S3
configs-observed: [gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O2, clang-ubsan, clang-asan]
upstream: none
related: L05-F2-01
---
## Expected (per contract)

C.CA.EXEMPT.1 (DOC): "No diagnostic for: [...] operands that are not compile-time constants".
C.CA.DIAG.1 applies to "integer operations with compile-time-constant operands" and lists what "a
constant operand" must do to be diagnosed.

`doc/modules/ROOT/pages/compile_time_checks.adoc`:

- :14 "When an operand is a compile-time constant that provably violates a precondition, [...] the
  compiler stops the build".
- :15 "When the operands are ordinary runtime values the check is transparent: it compiles to
  nothing and has no effect on the generated code."
- :18 the mechanism is active "only for values the optimizer can prove are constant".
- :91 "*Constant operands only.* Runtime values are never diagnosed; they take the normal runtime
  path."
- :96 (CAUTION) "Because the check fires on any provably constant violation, code that deliberately
  exercises a runtime error path with constant operands will fail to build", and :98 "Use runtime
  (non-constant) operands in such code".

Every one of these sentences ties the diagnostic to a constant operand or to a value that is
provably constant. In cases 1, 2, 3 and 9 below no operand value is provable: the shift count is a
runtime value with 11 possible values (`[40, 50]`), and the shifted value is unknown. Only the
truth of the failure condition is provable, from the range. That is not a "constant operand" (:14,
:91), not a "value the optimizer can prove constant" (:18) and not "constant operands" (:96).

C.BOUNDED.ASSUME.1 (DOC): the domain assumption made by a conversion out of a bounded type "is a
runtime optimization only: it must never change observable behavior".

C.CA.NOCHANGE.1 (DOC): the feature "never changes program behavior".

So a translation unit in which every operand of a shift is a runtime value must build with the
macro defined, and the shift must throw `std::overflow_error` at runtime when it is executed past
the type width (C.UINT.SHL.1, C.UINT.SHR.1).

## Observed

`repro.cpp` holds nine cases (`SN_CASE` 1 to 9). Every operand goes through `sn::opaque`, so
none is a compile-time constant. Without the macro every case builds in every config; in cases 1
to 8 the operation throws at runtime, and in case 9 the shift is never executed and the program
computes 7 with no error. `run.sh` builds every case twice in every config: once with
`-UBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT` (the control) and once with
`-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT`, so a row such as gcc-O2 is that config plus the macro,
not the plain config. With the macro defined:

| case | operation (all operands runtime) | GCC 16 `-O2` | Apple Clang 21 `-O2` |
|---|---|---|---|
| 1 | `x << static_cast<u32>(count)`, `count` a `bounded_uint<40U, 50U>` | build error "unsigned left shift past type width" | build error, same text |
| 2 | `x >> static_cast<u32>(count)`, same `count` | build error "unsigned right shift past type width" | build error, same text |
| 3 | `static_cast<u32>(value) << count`, `value` a `bounded_uint<0x80000000U, 0xFFFFFFFFU>`, `count` a runtime `u32` | build error "unsigned left shift past type width" | build error, same text |
| 4 | `a + a`, `a` a `bounded_uint<4000000000U, 4100000000U>` converted to `u32` | builds, throws at runtime | builds, throws at runtime |
| 5 | `a - b`, `a` in `[0, 10]`, `b` in `[20, 30]`, as `u32` | builds, throws at runtime | link error: undefined `_compile_assert_fail_2` |
| 6 | `a * a`, `a` a `bounded_uint<70000U, 80000U>` converted to `u32` | builds, throws at runtime | link error: undefined `_compile_assert_fail_4` |
| 7 | `a + a`, `a` a `bounded_int<2000000000, 2100000000>` converted to `i32` | builds, throws at runtime | link error: undefined `_compile_assert_fail_12` |
| 8 | `a - b`, `a` as in 7, `b` a `bounded_int<-2100000000, -2000000000>`, as `i32` | builds, throws at runtime | link error: undefined `_compile_assert_fail_14` |
| 9 | `do_shift ? x << static_cast<u32>(count) : x` in a function called with `do_shift == false`, `count` a `bounded_uint<40U, 50U>` | build error "unsigned left shift past type width" | build error, same text |

GCC diagnostic for case 1:
`compile_assert.hpp:133:19: error: call to 'boost::safe_numbers::detail::_compile_assert_fail_10'
declared with attribute error: unsigned left shift past type width`.

Per config (matrix): `VIOLATION` in gcc-O2, gcc-ubsan, gcc-ca, simd-array (cases 1, 2, 3, 9), in
clang-O2 (cases 1, 2, 3, 5, 6, 7, 8, 9), in clang-asan (cases 1, 2, 3, 6, 7, 8, 9) and in
clang-ubsan (cases 1, 2, 5, 6, 9, all reported as link errors).
Other levels, each failure checked by its `_compile_assert_fail_N` diagnostic: cases 1, 2, 3 and 9
also stop the build at `-O1`, `-O3` and `-Os` with GCC 16 and at `-O1` and `-O3` with Apple Clang 21
(at `-Os` only case 2 stops; cases 1, 3 and 9 build).
The unoptimized configs gcc-O0 and clang-O0 pass (the checks are inert there, C.CA.SCOPE.1).
clang-fuzz (Clang 23, `-O1` with ASan and UBSan) passes, also with `-O2` appended. That is an
effect of the sanitizers, not of the compiler version. The same Clang 23, cases 1 and 9, flags
appended to the clang-fuzz config:

| flags | result |
|---|---|
| `-O1 -fno-sanitize=address,undefined` (no sanitizer) | build error "unsigned left shift past type width" |
| `-O1 -fno-sanitize=undefined` (ASan only) | build error, same text |
| `-O2 -fno-sanitize=undefined` (ASan only) | build error, same text |
| `-O2 -fno-sanitize=address` (UBSan only) | build error (case 1 as a link error against `_compile_assert_fail_10`) |
| `-O1 -fno-sanitize=address` (UBSan only) | builds |
| `-O1` and `-O2` with both sanitizers | builds |

Cause. The conversion out of the bounded type runs `assume_domain()`
(`include/boost/safe_numbers/bounded_integers.hpp:93-121`), which gives the optimizer the range
`[Min, Max]` of a value it does not otherwise know. The shift checks are written as
`BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(!overflowed, "...")` with no operand named
(`include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:2257`, `:2383`), so the guard is
`__builtin_constant_p(!overflowed)` (`detail/compile_assert.hpp:123`): it asks whether the
condition is constant, not whether an operand is. With the count known to lie in `[40, 50]` the
condition `raw_rhs >= 32` folds to true and the error function is called, although both operands
are unknown at compile time. The subtraction, multiplication and signed checks use the same
condition-only guard (`unsigned_integer_basis.hpp:1225`, `:1245`, `:1560`, `:1580`;
`detail/signed_integer_basis.hpp:738`, `:760`, `:1367`, `:1389`); Clang folds the overflow builtins
from the ranges as well (cases 5 to 8), GCC 16 does not. The unsigned addition check names its
operands (`:696`, `:718`: `..., lhs_basis, rhs_basis`), and case 4 shows that this form behaves as
documented on both compilers.

The bounded type is what makes this reachable with no comparison in user code: the range comes
from `assume_domain()` alone.

Relation to L05-F2-01. That finding shows a build error for a runtime operand inside a block
dominated by an equality test with the failing value (`if (count == u32{32U}) { x << count; }`).
There the operand is a constant on the diagnosed path, and guards that name their operand fire as
well (its case 1, `signed_integer_basis.hpp:2229`). Here the operand is not a constant on any path
and user code holds no comparison; only the guards that test the condition alone fire, and the one
guard among these cases that names its operands (unsigned addition, case 4) stays silent on both
compilers. Outside
this reproducer, a scratch probe (gcc-ca only) shows the same build error for a plain `u32` count
after a range test (`if (c >= u32{40U}) { x << c; }`), so a range from any source reaches the
condition-only guards.

Scope of the harm: the diagnosed operation would throw every time it is executed, so no program
that completes such an operation is rejected. What is rejected is (a) a program that never
executes the operation, because it sits on a path that is not taken at runtime (case 9: without
the macro the program runs to completion, computes 7 and reports no error), and (b) code that
catches the exception on purpose, including a test that follows the documented advice to use
runtime operands (compile_time_checks.adoc:98), for example
`BOOST_TEST_THROWS(x << static_cast<u32>(count), std::overflow_error)` with a runtime `count` of
type `bounded_uint<40U, 50U>` (cases 1 to 3).

## Reproduce
review/findings/L06-F2-01/run.sh
