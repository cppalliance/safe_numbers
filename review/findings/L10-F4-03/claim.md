---
id: L10-F4-03
lane: L10
framing: F4
title: The boost::random::uniform_int_distribution specialization for safe integers has no result_type, input_type or param_type::distribution_type, so boost::random::variate_generator and any code that names Dist::result_type do not compile with it, although they compile with the Boost distribution of the underlying type
contract: SPEC-GAP
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

No clause names the nested types, so this is filed as SPEC-GAP. The closest statements:

- doc/modules/ROOT/pages/random.adoc:13: "The library provides a `boost::random::uniform_int_distribution`
  specialization for all safe integer types, enabling uniform random number generation that returns
  safe integers directly."
- C.UTIL.RANDOM.1 (DOC): "`min max a b param reset`, `==`, `!=` and stream I/O behave as for the Boost
  distribution."

The class is a specialization of `boost::random::uniform_int_distribution<IntType>`. The primary
template declares `input_type`, `result_type` and `param_type::distribution_type`
(`boost/random/uniform_int_distribution.hpp:264`, `:265`, `:271`). `result_type` and `param_type` are
what the random distribution requirements of Boost.Random and of the C++ standard
([rand.req.dist]: `D::result_type`, `D::param_type`, `P::distribution_type`) ask of a distribution,
and `boost::random::variate_generator` reads `Distribution::result_type`
(`boost/random/variate_generator.hpp:59`). A user who replaces
`uniform_int_distribution<std::uint32_t>` with `uniform_int_distribution<u32>` in code that
compiles today therefore expects it to keep compiling.

The synopsis of random.adoc:28-93 does not list the three nested types either, so the docs and
the code agree with each other; the gap is between the specialization and the template it
specializes.

## Observed

Each row is a separate build of `repro.cpp` (`-DSN_FORM=n`). Every one of them is rejected, in all
ten configs, because the nested type does not exist.

| form | use | diagnostic (GCC 16) |
|---|---|---|
| 1 | `uniform_int_distribution<u32>::result_type` | `'result_type' is not a member of` the specialization |
| 2 | `uniform_int_distribution<u32>::input_type` | `'input_type' is not a member of` the specialization |
| 3 | `uniform_int_distribution<u32>::param_type::distribution_type` | `'distribution_type' is not a member of` `param_type` |
| 4 | `boost::random::variate_generator<std::mt19937&, uniform_int_distribution<u32>> gen {rng, d}; gen();` | `no type named 'result_type' in` the specialization (`variate_generator.hpp:59`) |
| 5 | a function template declared `auto draw(Dist&, Engine&) -> typename Dist::result_type`, called with `uniform_int_distribution<i64>` | no matching function: `no type named 'result_type' in` the specialization |
| 6 | form 4 with `uniform_int_distribution<bounded_uint<1U, 6U>>` | `no type named 'result_type' in` the specialization |

Control (form 0), which builds and returns 0 in every config: the same lines with
`boost::random::uniform_int_distribution<std::uint32_t>`: the three nested types exist,
`variate_generator` draws a value in `[1, 6]`, and `draw(d, rng)` compiles.

Cause, for orientation only: `include/boost/safe_numbers/random.hpp:44-173` declares the
specialization and its `param_type` without the three typedefs.

Not part of this claim: stream insertion and extraction of the distribution need
`<boost/safe_numbers/iostream.hpp>` in addition to `random.hpp` (random.adoc:18-23 tells the user to
include the convenience header as well).

## Reproduce
review/findings/L10-F4-03/run.sh
