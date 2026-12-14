# Harness environment

Recorded by `sn-harness` on 2026-12-11. Re-run `review/harness/bin/sn-setup` (from the repo root)
after a toolchain change; it rewrites `review/deps/<host>/env.sh` and `review/deps/<host>/configs.txt`,
which `sn-cxx` and `sn-matrix` read. They never build anything themselves.

## Host

- `darwin-arm64`: Apple Silicon, 16 cores, macOS (Darwin 27.2), little endian, aarch64.
- `/bin/sh` is bash 3.2 in POSIX mode; `/bin/dash` and `/usr/bin/timeout` exist. `sn-setup`, `sn-cxx`,
  `sn-matrix`, `selftest/run.sh`, `fuzz/run.sh` and `constexpr/run.sh` were run under both `/bin/sh`
  and `dash`; `exhaustive/run.sh` ran its full sweeps under `/bin/sh` and a short run under `dash`.
  `sn-matrix` falls back to a POSIX watchdog when no `timeout` command exists (tested).

## Boost tree

- `BOOST_ROOT=/Users/mattborland/Documents/boost`, found by rule 2 (the repo is
  `<boost-root>/libs/safe_numbers`; `$BOOST_ROOT` was unset). The `boost/` header tree is populated.
- Present (commit): config 115e718e, core a90a319, assert af15ced, throw_exception 0924b53,
  charconv aa2bcaf, int128 b00074c, random 2bed229, multiprecision 35c176d0. Nothing was cloned;
  `review/deps/boost-libs/` does not exist.
- Include order used by `sn-cxx`: `-I include -I review/harness [-I review/deps/boost-libs/*/include] -I $BOOST_ROOT`.

## Compilers

| Role | Path | Version | Notes |
|---|---|---|---|
| GCC (`gcc-*`, `simd-array`) | `/opt/homebrew/bin/g++-16` | GCC 16.2.0 | libstdc++; UBSan works |
| Clang (`clang-*`) | `/usr/bin/clang++` | Apple clang 21.0.0 | libc++; the clang the contract probes used |
| Clang for `clang-fuzz` | `/opt/homebrew/opt/llvm/bin/clang++` | Homebrew clang 23.1.7 | has libFuzzer; Apple clang does not |
| not used | `/opt/homebrew/bin/g++-11` | GCC 11.5 | below the GCC 13 floor |
| not used | `/usr/bin/g++` | Apple clang | a GCC is accepted only by its version string |

Overrides for `sn-setup`: `SN_GCC`, `SN_CLANG`, `SN_FUZZ_CLANG`, `BOOST_ROOT`.

## Boost.Charconv builds

`libboost_charconv.a` from `$BOOST_ROOT/libs/charconv/src/*.cpp` (`-std=c++20 -O2 -DBOOST_CHARCONV_SOURCE=1`,
no quadmath), one per toolchain and variant, flags in each directory's `FLAGS` file:

| Directory | Used by |
|---|---|
| `review/deps/darwin-arm64-gcc16/` | gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array |
| `review/deps/darwin-arm64-gcc16-noexcept/` | gcc-noexcept (`-fno-exceptions`) |
| `review/deps/darwin-arm64-appleclang21/` | clang-O0, clang-O2, clang-ubsan |
| `review/deps/darwin-arm64-appleclang21-asan/` | clang-asan (instrumented, so overruns inside Charconv are seen) |
| `review/deps/darwin-arm64-clang23-fuzz/` | clang-fuzz (ASan + UBSan + `fuzzer-no-link`) |

## Configs

Every config adds `-std=c++20 -ffp-contract=off -w -pthread` (C.FLOAT.ENV.1: contraction is off on
both the library side and the oracle side unless a flag after the source turns it back on). The
selftest proves, with an FMA witness, that the default does not fuse in gcc-O2 and clang-O2 and
that `-ffp-contract=fast` after the source does fuse in gcc-O2 on this aarch64 host.

Status `ok` means a probe compiled, linked and ran one runtime operator of each family (`u32 +`,
`i32 *`, `f64 /`, `sat_u8 +`, a `bounded_uint`) and `to_chars`. `limited` means the toolchain works
but the library cannot be fully exercised: `sn-cxx` accepts it, `sn-matrix` runs it only when named.

| Config | Status | Compiler and flags |
|---|---|---|
| `gcc-O0` | ok | GCC `-O0 -g` |
| `gcc-O2` | ok | GCC `-O2` |
| `gcc-ubsan` | ok | GCC `-O2 -g -fsanitize=undefined -fno-sanitize-recover=all`; traps `BOOST_SAFE_NUMBERS_ASSUME` on a forged out-of-domain `bounded_uint` (selftest `ubsan_assume.cpp`) |
| `clang-O0` | ok | Apple clang `-O0 -g` |
| `clang-O2` | ok | Apple clang `-O2` |
| `clang-ubsan` | ok | Apple clang `-O2 -g -fsanitize=undefined -fno-sanitize-recover=all` |
| `clang-asan` | ok | Apple clang `-O1 -g -fno-omit-frame-pointer -fsanitize=address` |
| `gcc-ca` | ok | GCC `-O2 -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT` |
| `gcc-noexcept` | limited | GCC `-O2 -fno-exceptions` + `oracle/noexcept_support.cpp` (prints `EXCEPTION: <what>`, aborts). The library's arithmetic operators do not compile with exceptions disabled (raw `throw` in constant-evaluated branches): finding HX-03. Conversions, comparisons and `checked_*` compile. |
| `simd-array` | ok | GCC `-O2 -DBOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND` |
| `clang-fuzz` | ok | Clang 23 `-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined`, plus `-fsanitize=fuzzer` for a source defining `LLVMFuzzerTestOneInput`, else `fuzzer-no-link` |
| `gcc-m32` | n/a | no 32-bit multilib for GCC on darwin-arm64 |
| `gcc-x87` | n/a | same; x87 does not exist on arm64 |
| `gcc16-cxx26` | n/a | GCC 16 compiles `-std=c++26`, but libstdc++ 16 defines `__glibcxx_simd` only with `__SSE2__` (x86), so `BOOST_SAFE_NUMBERS_HAS_STD_SIMD` stays undefined on arm64 and the std::simd backend cannot be tested here |

Consequences:

- **No exceptions.** `gcc-noexcept` cannot build code that uses `+ - * /` on any type (HX-03), so
  it is skipped by default in `sn-matrix`. Name it to test the parts that compile.
- **SIMD backends.** Every config on this host uses the array backend. The std::simd vs array-backend
  differential (C.SIMD.BACKEND.1, PLAN 2.4) cannot run on this machine; it needs an x86_64 host with
  GCC 16.
- **32-bit and x87.** No `-m32` or x87 run is possible on the host. The local Docker image
  `clion/alpine-i386/cpp-env:1.0` has a native i686 GCC 14.2 (emulated, `FLT_EVAL_METHOD` 0 by
  default). Running `sn-setup` inside it with the repo mounted at the same path is the likely route to
  `gcc-m32` and `gcc-x87` (it would write `review/deps/linux-i686/`). That is untested: it is not wired
  into `sn-cxx` and was not run for this review.
- **`-std=c++26`** with GCC 16 is still possible in any GCC config by passing `-std=c++26` after the
  source (later flags win).

## Timing notes

- Exception unwinding does not scale past about 4 threads in one process on this host (GCC and
  Clang alike, about 20 us per throw), so sweeps of throwing operators run one process per type.
- A `strict` sweep forks once per error input; `fork` costs about 1 ms here.
