---
id: L06-F3-01
lane: L06
framing: F3
title: operator>> reads an uninitialized temporary when the stream is exhausted or already failed, so the target (bounded or not) receives an indeterminate value
contract: C.IO.IN.4
class: ub
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: D-08
---
## Expected (per contract)

C.IO.IN.3 (DOC, iostream.adoc:72-73): input that is not a number "sets the stream's fail bit 'as
with any standard stream extraction' and does not throw".

C.IO.IN.4 (ANSWERED(Q-07)), item (4): "Bounded targets: [...] Invalid text sets the fail bit and
never throws. In both cases the target satisfies C.BOUNDED.INVARIANT.1 afterwards."

PLAN 1 and 3: undefined behavior inside the library that valid user code can reach is a finding
(S1). Extracting from a stream that has no more input is valid user code: it is the last pass of
every `while (is >> v)` loop. The outcome of that extraction must be a function of the stream and
the target only.

What this finding rests on: (1) the library reads an indeterminate value, which is undefined
behavior, and (2) a bounded target throws or does not throw from a failed extraction depending on
that value, against "never throws". It does not rest on which value a target holds after a
reported failure, which C.IO.IN.4 items (3) and (4) leave open.

## Observed

`operator>>` (`include/boost/safe_numbers/iostream.hpp:40-57`) declares `temp` without an
initializer in all three branches (`std::uint32_t temp;`, `std::int32_t temp;`,
`underlying_type temp;`), runs `is >> temp;` and then executes `v = static_cast<LibType>(temp);`
unconditionally.

A standard arithmetic extractor writes its argument only when its sentry succeeds. When the sentry
fails, `temp` is never written. That happens when the stream is empty, holds only whitespace, is at
end of file after the last number, or already has the fail bit set. For the unsigned types the
library's own `is.peek()` sets the eof bit first, so the sentry of `is >> temp` always fails on an
exhausted stream. The library then reads the indeterminate `temp`.

The reproducer runs the same extraction twice, from equal exhausted streams into equal targets.
Between the two runs only the content of dead stack memory differs (a helper fills its own local
array with one byte value and returns). A defined operation gives the same outcome twice.

| target (start value) | text | dead stack bytes | exception | fail bit | target afterwards |
|---|---|---|---|---|---|
| `u32` (7) | `"41"` (control) | 0x11 / 0x22 | none / none | clear | 41 / 41 |
| `u32` (7) | `""` | 0x11 / 0x22 | none / none | set | 286331153 (0x11111111) / 572662306 (0x22222222) |
| `u8` (7) | `""` | 0x11 / 0x22 | none / none | set | 17 (0x11) / 34 (0x22) |
| `bounded_uint<10U, 20U>` (12) | `""` | 0x11 / 0x00 | none / `std::domain_error` | set | 17 / 12 |
| `bounded_uint<1000U, 5000U>` (1500) | `""` | 0x11 / 0x00 | none / `std::domain_error` | set | 4369 (0x1111) / 1500 |
| `f64` (0.5) | `""` | 0x11 / 0xFF | none / none | set | bits 0x1111111111111111 / bits 0xFFFFFFFFFFFFFFFF (a NaN) |
| `bounded_float<0.0, 1.0>` (0.5) | `""` | 0x11 / 0xFF | none / `std::domain_error` | set | bits 0x1111111111111111 (about 1.8e-226) / 0.5 |

Where each row reproduces (full output compared per config):

- `u32` and `u8` rows: all ten configs.
- `bounded_uint` rows and the `f64` row: gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O2,
  clang-ubsan, clang-asan, clang-fuzz. In gcc-O0 and clang-O0 the temporary sits in another stack
  slot and these rows show the same outcome twice.
- `bounded_float` row: gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O2, clang-asan,
  clang-fuzz (same outcome twice in clang-O0 and clang-ubsan).

So:

- A plain target ends up holding bytes of dead stack memory, not 0, not its prior value and not a
  limit of the type. An `f64` can end up holding a NaN that no input text contained.
- A bounded target either silently takes a stale in-domain value (17, 4369, 1.8e-226) or throws
  `std::domain_error` from a failed extraction, depending on memory the program never initialized.

Corroboration with a compiler switch instead of stack contents: build `repro.cpp` with the flag
appended to the `sn-cxx` command line (for example
`review/harness/bin/sn-cxx clang-O2 review/findings/L06-F3-01/repro.cpp -o /tmp/r -ftrivial-auto-var-init=pattern`)
and read the `u32 >> ""` lines. Both runs then print the compiler's fill value:

| build | value stored in the `u32` |
|---|---|
| clang-O2 `-ftrivial-auto-var-init=zero` | 0 |
| clang-O2 `-ftrivial-auto-var-init=pattern` | 2863311530 (0xAAAAAAAA) |
| gcc-O2 `-ftrivial-auto-var-init=zero` | 0 |
| gcc-O2 `-ftrivial-auto-var-init=pattern` | 4278124286 (0xFEFEFEFE) |

These flags change only the initial content of automatic variables that have no initializer. With
them the two runs agree, so the reproducer exits 0 in such a build; the printed value is the
evidence.

Scope of what was run: `u32`, `u8`, `bounded_uint` on `u8` and `u16` bases, `f64` and
`bounded_float` on a `double` basis. The signed integer branch has the same code shape
(`std::int32_t temp;` and `underlying_type temp;` followed by the unconditional assignment); it has
no row above because the stack slot it reads was not reproducible across the two runs. The 128-bit
types are not affected: the Boost.Int128 extractor assigns zero on failure.

This is not the defect of L01-F1-01 (8-bit truncation of a parsed number) or L01-F1-02 (minus sign
after whitespace): here no number is parsed at all. It is also distinct from the D-08 lead that
`bounded_uint<10U, 20U> >> "abc"` throws: there the sentry succeeds and the extractor writes 0.

## Reproduce

review/findings/L06-F3-01/run.sh
