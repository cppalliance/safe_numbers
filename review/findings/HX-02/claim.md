---
id: HX-02
lane: L01
framing: F1
title: Failed integer from_chars overwrites the output argument with 0 instead of leaving it unmodified
contract: C.CHARCONV.FROM.3
class: soundness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: D-07
---
## Expected (per contract)

C.CHARCONV.FROM.3 (ANSWERED(Q-06)): `from_chars` must match `std::from_chars`. "(a) When
`ec != std::errc{}` (`invalid_argument` or `result_out_of_range`), `value` is unmodified: it holds
exactly the value it had before the call."

## Observed

Every failing parse into a non-bounded integer type sets the output to 0:

| target, prior value | text | ec | value after |
|---|---|---|---|
| `u8{7}` | `"xyz"` | `invalid_argument` | 0 |
| `u8{7}` | `"256"` | `result_out_of_range` | 0 |
| `u32{12345}` | `"-1"` | `invalid_argument` | 0 |
| `i32{-7}` | `"99999999999"` | `result_out_of_range` | 0 |

The `ec` and `ptr` values agree with `std::from_chars`; only the output argument is wrong.
Code: `include/boost/safe_numbers/charconv.hpp:23-28` parses into a zero-initialized temporary and
assigns `value = T{result}` unconditionally. This is the lead D-07 (the bounded-target part of D-07,
C.CHARCONV.FROM.4, is not covered by this finding).

Found by `review/harness/fuzz/fuzz_charconv.cpp` (standalone driver, gcc-O2) within the first
inputs; that target skips this clause with `SN_FUZZ_SKIP=C.CHARCONV.FROM.3`.

## Reproduce

review/findings/HX-02/run.sh
