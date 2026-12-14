# Harness guide (hunters and validators)

Run everything from the repo root. Configs on this host and why the others are missing: `ENV.md`.
Re-check the harness at any time with `sh review/harness/selftest/run.sh` (about 3 minutes, prints
`SELFTEST: PASS`).

## Tools

| Command | What it does |
|---|---|
| `review/harness/bin/sn-cxx <config> <src.cpp> -o <out> [flags...]` | Compiles one TU with `-I include -I review/harness -I $BOOST_ROOT`, links Boost.Charconv. `-w` unless you pass a `-W...` flag; your flags come last and win (`-std=c++26`, `-ffp-contract=fast`). `SN_VERBOSE=1` prints the command. Exit 1 on a compile error, 2 with `sn-cxx: unavailable: <config>: <reason>` for an unknown or unavailable config. |
| `review/harness/bin/sn-matrix <run.sh> [config...]` | Runs `run.sh <config>` per config (default: all available) with a timeout (`SN_TIMEOUT`, default 600 s). One line per config: `pass`, `VIOLATION <first VIOLATION line>`, `build-error`, `n/a (<reason>)`, `timeout`, `UB <sanitizer line>`, `crash(rc=N)`. A `limited` config (`gcc-noexcept`) is listed as `skipped` unless you name it. Exit 1 if any `VIOLATION` or `UB`. Full logs: the `logs:` directory it prints. |
| `review/harness/bin/sn-setup` | Detects toolchains, builds Charconv, probes configs. Already done; re-run only after a toolchain change. |
| `sh review/harness/exhaustive/run.sh [config...]` | The 8/16-bit sweeps (see `exhaustive/EXHAUSTIVE.md`); `SN_SWEEP_MODES`, `SN_SWEEP_TYPES` narrow it, results go to `SN_SWEEP_OUT` (default: a fresh temp dir; `exhaustive/results/` holds the reported run and must not be overwritten). |
| `sh review/harness/fuzz/run.sh <target> <seconds> [config]` | Targets `int_ops`, `conversions`, `charconv`, `float_ops`. libFuzzer under `clang-fuzz` (default), else a seeded random driver (`SN_FUZZ_SEED`). Prints `VIOLATION: [clause] ...` and the input. `SN_FUZZ_SKIP=C.X.Y.1,...` disables known findings: today `conversions` needs `C.BOUNDED.CONV.2` (HX-01) and `charconv` needs `C.CHARCONV.FROM.3` (HX-02) to get past them. A standalone binary replays an input with `<bin> --replay <hex bytes>`. Each run gets its own temp work dir (printed); `SN_FUZZ_DIR` keeps a persistent corpus. Exit 0 clean, 1 violation or sanitizer report, 2 build problem, 3 other fuzzer failure. |
| `sh review/harness/constexpr/run.sh [config] [src.cpp]` | Builds and runs a constexpr-vs-runtime program (default `constexpr/example.cpp`). |

## Oracle headers (`#include "oracle/..."`)

None of them includes a `boost/safe_numbers/detail` header. The expectation side never calls the library.

- **`int_oracle.hpp`** (namespace `sn::oracle`, cpp_int only).
  - `expect(int_type{bits, signed}, policy, op, a, b)` returns an `expectation`: `form` is one of `value`, `value_flag`, `engaged`, `nullopt`, `throws`, `exits`, `handler` (kind + fallback in `value`), `ill_formed` or `unsupported`. It also carries `exception`, `error` (kind), `clause` and `derived`.
  - Ops: `add sub mul div mod shl shr neg inc dec`. Utilities for the default types: `abs_diff div_ceil next_multiple_of isqrt gcd lcm midpoint ipow`.
  - Policies: `throw_exception saturate overflow_tuple checked strict widen handler`.
  - Left shifts use the `bit_width(lhs) + rhs >= N` formula (Q-01), not representability.
  - `exact()` and `respond()` split the computation for sweeps. `expected_message()` gives the (mostly DERIVED) message.
- **`adapt.hpp`**: `int_type_of<T>()`, `policy_of<T>()`, `to_z(v)` (exact value of any safe or builtin integer, u128/i128 via the words), `from_z<T>(z)`.
- **`observe.hpp`**: `observe(f)` runs `f`; it records the value, pair or optional, or the exception type and `what()`. `observe_handler<BasisType>(f)` also records the `sn::recording_handler` calls. `check(expectation, observation)` and `check_float(policy, evaluation, observation)` return `""` on agreement. `check_message(...)` covers the message channel only. Needs exceptions.
- **`exit_probe.hpp`**: `sn::run_in_child(f)` runs `f` in a forked child. The result has `how` (`returned`, `threw`, `exited`, `signaled`), `code`, `sig` and `out` (child stdout and stderr). Under `gcc-noexcept` a library throw shows as `signaled` with `exception_type()`. Never call it from a multithreaded process.
- **`float_oracle.hpp`** (`sn::fp`): `evaluate<F>(fop, abits, bbits)` gives the native IEEE result and the category (`no_error overflow underflow divide_by_zero nan_op invalid_op`, C.FLOAT.CLASSIFY.1 order). It works on bit patterns: sNaN by the quiet bit, true-zero test. Also `expected_exception()`, `expected_handler_kind()`, `expected_message<F>()` and `same_value()` (bit-identical; any NaN matches any NaN). `#error` under fast-math.
- **`constexpr_probe.hpp`**: `SN_IS_CONSTANT(expr)` is true iff `expr` is a constant expression (captureless: literals, constexpr names and template parameters only). `SN_IS_CONSTANT_SFINAE` is the same test in another form. Both are proven on GCC 16, Apple Clang 21 and Clang 23 in C++20 and C++26.
- **`recording_handler.hpp`**: `sn::recording_handler` returns the fallback. `sn::recording_throw_handler` records, then throws `sn::handler_exception`. State: `sn::record()` (`calls`, `last.kind`, `last.msg`, `log` when `reset_record(true)`) and `sn::last_fallback<BasisType>()`. Recording is skipped in constant evaluation.
- **`edge_values.hpp`**: `sn::edges::int_edges<B>()` (constexpr, builtins up to 64 bits), `int_edges_z(bits, signed)` (any width) and `float_edges<F>` (bit patterns: signed zeros, subnormals, max, inf, qNaN and sNaN with payloads).
- **`opaque.hpp`**: `sn::opaque(v)` hides a value from the optimizer. Use it for every runtime operand, and always under `gcc-ca`, where a constant erroring operand is a build error by contract.
- **`constexpr/kit.hpp`** (`sn::ce`): `compare<T, Op, Inputs>("name")` evaluates `Op::apply(a, b)` for every pair of the constexpr array `Inputs` in constant evaluation (via the probe) and at runtime (via `opaque()`), prints each disagreement as `VIOLATION:` and returns their count. `cross<B, K>()` builds the pairs of the first `K` edge values of builtin `B`. See `constexpr/example.cpp`.

