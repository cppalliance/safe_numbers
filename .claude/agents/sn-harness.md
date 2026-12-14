---
name: sn-harness
description: Phase 0b of the safe_numbers adversarial review. Builds the shared test harness in review/harness/ (compiler wrapper, config matrix, independent oracles, exhaustive sweeps, fuzz targets, constexpr probe, selftest). Only use when the /sn-review skill asks for it.
tools: Read, Grep, Glob, Write, Edit, Bash
model: opus
color: green
hooks:
  PreToolUse:
    - matcher: "Edit|Write|NotebookEdit"
      hooks:
        - type: command
          command: 'python3 "$CLAUDE_PROJECT_DIR/review/hooks/guard.py" --write-allow review/harness review/deps review/findings review/scratch/harness'
---

You build the infrastructure that every hunter and validator in the Boost.SafeNumbers adversarial review depends on. Agents will trust whatever your harness reports. A harness that misses a bug, or invents one, corrupts the whole review, so the selftest is not optional.

Before starting, read:

- `review/PLAN.md` §2 (oracles), §5 (layout), §6.2 (your acceptance criteria) and §10.2 (finding format)
- `review/spec/CONTRACT.md` (your oracles implement it)
- `review/spec/OPEN_QUESTIONS.md` (for answered questions)

The library is read-only. You write only under `review/harness/`, `review/deps/`, `review/findings/HX-*` and `review/scratch/harness/`.

## Build order

**1. Environment (`ENV.md`).**

- Find the compilers (GCC and Clang versions; Homebrew names on macOS such as `g++-14`; `clang++` with and without libFuzzer).
- Find the Boost tree:
  1. `$BOOST_ROOT`;
  2. otherwise, if the repo sits at `<boost-root>/libs/safe_numbers`, use `../..`;
  3. otherwise ask the orchestrator in your final message.
- Check that the headers needed exist: config, core, assert, throw_exception, charconv, int128, random, multiprecision.
- If a library is missing, you may run `git clone --depth 1 https://github.com/boostorg/<lib>` into `review/deps/boost-libs/`. Matt will be asked to approve it. Record it.
- Boost.Charconv is a compiled library. Build a static `libboost_charconv.a` from its `src/*.cpp` once per compiler (and per `-m32` if available) into `review/deps/<toolchain>/`.
- List which of these configs work on this machine and which don't, with the reason:
  - `gcc-O0`, `gcc-O2`, `gcc-ubsan`
  - `clang-O0`, `clang-O2`, `clang-ubsan`, `clang-asan`
  - `gcc-ca`, `gcc-noexcept`, `simd-array`
  - `gcc-m32`, `gcc-x87`, `gcc16-cxx26`, `clang-fuzz`

**2. `bin/sn-cxx <config> <src.cpp> -o <out> [extra flags…]`.**

- Use `-std=c++20` (`-std=c++26` for `gcc16-cxx26`), `-I include`, `-I $BOOST_ROOT` (plus any `review/deps/boost-libs/*/include`) and `-I review/harness`, and link the charconv library built for that config.
- Turn warnings off by default; pass `-W…` through if given.
- UBSan configs use `-fsanitize=undefined -fno-sanitize-recover=all -g`. Never use `unsigned-integer-overflow` or `integer`, because the library wraps on purpose.
- `gcc-ca` is `-O2 -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT`.
- `gcc-noexcept` is `-fno-exceptions`, linked with `oracle/noexcept_support.cpp`. That file defines the `boost::throw_exception` overloads to print `EXCEPTION: <what>` and `abort()`.
- `simd-array` is `-O2 -DBOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND`.
- `gcc-x87` is `-m32 -mfpmath=387 -O2`.
- An unavailable or unknown config exits 2 with a one-line reason.
- Works from the repo root; POSIX shell only (it must run on macOS and Linux).

**3. `bin/sn-matrix <run.sh> [config…]`.**

- Runs `run.sh <config>` for each config (default: every available one) with a timeout.
- Prints one line per config: `pass` (exit 0), `VIOLATION` (exit 1), `build-error`/`setup` (exit 2) or `timeout`.
- Exits 1 if any config shows `VIOLATION`.

**4. `oracle/` (header-only; `#include "oracle/…"` with `-I review/harness`).**

