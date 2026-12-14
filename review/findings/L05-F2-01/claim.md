---
id: L05-F2-01
lane: L05
framing: F2
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, an operation on runtime operands is a build error when a comparison of the operand with the failing value dominates it (if (den == i32{0}) { num / den; }), although runtime values are documented as never diagnosed
contract: C.CA.EXEMPT.1
class: diagnostics
proposed-severity: S3
configs-observed: [gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.CA.EXEMPT.1: with the macro defined there is "No diagnostic for: ... operands that are not
compile-time constants". The doc lines behind it (doc/modules/ROOT/pages/compile_time_checks.adoc):

- :15 "When the operands are ordinary runtime values the check is transparent: it compiles to
  nothing and has no effect on the generated code."
- :71 `u32 ok(u32 a, u32 b) { return a / b; }  // fine: runtime operands, no check emitted`
- :91 "*Constant operands only.* Runtime values are never diagnosed; they take the normal runtime
  path."
- :94-98 (CAUTION, about tests that exercise an error path): "Use runtime (non-constant) operands in
  such code".
- :18 describes the mechanism as active "only for values the optimizer can prove are constant",
  and :25 says the check "fires only where the operation would otherwise fail at runtime". Both
  hold in the cases below; the sentences above do not.

C.CA.NOCHANGE.1: the feature "never changes program behavior" (:88); the runtime checks always apply.

C.SINT.DIV.1, C.UINT.DIV.1, C.UINT.SUB.1, C.UINT.SHL.2: with the default types a zero divisor throws
`std::domain_error`, `MIN / -1` throws `std::overflow_error`, `0U - 1U` throws
`std::underflow_error`, a left shift by the width throws `std::overflow_error`. A program may catch
these exceptions.

So a program whose operands are all runtime values must build with the macro defined and behave
as it does without it.

## Observed

`repro.cpp` has six cases. Every operand is a runtime value: it is read through `sn::opaque`, and
reaches the operation through a `noinline` function parameter or a `std::vector`. Each case is the
table-driven form of a test of the documented exception, for example:

```cpp
for (const auto raw : divisors)          // std::vector<std::int32_t>, filled at runtime
{
    const i32 den {raw};
    if (den == i32 {0})
    {
        try { static_cast<void>(num / den); } catch (const std::domain_error&) { ++g_seen; }
    }
    else { static_cast<void>(num / den); }
}
```

Without the macro the program builds in every config and returns 0: all six exceptions are thrown
and caught. With `-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT` and optimization the build stops:

| Case | Operation | GCC 16.2 `-O2` and `-O3` | Apple Clang 21 `-O2` |
|---|---|---|---|
| 1 | `num / den` inside `if (den == i32{0})` | error: "signed division by zero" | link error, undefined `_compile_assert_fail_18` |
| 2 | `num % den` inside `if (den == u32{0U})` | error: "unsigned modulo by zero" | link error, undefined `_compile_assert_fail_8` |
| 3 | `x - u32{1U}` inside `if (x == u32{0U})` | error: "unsigned subtraction underflow" | link error, undefined `_compile_assert_fail_2` |
| 4 | `a / b` inside `if (a == i32{INT32_MIN} && b == i32{-1})` | error: "signed division overflow (min / -1)" | builds, returns 0 |
| 5 | `u32{1U} << count` inside `if (count == u32{32U})` | error: "unsigned left shift past type width" | link error, undefined `_compile_assert_fail_10` |
| 6 | `num % d` after `while (d != i32{0}) { d = d / i32{2}; }` | error: "signed modulo by zero" | link error, undefined `_compile_assert_fail_21` |

The GCC diagnostic has the form
`error: call to 'boost::safe_numbers::detail::impl::_compile_assert_fail_18' declared with attribute error: signed division by zero`.
GCC 16.2 at `-O1` gives the same errors for cases 1, 2, 3, 5 and 6; case 4 builds there.

At `-O0` (gcc-O0, clang-O0), where the checks are inert, every case builds and returns 0.

Not diagnosed in the same shape (observed in scratch probes, not part of the reproducer):
`x + i32{1}` inside `if (x == i32{INT32_MAX})`, and a division that follows the comparison without
being dominated by it (`if (den == i32{0}) { ++count; } return num / den;`).

Mechanism: the checks are guarded by `__builtin_constant_p` of the operand or of the condition
(include/boost/safe_numbers/detail/compile_assert.hpp:123-141; uses at
detail/signed_integer_basis.hpp:2229, :2234, :2524, :2529 and
detail/unsigned_integer_basis.hpp:1225, :1245, :1749, :1933, :2257). Inside a block dominated by
`den == 0` the optimizer replaces `den` by `0` before the builtin is resolved, so the guard is true
for an operand that is not a compile-time constant.

## Reproduce
review/findings/L05-F2-01/run.sh

(`run.sh` first builds and runs the program without the macro as a control (exit 2 if that fails),
then builds each case on its own with the macro defined. A build stopped by `_compile_assert_fail`
is reported as the violation.)
