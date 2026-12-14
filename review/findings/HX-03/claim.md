---
id: HX-03
lane: L10
framing: F4
title: The arithmetic operators do not compile with exceptions disabled (-fno-exceptions)
contract: SPEC-GAP
class: api
proposed-severity: S3
configs-observed: [gcc-noexcept, gcc-O2 + -fno-exceptions, clang-O2 + -fno-exceptions]
upstream: none
---
## Expected (per contract)

SPEC-GAP. CONTRACT.md has no clause about builds with exceptions disabled. The sources that
come closest:

- `doc/proposal/proposal.adoc:46-47` (the library proposal, not a published doc page): "The first
  option is to allow for `-fno-exceptions` environments. To do this we will internally use
  `boost.throw_exception` which already has well-defined results depending on the mode of operations".
- `include/boost/safe_numbers/detail/throw_exception.hpp` routes every runtime error through
  `boost::throw_exception`, which Boost.ThrowException supports under `BOOST_NO_EXCEPTIONS` with a
  user-supplied handler.
- PLAN 6.2 item 1 lists the `gcc-noexcept` config (`-fno-exceptions` with an aborting
  `boost::throw_exception`) as a config the review runs in.

No CI job builds without exceptions: `.drone.jsonnet`, `.github/` and `test/Jamfile` contain no
`-fno-exceptions` or `exception-handling=off`.

## Observed

With exceptions disabled, a TU that uses `u8 + u8`, `sat_u8 + sat_u8`, `i32 * i32` or `f64 / f64`
fails to compile on GCC 16 ("exception handling disabled, use '-fexceptions' to enable") and on
Apple Clang 21 ("cannot use 'throw' with exceptions disabled"). The rejected expressions are the
raw `throw std::...(...)` statements in the `std::is_constant_evaluated()` branches, for example
`include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:631` and `:864`. There are 233 raw
`throw std::` expressions across `unsigned_integer_basis.hpp`, `signed_integer_basis.hpp`,
`float_basis.hpp`, `bounded_integers.hpp`, `bounded_floats.hpp`, `unsigned_integers.hpp`,
`signed_integers.hpp` and `detail/simd/*_ops.hpp`.

The saturating operator fails as well, although it never throws on overflow at runtime.
Conversions (`static_cast<std::uint8_t>(u16)`), comparisons and `checked_add` do compile.

## Reproduce

review/findings/HX-03/run.sh (config `gcc-noexcept`; for any other config, `run.sh` adds
`-fno-exceptions` and `review/harness/oracle/noexcept_support.cpp`)