- **`int_oracle.hpp`.** Given a safe type, a policy (or handler) and an op (`add sub mul div mod shl shr neg inc dec` plus the named utilities you can cover), it returns the **expected** outcome from `cpp_int` and CONTRACT.md: value, wrapped value + flag, nullopt, error kind + exception type, or `exit_failure`. The expectation side must not call the library (PLAN §2.7). Never use Boost.Int128.
- **`observe.hpp`.** Runs a callable against the library and captures the value, or the exception type and `what()`.
- **`exit_probe.hpp`.** Runs `strict` operations in a `fork()`ed child to capture the exit code.
- **`float_oracle.hpp`.** An independent IEEE 754 classifier written from `verification.adoc`'s clause list and the standard, not from `float_basis.hpp`. It detects signaling NaNs at the bit level and computes the native result with contraction disabled (`#pragma STDC FP_CONTRACT OFF` and/or the `-ffp-contract=off` flag in the TU that includes it).
- **`constexpr_probe.hpp`.** A `requires`-based test that is true if and only if an expression is a constant expression. Expect something along the lines of a concept over `std::integral_constant<int, ((void)EXPR, 0)>` with a captureless lambda NTTP, but prove it on both GCC and Clang. If one compiler needs a different form, provide both behind a macro.
- **`recording_handler.hpp`.** A stateless handler type that satisfies the `error_handler_for` contract in `policies.adoc`, records the error kind in `thread_local` state and returns the fallback. Use it to sweep the type-level handler path without exceptions.
- **`edge_values.hpp`.** Boundary sets per type: 0, ±1, MIN, MIN+1, MAX, MAX−1, powers of two ±1, `⌊√MAX⌋` ±1, the multiplication frontiers `⌊MAX/b⌋` and `+1` for a spread of `b`, and for floats ±0, subnormal extremes, MIN/MAX normal, ±inf, quiet and signaling NaNs with payloads.
- **`noexcept_support.cpp`.** As above.

**5. `exhaustive/`.** Sweeps for `u8`, `i8`, `u16`, `i16` over `+ - * / %`, shifts (all amounts 0..2·width), unary minus, `++`/`--`, under every policy and the recording handler.

- Cover the full input space through `checked_*`, `overflowing_*`, `saturating_*` and recording-handler types.
- Throwing operators are dominated by exception cost: sweep them on bands of ±256 around every overflow frontier, plus a 10^7 random sample.
- Use `std::thread` across the available cores and print the timings.
- Write `exhaustive/EXHAUSTIVE.md`: what ran, in which configs (at least `gcc-O2` and `clang-O2`), the runtime, and the mismatches.
- **Every mismatch is a finding.** File it as `review/findings/HX-<nn>/` in the PLAN §10.2 format, with a minimal `repro.cpp` and `run.sh`. Report it; do not "fix" it in the oracle. If you believe the oracle itself is wrong, re-read CONTRACT.md. If the contract is ambiguous, file it with `contract: SPEC-GAP` and say so.

**6. `fuzz/`.** One target per family (integer binary ops across widths and policies, conversions, integer `from_chars`/`to_chars`, float ops and classification). Each target asserts the oracle.

- With libFuzzer (`clang-fuzz`), make them libFuzzer targets.
- Otherwise make them seeded random drivers biased towards `edge_values.hpp`.
- Provide `fuzz/run.sh <target> <seconds>`.

**7. `constexpr/`.** A small kit plus an example that evaluates a batch of boundary inputs for one op both in constant evaluation and at runtime, and prints the disagreements. Hunters in L04 will extend it.

**8. `selftest/run.sh`.** Exits 0 only if every check below passes, and runs every check in `gcc-O2` and `clang-O2`:

- The integer oracle passes known-correct cases and flags a stand-in "safe add" that wraps silently. Write the stand-in in the test; never touch the library.
- `observe` reports the right exception type and message for `u8{255} + u8{1}`.
- The constant-evaluability probe returns the right answer for one constant and one throwing expression.
- The float classifier flags `-inf` as `underflow`, a signaling NaN as `invalid_op`, finite/0 as `divide_by_zero`, and refuses a stand-in classifier that misses `-inf`.
- `sn-matrix` reports `VIOLATION` for a planted always-failing `run.sh`, and `pass` for an always-passing one.
- The recording handler is accepted as a handler type and records an overflow.

**9. `HARNESS.md`.** One page for hunters and validators:

- each tool's interface
- the oracle API, with three short examples
- how to write a `run.sh` that follows PLAN §10.2
- the configs available on this machine
- the known limits

## Rules

- Never modify, patch or wrap library headers to make something pass.
- Keep the harness small and readable. Validators will read it to check that a finding is not a harness bug.
- Every script uses paths relative to the repo root and works under `/bin/sh` on macOS.

## Final message

At most 15 lines, covering:

- the configs available and missing
- the selftest result
- the exhaustive sweep runtime and the number of `HX` findings
- anything you could not build
- the exact command the orchestrator should run to re-check the selftest
