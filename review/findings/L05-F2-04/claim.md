---
id: L05-F2-04
lane: L05
framing: F2
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT and GCC 16 AddressSanitizer, valid calls such as abs_diff(0_u32, 5_u32) are a build error ("unsigned subtraction underflow"), although the subtraction that would underflow is on the branch the operands do not select
contract: C.CA.EXEMPT.1
class: diagnostics
proposed-severity: S3
configs-observed: [gcc-O2, gcc-ubsan, gcc-ca, simd-array]
upstream: none
related: L05-F2-01
---
## Expected (per contract)

C.CA.EXEMPT.1: with the macro defined there is "No diagnostic for: ... operations that are not
reachable with the constant values (inferred from 'fires only where the operation would otherwise
fail at runtime', :25)". doc/modules/ROOT/pages/compile_time_checks.adoc:25: "The check fires only
where the operation would otherwise fail at runtime (throw or terminate)."

C.UTIL.ABSDIFF.1: `abs_diff(a, b)` "Returns `|a - b|`, computed as `a - b` when `a >= b` and `b - a`
otherwise. ... For unsigned non-bounded types it never errors."
(doc/modules/ROOT/pages/integer_utilities.adoc:267: "`abs_diff` always returns the non-negative
distance between the two values.")

So `abs_diff(0_u32, 5_u32)` must build with the macro defined, in every optimized build mode, and
return 5. The same holds for a user function with the same body,
`a > b ? a - b : b - a`.

## Observed

`run.sh` adds `-fsanitize=address` to the config. GCC 16.2 (darwin-arm64), `-O1`, `-O2` and `-O3`:

| Call (all valid) | macro off, ASan | macro on, no ASan | macro on, ASan |
|---|---|---|---|
| `abs_diff(0_u32, 5_u32)` | returns 5 | returns 5 | build error |
| `abs_diff(std::numeric_limits<u8>::min(), std::numeric_limits<u8>::max())` | returns 255 | returns 255 | build error |
| user function `distance(0_u64, 7_u64)` with body `a > b ? a - b : b - a` | returns 7 | returns 7 | build error |
| `abs_diff(std::numeric_limits<strict_u16>::min(), std::numeric_limits<strict_u16>::max())` | returns 65535 | returns 65535 | build error |

The error is
`error: call to 'boost::safe_numbers::detail::_compile_assert_fail_2' declared with attribute error: unsigned subtraction underflow`,
reported in `sub_helper<...>::apply`, "inlined from ... `abs_diff(T, T)` at
include/boost/safe_numbers/integer_utilities.hpp:169:22", which is the `a - b` arm of
`return a > b ? a - b : b - a;`. With the operands of the table that arm is not executed.

Scope of the observation:

- The operands are constants that reach the call as the result of a function call (a literal
  operator, `numeric_limits<T>::max()`). The same calls with brace-initialized operands
  (`abs_diff(u32{0U}, u32{5U})`) build.
- With `-fno-sanitize-address-use-after-scope` added, the calls build.
- A division guarded by `!=` in the same style (`count != u32{0U} ? total / count : u32{0U}` with
  `(100_u32, 0_u32)`) builds; the failing shape is the one whose guard is a relational comparison.
- Apple Clang 21 with `-fsanitize=address` builds all four calls (clang-asan, clang-fuzz, and
  clang-O2 plus the flag).
- GCC 13.3 (Ubuntu 24.04 arm64) and GCC 14.2 (Ubuntu x86-64) with `-O2 -fsanitize=address`, in
  local containers outside `sn-matrix`, build the first three calls. On this evidence the defect
  needs GCC 16 (or GCC on this host); no other GCC 16 was available.
- At `-O0` the checks are inert and everything builds.

The library's own CI runs GCC with AddressSanitizer (`.drone.jsonnet:201`, `:208`), and
compile_time_checks.adoc:99 names "a curated CI job" as an intended place for the feature.

## Reproduce
review/findings/L05-F2-04/run.sh

(For each call `run.sh` builds two controls, macro off with ASan and macro on without the added
flag, which must build and return 0 (exit 2 otherwise), and then the macro with
`-fsanitize=address`. A build stopped by `_compile_assert_fail` is reported as the violation.)
