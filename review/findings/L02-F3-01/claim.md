---
id: L02-F3-01
lane: L02
framing: F4
title: With Clang 18 on Linux aarch64 (default runtime, libgcc) a program that multiplies two i128 values does not link (undefined reference to __muloti4 from the signed 128-bit fast path), and with Clang 18 on s390x neither i128 nor u128 multiplication compiles, although both targets and "Clang 13 and later" are listed as supported
contract: SPEC-GAP
class: api
proposed-severity: S3
configs-observed: [linux-aarch64 clang-O0, linux-aarch64 clang-O2, linux-aarch64 clang-ubsan, linux-aarch64 clang-asan, linux-aarch64 clang-fuzz]
upstream: none
---
## Expected (per contract)

`SPEC-GAP`: no contract clause covers which toolchains must build the library (CONTRACT section 19
maps overview.adoc to no clause). The nearest doc lines are doc/modules/ROOT/pages/overview.adoc:38-42:
"Boost.SafeNumbers is tested natively on Ubuntu (x86_64, x86_32, s390x, aarch64, ARM32v7), macOS
(x86_64, and Apple Silicon), and Windows (x86_64, x86_32, and ARM64); as well as emulated PPC64LE
using QEMU with the following compilers: GCC 11 and later, Clang 13 and later, [...]".

The library states its own intent for this exact dependency at
include/boost/safe_numbers/detail/signed_integer_basis.hpp:1601-1603: "clang lowers signed
__builtin_mul_overflow on __int128 to __muloti4 (compiler-rt only), which is missing when linking
libgcc on clang-13. Limit the fast path to GCC and clang >= 14; everything else uses
signed_no_intrin_mul for int128.", and at :1945-1946: "Route int128 through the intrin path only
where the signed 128-bit fast path links (GCC, clang >= 14); elsewhere it uses no_intrin."

C.SINT.MUL.1 and C.SINT.TABLE.1 define what `i128 * i128` returns and throws (C.UINT.MUL.1 for
`u128`); they presuppose that the program builds.

So a program that multiplies two `i128` (or two `u128`) values must compile, link and return the
exact product with a listed compiler on a listed target, without an extra runtime library.

## Observed

Scope of the evidence: **on the review host (darwin-arm64) every config passes.** Apple clang 21,
Homebrew clang 23 and GCC 16 expand the 128-bit `__builtin_mul_overflow` inline, so no harness
config of that host shows the failure (`sn-matrix review/findings/L02-F3-01/run.sh`: pass in
gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan,
clang-fuzz).

The failure was observed with the review harness set up inside the local image
`clion/ubuntu-arm64/cpp-env:1.0` (Ubuntu 24.04.1 LTS, aarch64, g++ 13.3.0, Ubuntu clang 18.1.3,
the default compilers of that release; run natively on the Apple Silicon host). The harness's own
`sn-setup` detects both compilers there and reports every config `ok`. `sn-matrix` on this finding:

| config (linux-aarch64) | result |
|---|---|
| gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array (g++ 13.3.0) | pass |
| clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz (Ubuntu clang 18.1.3) | VIOLATION: the reproducer does not link |

Diagnostic at `-O0` (direct build, `clang++ -std=c++20 -O0`):

    /usr/bin/ld: /tmp/repro-ea4831.o: in function `boost::safe_numbers::detail::impl::signed_intrin_mul(boost::int128::int128, boost::int128::int128, boost::int128::int128&)':
    repro.cpp:(...): undefined reference to `__muloti4'
    clang++: error: linker command failed with exit code 1 (use -v to see invocation)

At `-O2` the same undefined reference is reported from `main` (the helper is inlined).

Code path (include/boost/safe_numbers/detail/signed_integer_basis.hpp):

- `:1604-1606` defines `BOOST_SAFE_NUMBERS_HAS_INT128_SIGNED_INTRIN_MUL` for every Clang with
  `__clang_major__ >= 14` (and for GCC) when the builtin `__int128` is available.
- `:1621-1637`: `signed_intrin_mul(int128, int128, int128&)` calls `__builtin_mul_overflow` on
  `__int128_t`.
- `:1943-1955`: the primary `signed_mul_helper` calls it at runtime for `i128`.

The reproducer uses `operator*` on `i128`, `sat_i128`, `strict_i128` and a handler type, and
`saturating_mul`. `checked_mul` and `overflowing_mul` of `i128` call `signed_no_intrin_mul`
(`:2014`, `:2038`) and link and run there (control `-DSN_CONTROL_CHECKED` below).

Observed separately, not part of the reproducer (one small program per form, `clang++ -O2` on the
same image): `operator*`, `operator*=`, `saturating_mul`, `strict_mul` and
`mul<overflow_policy::saturate>` on `i128` each fail to link with the same undefined reference.

Controls on the same image (the first five through `run.sh clang-O2` with `SN_REPRO_FLAGS`, the
last is the GCC rows of the matrix above):

| build | result |
|---|---|
| `-DSN_CONTROL_U128` (only `u128 * u128`) | links, exact results |
| `-DSN_CONTROL_I64` (only `i64 * i64`) | links, exact results |
| `-DSN_CONTROL_CHECKED` (only `checked_mul` and `overflowing_mul` on `i128`) | links, exact results |
| default program with `-rtlib=compiler-rt` | links, exact results |
| default program with `-DBOOST_INT128_NO_BUILTIN_INT128` | links, exact results |
| default program with g++ 13.3.0 | links, exact results |

Compiler dependence, observed separately and not part of the reproducer, on the bare function

    echo 'int f(__int128 a, __int128 b, __int128* r){ return __builtin_mul_overflow(a,b,r);}' | clang -O2 -S -x c - -o - | grep muloti4

