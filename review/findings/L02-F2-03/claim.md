---
id: L02-F2-03
lane: L02
framing: F2
title: Stream extraction into u128 and i128 sets the bad bit in the middle of valid comma-separated input read through std::ifstream (a regular file with libc++, a FIFO with libstdc++ and libc++), while u64 and the builtin types read all of it
contract: C.IO.IN.1
class: completeness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: int128
---
## Expected (per contract)

C.IO.IN.1 (DOC, doc/modules/ROOT/pages/iostream.adoc:61-78): "A valid number that the target can
hold is parsed and stored." Oracle: "round trip; builtin extraction". The clause applies to
`operator>>` "for every library type".

C.IO.IN.3 limits the fail bit to "Input that is not a number".

So a loop `while (in >> value) { ...; in >> separator; }` over the text
`1000000,1000001,...,1004999` (5000 numbers, every one valid for the target) must read 5000 values
into a `u128` or an `i128` and end at end of file, as it does for `unsigned long long`.

## Observed

The reproducer reads that text through `std::ifstream` into `unsigned long long` (reference),
`u64`, `i64`, `u128` and `i128`.

| Source | Standard library | builtin, `u64`, `i64` | `u128`, `i128` |
|---|---|---|---|
| regular file | libc++ (Apple Clang 21, Clang 23) | 5000 values, eof | 497 values, then `in.bad()` is set and the loop ends |
| regular file | libstdc++ (GCC 16.2) | 5000 values, eof | 5000 values, eof |
| FIFO written by a child process | libstdc++ (GCC 16.2) | 5000 values, eof | 112 values, then `in.bad()` |
| FIFO written by a child process | libc++ | 5000 values, eof | 497 values, then `in.bad()` |

The extraction that fails has parsed its number; the stream is left with the bad bit, so
`in >> value` is false and the remaining 4503 (or 4888) valid numbers are never read. The failure
comes at the first extraction whose token reaches a stream-buffer boundary: each number with its
comma is 8 bytes, and the buffer holds 4096 bytes with libc++ and 1024 bytes with libstdc++ on
this host.

The same text read from a `std::stringstream` gives 5000 values for `u128`. Whitespace-separated
numbers are not affected.

Code: `operator>>` in include/boost/safe_numbers/iostream.hpp:29-58 forwards to the extractor of
the underlying type. For `uint128` / `int128` that is Boost.Int128 `iostream.hpp:47-141`: it
reads a whole whitespace-delimited token of up to 128 characters (`is >> std::ws >> std::setw(...)
>> t_buffer`), parses a prefix of it, and returns every unparsed character with `is.putback()`
(:123-126). A stream buffer that cannot back up that many characters (a file buffer after a
refill, a pipe) fails the `putback`, and `putback` sets the bad bit. The builtin extraction reads
character by character and never puts back.

## Reproduce
review/findings/L02-F2-03/run.sh

(`repro.cpp` writes the text to a temporary file and to a FIFO fed by a forked child, reads each
with every type, and compares the number of values, their sum and the final stream state with the
builtin. On GCC the regular-file rows pass and the FIFO rows are the violation; on Clang both are.)