### Examples

```cpp
// 1. Value channel against cpp_int (u64 product just below 2^64)
constexpr auto t {so::int_type_of<u64>()};
const so::big a {so::big {1} << 32}, b {(so::big {1} << 32) - 1};
const auto x {so::expect(t, so::policy::throw_exception, so::op::mul, a, b)};
const auto ua {sn::opaque(so::from_z<u64>(a))}, ub {sn::opaque(so::from_z<u64>(b))};
if (const auto err {so::check(x, so::observe([&] { return ua * ub; }))}; !err.empty())
{
    std::printf("VIOLATION: %s\n", err.c_str());
    return 1;
}

// 2. strict exits with EXIT_FAILURE and prints nothing after the failing operation
const auto r {sn::run_in_child([] { const strict_i32 m {sn::opaque(INT32_MIN)};
                                    std::printf("%d\n", static_cast<int>(static_cast<std::int32_t>(m / strict_i32 {-1}))); })};
if (r.how != sn::child_end::exited || r.code != EXIT_FAILURE || !r.out.empty())
{
    // VIOLATION: r.describe() says what happened instead
}

// 3. Float handler: sNaN + 1 must call on_error(invalid_operation, raw result) once
const auto e {fp::evaluate<float>(fp::fop::add, 0x7f800001U, fp::bits_of(1.0f))};
using h32 = basic_f32<sn::recording_handler>;
const auto ob {so::observe_handler<float>([&] { return h32 {fp::from_bits<float>(0x7f800001U)} + h32 {1.0f}; })};
const auto err {so::check_float<float>(so::policy::handler, e, ob)};
```

## Writing a finding (PLAN 10.2)

`repro.cpp`: one TU. It includes public library headers, the standard library and, optionally,
`oracle/*.hpp`. It prints `VIOLATION: <what>` and returns 1 on a violation, and returns 0 when the
contract holds. Feed operands through `sn::opaque()`. `run.sh` (copy and change the id):

```sh
#!/bin/sh
# Builds and runs the <ID> reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-<ID>.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" || exit 2
"$out/repro"
```

- Build outputs go to a temp dir, never under `review/scratch`, which validators may not touch.
- For "accepts ill-formed code", invert the build: `if sn-cxx ...; then echo "VIOLATION: compiled"; exit 1; fi; exit 0`. Check that the build failed for the right reason by grepping the diagnostic; otherwise exit 2.
- For UB findings, let the sanitizer abort. `sn-matrix` labels a sanitizer report `UB`.
- Check with `review/harness/bin/sn-matrix review/findings/<id>/run.sh`. Validators use at least `gcc-O2` and `clang-O2`.

## Known limits

- **No exceptions.** `gcc-noexcept` is `limited`: the library's `+ - * /` do not compile with
  `-fno-exceptions` (HX-03), so only conversions, comparisons and `checked_*` can be tested there.
  Under it, use `exit_probe.hpp` (not `observe.hpp`); a library throw prints `EXCEPTION: <what>` and
  `EXCEPTION-TYPE: <type>` and aborts.
- **Host.** No `-m32`, x87 or std::simd backend on this host (`ENV.md`). Every SIMD run uses the array backend, so `simd-array` equals the default here.
- **Integer oracle.**
  - Cells marked "not settled" in CONTRACT.md return `unsupported`: `shl<widen>`, `next_multiple_of` with `b < 0`, and the utilities under non-default policies.
  - `exc::any` means an exception is due but its type is unsettled (`gcd`, `lcm`).
  - Messages are compared on their own channel because most are DERIVED. A message mismatch alone is at most S4.
- **`check()` on handlers.** It assumes `sn::recording_handler`, so the result must equal the fallback.
- **Float oracle.**
  - It covers `+ - * /` only, not cmath, conversions or `bounded_float`.
  - NaN payloads are not compared.
  - It assumes the IEEE 754-2008 quiet-bit convention (true on x86 and ARM).
  - Results are valid in the default FP environment (C.FLOAT.ENV.1).
- **Constexpr kit.** Builtin-basis types only (no 128-bit edge crosses). Strict types are out of scope. Each input is one template instantiation.
- **Exhaustive sweep scope.** It covers 8 and 16 bits only, and checks wider types through the fuzz targets. Strict runs on samples in forked children (see `EXHAUSTIVE.md`).
- **Fuzz under libFuzzer.** A `VIOLATION` aborts, so libFuzzer stores the crash input under `artifacts/`. Replay it with the libFuzzer binary and the file as its argument.