Ubuntu clang 18.1.3 on aarch64 emits `bl __muloti4` (at `-O0` too). On the review host, Apple
clang 21 and Homebrew clang 23 emit no such call with `-target aarch64-linux-gnu`,
arm64-apple-darwin, x86_64-linux-gnu, s390x-linux-gnu, powerpc64le-linux-gnu or riscv64-linux-gnu.
The libgcc of the aarch64 image exports `__multi3`, `__udivti3`, `__divti3` and the other 128-bit
helpers the library's objects reference, and no `__muloti4` (`nm` on `libgcc.a` and
`libgcc_s.so.1`). Clang 18.1.3 is the only Clang version run on Linux aarch64; no claim is made
about Clang 14 to 17 or 19 and 20 there.

Other targets, direct builds of this finding's `repro.cpp` with the image's compilers
(`<compiler> -std=c++20 <flags> -I include -I "$BOOST_ROOT" repro.cpp`; emulated, not harness
configs). The columns are the default program, `-DSN_CONTROL_U128` and `-DSN_CONTROL_I64`:

| target, compiler (image) | `i128 * i128` program | `u128 * u128` only | `i64 * i64` only |
|---|---|---|---|
| s390x, Ubuntu clang 18.1.3 (`clion/ubuntu-x390x/cpp-env:1.0`, Ubuntu 24.04.1), `-O0` and `-O2` | does not compile: `fatal error: error in backend: Unsupported library call operation!` | does not compile, same error | builds and runs (`-O2`) |
| s390x, same compiler, `-O2 -DBOOST_INT128_NO_BUILTIN_INT128` | builds and runs | (not run) | (not run) |
| s390x, g++ 13.3.0, `-O2` | builds and runs | (not run) | (not run) |
| ppc64le, Ubuntu clang 18.1.3 and g++ 13.3.0 (`clion/ubuntu-ppc64le/cpp-env:1.0`), `-O2` | builds and runs | (not run) | (not run) |
| x86-64, Ubuntu clang 18.1.3 (`clion/ubuntu-x64/cpp-env:1.0`, Ubuntu 24.04.1), `-O0` and `-O2` | builds and runs | (not run) | (not run) |
| x86-64, Ubuntu clang 20.1.2 (`clion/ubuntu-x64/cpp-env:1.2`), `-O0` and `-O2` | builds and runs | (not run) | (not run) |

On s390x the unsigned form fails as well: `unsigned_intrin_mul(uint128, uint128, uint128&)`
(include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:1387-1396) calls
`__builtin_mul_overflow` on `__uint128_t` for every compiler that has the builtin, with no Clang
or target condition (`:1545-1547`). Observed separately in the s390x image: the bare function
above, and its `unsigned __int128` twin, end in the same backend error with `clang -O0` and
`clang -O2`, while the `long long` and `unsigned long long` twins compile. The error comes from
the compiler's backend, so these rows are a compiler defect that the library's two 128-bit fast
paths run into; Boost.Int128 itself avoids the builtin 128-bit multiplication on s390x
(`boost/int128/detail/int128_imp.hpp:2073`, `:2160`).

Repository CI, for context: the only Linux ARM64 and S390x jobs of `.drone.jsonnet` (:105-131,
"Linux 22.04 GCC 11 ARM64", "Linux 24.04 GCC 13 ARM64", "Linux 22.04 GCC 11 S390x",
"Linux 24.04 GCC 13 S390x") use the GCC toolset, so no job there pairs Clang with either target.

## Reproduce

On the review host (all configs pass, see above; `run.sh` defaults to gcc-O2 as PLAN 10.2 asks,
and the failing configs are the clang ones of a Linux aarch64 harness host):

    review/findings/L02-F3-01/run.sh
    review/harness/bin/sn-matrix review/findings/L02-F3-01/run.sh

Through the harness on Linux aarch64 (local image, no network, Boost tree mounted read-only; the
harness and this finding are copied to `/tmp` inside the container, where `sn-setup` and
`sn-matrix` run). From the repo root:

    sh review/findings/L02-F3-01/linux-aarch64.sh

which runs (with `root` the Boost superproject and `repo` this repository):

    docker run --rm --network none -v "$root":"$root":ro clion/ubuntu-arm64/cpp-env:1.0 bash -lc "
      mkdir -p /tmp/sn/review/findings && cd /tmp/sn &&
      ln -s $repo/include include &&
      cp -r $repo/review/harness review/harness &&
      cp -r $repo/review/findings/L02-F3-01 review/findings/L02-F3-01 &&
      export BOOST_ROOT=$root &&
      sh review/harness/bin/sn-setup > /tmp/setup.log 2>&1 &&
      sh review/harness/bin/sn-matrix review/findings/L02-F3-01/run.sh"

followed by the five controls (`SN_REPRO_FLAGS=<flag> sh review/findings/L02-F3-01/run.sh clang-O2`).
Any Ubuntu 24.04 aarch64 environment with its packaged `clang` gives the same toolchain, for
example the image of `review/container/Dockerfile` built on an arm64 host.

Minimal check without the harness, inside such an environment, from the repo root:

    clang++ -std=c++20 -O2 -I include -I "$BOOST_ROOT" review/findings/L02-F3-01/repro.cpp -o /tmp/repro

Expected per the docs: the command succeeds and `/tmp/repro` prints
"ok: i128 multiplication builds and returns the exact results". Observed with Ubuntu clang 18.1.3
on aarch64: `undefined reference to '__muloti4'`. The same command with `g++` builds and prints
the ok line. On s390x (`clion/ubuntu-x390x/cpp-env:1.0`) the same `clang++` command, and the one
with `-DSN_CONTROL_U128` added, end in the backend error quoted above.
