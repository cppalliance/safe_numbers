---
id: L01-F1-02
lane: L01
framing: F1
title: Stream extraction of a negative number after whitespace into an unsigned type stores the value wrapped modulo 2^N with the stream still good
contract: C.IO.IN.2
class: soundness
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: D-08
---
## Expected (per contract)

C.IO.IN.2 (DOC; ANSWERED(Q-07)): "Attempting to read a negative value into an unsigned safe integer
throws `std::domain_error`." "Answer (Q-07): the rule is not limited to a `-` at the first position
of the stream [...]. A `-` that follows leading whitespace, which a formatted extraction skips, must
throw the same `std::domain_error`: `u32 >> " -5"` throws exactly as `u32 >> "-5"` does. A wrapped
value stored with the stream still good is a finding."

C.IO.IN.4 item (2) repeats the rule. C.POLICY.CONV.1: the throw happens under every policy.

## Observed

When whitespace precedes the `-`, no exception is thrown, `is.fail()` is false, and the target
holds the number negated modulo 2^N:

| target | text | stored | fail bit | exception |
|---|---|---|---|---|
| `u32` | `"-5"` (control) | unchanged | n/a | `std::domain_error` |
| `u16` | `" -5"`, `"\t-5"`, `"\n-5"` | 65531 | clear | none |
| `u32` | `" -5"`, `"\t-5"`, `"\n-5"` | 4294967291 | clear | none |
| `u64` | `" -5"`, `"\t-5"`, `"\n-5"` | 18446744073709551611 | clear | none |
| `u8` | `" -5"` | 251 | clear | none |
| `u32`, second value of `"10 -5"` | | 4294967291 | clear | none |
| `u64`, second value of `"10\n-1"` | | 18446744073709551615 | clear | none |
| `sat_u32`, `strict_u32`, `basic_u32<handler>` | `" -5"` | 4294967291 | clear | none |
| `bounded_uint<0U, 100000U>` | `" -4294967286"` | 10 | clear | none |

The "second value" rows are the common case: after one extraction the stream is positioned at the
separator, so every later value of a whitespace-separated list takes this path.

Code: `include/boost/safe_numbers/iostream.hpp:34` tests `is.peek() == '-'` before the read, without
skipping whitespace. The standard extraction of the underlying unsigned type then accepts the sign
and negates in the unsigned type (libstdc++ and libc++ alike).

Secondary observation, not counted by the reproducer's exit code: `u128 >> " -5"` does not wrap.
The Boost.Int128 extraction rejects the `-` and sets the fail bit, but no `std::domain_error` is
thrown, which also differs from C.IO.IN.2. The reproducer prints it as a `note:` line.

## Reproduce

review/findings/L01-F1-02/run.sh
