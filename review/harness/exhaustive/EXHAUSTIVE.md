# Exhaustive sweeps: u8, i8, u16, i16

Reported run: `SN_SWEEP_OUT=review/harness/exhaustive/results sh review/harness/exhaustive/run.sh gcc-O2 clang-O2`
on 2026-12-11, darwin-arm64
(16 cores), library commit bf074d6. Raw output per config, mode and type:
`exhaustive/results/<config>/<mode>-<type>.txt`; the run's own summary: `exhaustive/results/summary.txt`.

Sources as run (`git hash-object`):

| File | Hash |
|---|---|
| `review/harness/exhaustive/sweep.cpp` | `7c1195f13d91aa59e12acc40c183189e4974d8cd` |
| `review/harness/oracle/int_oracle.hpp` | `2f74195787510398351f9f8563025b98a3a75ca3` |
| `review/harness/oracle/recording_handler.hpp` | `dc8d9b4eb802e75b72b41546cd6a6f664d357414` |
| `review/harness/oracle/exit_probe.hpp` | `5715a40952c4b4a39cf27b1f6ace26897b96302a` |

The oracle runs with `Z = std::int64_t` (exact for every intermediate up to 16 bits); the selftest
checks that this instantiation agrees with `cpp_int` over the full 8-bit space and a 16-bit grid.

## What ran

Every input is compared with `sn::oracle::exact()` and `respond()` for the policy in question
(CONTRACT C.UINT.TABLE.1, C.SINT.TABLE.1, C.UINT.SHL.1/2, C.UINT.SHR.1, C.HANDLER.*, C.POLICY.*).
Shift amounts are `0 .. 2N` plus `4N, 127, 128, 255, 256, 4096, 65535` where they fit. Left shifts use
the `bit_width(lhs) + rhs >= N` formula (Q-01).

| Mode | Policy forms and entry points | Inputs |
|---|---|---|
| `full` | `checked_*`, `overflowing_*`, `saturating_*`; `sat_` operators and compound assignment; `basic_*<sn::recording_handler>` operators and compound assignment, with the handler's kind, fallback, call count and message; `widening_add`, `widening_mul`; unary `-` (signed), `++`, `--` on `sat_` and handler types (prefix and postfix) | every `(a, b)` for `+ - * / %`, every `a` with every shift amount, every `a` for unary ops: 2^16 and 2^32 pairs |
| `throw` | throwing operators, compound assignment (and postfix `++ --`) with the strong guarantee checked after a throw (Q-08), the `what()` message; generic `add<P>`..`shr<P>` for `checked`, `saturate`, `overflow_tuple`, `widen`, and `op<throw_exception>` on `sat_` operands | 8-bit: every input, generic functions included. 16-bit: for every `a`, all `b` within +-256 of every error frontier (`+ -`: the `MAX+1` and `MIN-1` crossings; `*`: `MAX/a`, `MIN/a` and 0; `/ %`: `b` in `[-256, 256]`), every shift and unary input, plus 10^7 random pairs (seed 20261211 + thread) through the operator, compound assignment and all generic functions |
| `strict` | `strict_` operators (compound and postfix not separately) and the named `strict_*` functions, each run in a forked child (single-threaded process) | error inputs: one child per input, up to 300 per op spread evenly over the candidates (8-bit: all inputs; 16-bit: 200000 random pairs plus the frontier bands of seven anchor values), each must end in `exit(EXIT_FAILURE)` with no output; success inputs: all candidates in one child that checks every value and records its progress in shared memory |

`widen` has no error case; `strict` is sampled, not exhaustive; the 16-bit throwing operators are
banded plus random, as PLAN 6.2 item 7 asks.

## Self-check

Built with `-DSN_SWEEP_PLANT`, the sweep perturbs one result per family and op at `(3, 2)` and the
messages at `(MAX, 1)`; the selftest requires exactly 60 (`full u8`), 45 (`throw u8`) and 3
(`strict u8`) reported mismatches, in both gcc-O2 and clang-O2. That proves every family can report
except the throwing unary operators (`thr_op` for `- ++ --`) and `thr_postfix`, which carry no planted
fault; they use the same `note()` and comparison helpers as the planted families.

## Results

