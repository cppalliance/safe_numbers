---
id: L01-F1-04
lane: L01
framing: F3
title: constexpr to_chars in base 2 of a value that uses every bit is not a constant expression on Clang (out-of-bounds pointer arithmetic in Boost.Charconv)
contract: C.CHARCONV.TO.1
class: ub
proposed-severity: S3
configs-observed: [clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: charconv
---
## Expected (per contract)

C.CHARCONV.TO.1 (DOC, charconv.adoc:124-153), for `to_chars(first, last, value, base)` of every
integer safe type: "Writes the value in `base` (2 to 36, default 10) into `[first, last)` [...].
The function is `constexpr`."

PLAN 2.5: constant evaluation rejects core-language undefined behavior. PLAN 2.4: constant
evaluation and runtime must agree on the value and on error versus no error.

## Observed

With Clang (Apple clang 21 in `clang-*`, LLVM clang 23 in `clang-fuzz`) a call in base 2 is not a
constant expression when the value needs all N binary digits of its N-bit type, that is, an
unsigned value of at least 2^(N-1) or the signed minimum:

| call | constant expression on Clang | constant expression on GCC 16 | runtime result |
|---|---|---|---|
| `to_chars(u8{127}, 2)` (control) | yes | yes | 7 characters |
| `to_chars(u8{255}, 10)`, `to_chars(u8{255}, 16)` (controls) | yes | yes | correct |
| `to_chars(u8{128}, 2)`, `to_chars(u8{255}, 2)`, `to_chars(sat_u8{200}, 2)` | no | yes | 8 characters |
| `to_chars(i8{-128}, 2)` | no | yes | 9 characters |
| `to_chars(u16{32768}, 2)`, `to_chars(i16{-32768}, 2)` | no | yes | 16, 17 characters |
| `to_chars(u32{0x80000000}, 2)`, `to_chars(i32{INT32_MIN}, 2)` | no | yes | 32, 33 characters |
| `to_chars(u64{UINT64_MAX}, 2)`, `to_chars(i64{INT64_MIN}, 2)` | no | yes | 64, 65 characters |
| `to_chars(u128{2^128-1}, 2)`, `to_chars(i128{-2^127}, 2)` | no | yes | 128, 129 characters |

Clang's own diagnostic for a `static_assert` on `to_chars(u8{255}, base 2)`. The reproducer
contains that assertion behind a macro:
`review/harness/bin/sn-cxx clang-O2 review/findings/L01-F1-04/repro.cpp -o /tmp/r -DSN_SHOW_DIAGNOSTIC`
fails with

```
error: static assertion expression is not an integral constant expression
boost/charconv/detail/to_chars_integer_impl.hpp:394:21: note: cannot refer to element -1 of array
of 8 elements in a constant expression
  394 |                 *end-- = static_cast<char>(zero + (unsigned_value & 1U)); // 1<<1 - 1
```

The same command with `gcc-O2` builds.

`to_chars_integer_impl` declares `char buffer[sizeof(Unsigned_Integer) * CHAR_BIT]`, starts `end` at
the last element and writes each digit with `*end--`. After the N-th digit `end` is decremented to
one element before `buffer`. Forming that pointer is undefined behavior; it is never dereferenced.

The same statements run in a runtime call in every config, GCC included. The runtime results are
correct in all configs, and UBSan and ASan report nothing. GCC's constant evaluator accepts the
calls, so the observable effect is limited to Clang: a `constexpr` or `static_assert` use of
`to_chars` in base 2 fails to compile for these values.

The reproducer uses `SN_IS_CONSTANT` from `review/harness/oracle/constexpr_probe.hpp` and prints one
`VIOLATION` line per call that is not a constant expression. It also checks the runtime length.

Marked `upstream: charconv`: the defect is in Boost.Charconv (`to_chars_integer_impl.hpp:386-449`,
reached from `include/boost/safe_numbers/charconv.hpp:38` and, for the 128-bit types, from
`boost/int128/charconv.hpp:295` and `:309`). safe_numbers relies on it for the documented
`constexpr`.

## Reproduce

review/findings/L01-F1-04/run.sh
