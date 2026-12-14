---
id: L01-F1-05
lane: L01
framing: F3
title: Stream extraction from an exhausted stream assigns the target from an uninitialized temporary, and a bounded target throws or not depending on stack contents
contract: C.IO.IN.3
class: ub
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

PLAN 1 and 3: no undefined behavior reachable from valid user code (S1).

C.IO.IN.3 (DOC, iostream.adoc:72-73): input that is not a number "sets the stream's fail bit "as with
any standard stream extraction" and does not throw".

C.IO.IN.4 (ANSWERED(Q-07)), item (4): for bounded targets, "Invalid text sets the fail bit and never
throws."

Extracting from a stream that has no input left is how every `while (is >> v)` loop ends. The
builtin extraction leaves its target unchanged in that case (control row).

This finding does not rest on which value the target holds after a reported failure (C.IO.IN.4
item (3) leaves that open). It rests on the read of an uninitialized variable and on the exception.

## Observed

`operator>>` declares `underlying_type temp;` (or `std::uint32_t temp;` / `std::int32_t temp;`) with
no initializer, calls `is >> temp`, and then assigns `v = static_cast<LibType>(temp)`
unconditionally (`include/boost/safe_numbers/iostream.hpp:42-44`, `:48-50`, `:54-56`). When the
stream is already at end of input, or already failed, the sentry of the standard extraction fails
and `temp` is never written. The assignment then reads an indeterminate value.

The reproducer reads the single number in `"1"`, fills the dead stack below the current frame with
a byte pattern, and extracts again. The value the target holds afterwards follows the pattern:

| target | stack fill 0x0F | stack fill 0x33 | exception |
|---|---|---|---|
| `unsigned` (builtin control) | 1 | 1 | none |
| `u8` | 0x0f | 0x33 | none |
| `u16` | 0x0f0f | 0x3333 | none |
| `u32`, `sat_u32` | 0x0f0f0f0f | 0x33333333 | none |
| `u64` | 0x0f0f0f0f0f0f0f0f | 0x3333333333333333 | none |
| `bounded_uint<1U, 20U>` | 15 (the garbage is inside the bounds) | unchanged | `std::domain_error` with fill 0x33 only |
| `bounded_uint<1U, 1000U>` | unchanged | unchanged | `std::domain_error` with both fills |

The fail bit is set in every row. For the bounded targets the indeterminate value goes through
the range check of the constructor, so the end of input either stores garbage that happens to lie
in `[Min, Max]` or throws `std::domain_error` out of `operator>>`.

Without the stack fill the same read gives, for example, `u64` holding a stack address under
`gcc-O2` (0x16f6be6e0 in one run) and `u8` holding 200 (GCC) or 103 (Clang) when the stream is
empty from the start.

`u128` and `i128` are not affected (the Boost.Int128 extraction zero-initializes its buffer and
stores 0). The float types take the same path as the integers (`iostream.hpp:54-56`).

Related lead recorded in the contract (C.IO.IN.4 "Observed today", item 4):
`bounded_uint<10U, 20U> >> "abc"` throws `std::domain_error`. That case assigns the 0 that the
failed standard extraction stored; this finding is the case where nothing was stored at all.

## Reproduce

review/findings/L01-F1-05/run.sh