| Config | Mode | Type | Cases | Mismatches | Seconds |
|---|---|---|---:|---:|---:|
| gcc-O2 | full | u8 | 2,639,955 | 0 | 0.0 |
| gcc-O2 | full | i8 | 2,523,140 | 0 | 0.0 |
| gcc-O2 | full | u16 | 167,544,275,271 | 0 | 254.9 |
| gcc-O2 | full | i16 | 165,355,513,156 | 0 | 261.7 |
| gcc-O2 | throw | u8 | 2,300,499 | 0 | 4.9 |
| gcc-O2 | throw | i8 | 2,194,180 | 0 | 4.0 |
| gcc-O2 | throw | u16 | 490,704,773 | 0 | 1470.0 |
| gcc-O2 | throw | i16 | 670,121,578 | 0 | 1945.2 |
| gcc-O2 | strict | u8 | 205,179 | 0 | 3.4 |
| gcc-O2 | strict | i8 | 235,549 | 0 | 2.4 |
| gcc-O2 | strict | u16 | 1,011,518 | 0 | 2.9 |
| gcc-O2 | strict | i16 | 1,316,503 | 0 | 1.7 |
| clang-O2 | full | u8 | 2,639,955 | 0 | 0.0 |
| clang-O2 | full | i8 | 2,523,140 | 0 | 0.0 |
| clang-O2 | full | u16 | 167,544,275,271 | 0 | 123.3 |
| clang-O2 | full | i16 | 165,355,513,156 | 0 | 130.2 |
| clang-O2 | throw | u8 | 2,300,499 | 0 | 3.5 |
| clang-O2 | throw | i8 | 2,194,180 | 0 | 3.0 |
| clang-O2 | throw | u16 | 490,703,840 | 0 | 1227.4 |
| clang-O2 | throw | i16 | 670,119,618 | 0 | 1660.5 |
| clang-O2 | strict | u8 | 205,179 | 0 | 3.2 |
| clang-O2 | strict | i8 | 235,549 | 0 | 2.3 |
| clang-O2 | strict | u16 | 1,011,654 | 0 | 2.6 |
| clang-O2 | strict | i16 | 1,316,930 | 0 | 1.6 |

Wall time per config (from `summary.txt`): gcc-O2 full 516 s, throw 1946 s, strict 3 s (about 41
minutes; the full phase shared the machine with a selftest run); clang-O2 full 253 s, throw 1661 s,
strict 3 s (about 32 minutes). Seconds in the table are per process; throw and strict run the four
types in parallel, four threads each, because exception unwinding stops scaling at about four
threads per process on this host.

Per config: 3.33 * 10^11 full-mode cases, 1.17 * 10^9 throwing-mode cases, 2.8 * 10^6 strict cases
(each strict error case is a forked child). **0 mismatches in every sweep, in both configs**, on the
value channel and on the message channel. `exit status 0`.

The gcc-O2 and clang-O2 case counts differ slightly in `throw` and `strict` for 16 bits: the random
pairs come from `std::uniform_int_distribution`, whose algorithm differs between libstdc++ and libc++
(same seed, different pairs, so a different number of throwing inputs feeds the message tally).

## Findings

No sweep reported a mismatch, so the sweeps filed no finding. The three harness findings were
found during Phase 0b by the fuzz targets and the config probes:

| Id | Clause | Found by |
|---|---|---|
| HX-01 | C.BOUNDED.CONV.2 (bounded-to-bounded conversion truncates through a narrower basis) | `fuzz_conversions`, standalone driver, gcc-O2 |
| HX-02 | C.CHARCONV.FROM.3 (failed `from_chars` overwrites the output; lead D-07) | `fuzz_charconv`, standalone driver, gcc-O2 |
| HX-03 | SPEC-GAP (operators do not compile with `-fno-exceptions`) | the `gcc-noexcept` operator probe in `sn-setup` |

Later fuzz runs under libFuzzer (`clang-fuzz`, 120 s each, with `SN_FUZZ_SKIP` for the two known
clauses) found nothing new: `int_ops` 3.1 * 10^6 inputs, `float_ops` 8.1 * 10^6, `conversions`
3.9 * 10^6, `charconv` 13.5 * 10^6.

## Not covered here

- Widths above 16 bits (the fuzz targets cover 32, 64 and 128 bits with the same oracle).
- The 16-bit throwing operators and the 16-bit generic functions outside the bands and the
  random sample; `strict` beyond the samples described above.
- The named utilities (`abs_diff`, `div_ceil`, `gcd`, ...), floats, bounded types, SIMD and
  conversions.
