---
id: L08-F1-01
lane: L08
framing: F4
title: With GCC 16 and -std=c++26 on x86-64 (the std::simd backend) including boost/safe_numbers/simd.hpp is a compile error ('raw_lanes' was not declared in this scope), so the documented std::simd backend cannot be built
contract: C.SIMD.BACKEND.1
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2]   # step 2 of run.sh: Docker image gcc:16 (linux/amd64, GCC 16.2.0), -std=c++26; this is harness config gcc16-cxx26, n/a on the arm64 host
upstream: none
---
## Expected (per contract)

C.SIMD.BACKEND.1 (Status DOC, doc/modules/ROOT/pages/simd.adoc:45-76): there are two backends, and
"Both backends run the same safe number logic, and the interface is identical" (simd.adoc:62).
The backend table (simd.adoc:51-53) says the `std::simd` backend is "Selected when: The standard
library provides `<simd>`: today GCC 16 libstdc++ with `-std=c++26` on x86 (SSE2 or later)", and
simd.adoc:69 describes its code generation on "GCC 16, x86-64, `-O2`". The oracle of the clause is
the differential between the backends, which needs a translation unit that includes
`<boost/safe_numbers/simd.hpp>` to compile in that configuration (C.SIMD.TYPES.1, oracle
"TU compiles").

`test/Jamfile:307-309` states the same expectation: "the gcc-16 C++26 job covers both the
std::simd backend and the fallback".

So on x86-64 with GCC 16 and `-std=c++26`, a TU that includes `<boost/safe_numbers/simd.hpp>`
and uses `simd::vec<u32, 4>` and `simd::vec<i32, 4>` must compile, define
`BOOST_SAFE_NUMBERS_HAS_STD_SIMD`, and give lane `i` equal to the scalar operation.

## Observed

GCC 16.2.0 (release), x86-64, `-std=c++26`, any optimization level, default warning flags or `-w`.
The include alone is a hard error, before any use of `simd::vec`:

```
include/boost/safe_numbers/detail/simd/signed_ops.hpp: In function 'constexpr auto
  boost::safe_numbers::detail::simd_impl::scalar_signed_result(storage_t<B, N>&,
  const std::array<bool, static_cast<long unsigned int>(N)>&,
  const std::array<bool, static_cast<long unsigned int>(N)>&)':
include/boost/safe_numbers/detail/simd/signed_ops.hpp:78:50: error: 'raw_lanes' was not declared
  in this scope; did you mean 'sub_lanes'? [-Wtemplate-body]
   78 |     return signed_kernel_result{value, mask_type{raw_lanes, error_lanes}, mask_type{raw_lanes, toward_min_lanes}};
```

Facts about the cause, from the headers:

- `raw_lanes` (and `raw_lanes_t`) are declared only in `detail/simd/array_backend.hpp:60-62`,
  inside `#ifndef BOOST_SAFE_NUMBERS_HAS_STD_SIMD` (array_backend.hpp:10-595).
- `scalar_signed_result` (signed_ops.hpp:62-79) is defined on every backend. It names `raw_lanes`
  as a non-dependent expression, so the name is looked up when the template is defined, where no
  declaration exists on this backend. GCC 16 reports that at the definition (the diagnostic is
  tagged `-Wtemplate-body`, which is on by default and is an error).
- The function is used only when `BOOST_SAFE_NUMBERS_SIMD_SIGNED_SCALAR` is 1 (MSVC x86), but it is
  parsed everywhere.

Other observations in the same container:

- `-std=c++23` or `-DBOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND` with `-std=c++26`: compiles,
  prints `backend: array`.
- `-std=c++26 -Wno-template-body`: compiles, prints `backend: std::simd`, exit status 0. That
  flag is not mentioned in simd.adoc (the page documents only `-Wno-psabi`, simd.adoc:78-79).
- Every harness config on the arm64 host passes (array backend): `clang-O2`, `simd-array`, and
  step 1 of `gcc-O0` and `gcc-O2`.

## Reproduce
review/findings/L08-F1-01/run.sh

`run.sh gcc-O2` and `run.sh gcc-O0` exit 1. Step 1 builds and runs `repro.cpp` on the host through
`sn-cxx` (passes, array backend). Step 2 builds the same file with
`g++ -std=c++26 <-O2 | -O0 -g> -ffp-contract=off -w -I include -I $BOOST_ROOT` in the local Docker
image `gcc:16` (linux/amd64, `--network none`, `--pull=never`, tree mounted read-only), because no
host config can select the std::simd backend (review/harness/ENV.md, config `gcc16-cxx26`). The
violation is the build failure on the `'raw_lanes' was not declared in this scope` diagnostic. The
other configs run step 1 only and exit 0. Without Docker or the image the script exits 2.

Direct command, from the repo root (`R` is the Boost root):

```
docker run --rm --pull=never --network none --platform linux/amd64 -v "$R":"$R":ro -w "$R/libs/safe_numbers" gcc:16 \
  sh -c "g++ -std=c++26 -O2 -I include -I $R review/findings/L08-F1-01/repro.cpp -o /tmp/repro && /tmp/repro"
```
