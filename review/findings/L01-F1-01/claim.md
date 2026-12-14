---
id: L01-F1-01
lane: L01
framing: F1
title: Stream extraction into an 8-bit type stores an out-of-range number truncated to 8 bits with the stream still good
contract: C.IO.IN.4
class: soundness
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: D-08
---
## Expected (per contract)

C.IO.IN.4 (ANSWERED(Q-07)), item (1): "A number that does not fit the target type must fail: the
extraction sets the stream's fail bit or throws `std::domain_error` (either is accepted). It must
never store a truncated or wrapped value with the stream still good. This holds for every width,
and in particular for the 8-bit types, which are read through a 32-bit temporary: "300" into `u8`,
"200" and "-200" into `i8`."

Item (4): "Bounded targets: a number outside `[Min, Max]` throws `std::domain_error`."

C.POLICY.CONV.1: the policy of the type does not change the response of `operator>>`.

## Observed

Every target whose underlying type is `std::uint8_t` or `std::int8_t` stores the low 8 bits of the
number. `is.fail()` is false and nothing is thrown.

| target | text | stored | fail bit | exception |
|---|---|---|---|---|
| `u8` | `"256"` | 0 | clear | none |
| `u8` | `"300"` | 44 | clear | none |
| `u8` | `"4294967295"` | 255 | clear | none |
| `i8` | `"128"` | -128 | clear | none |
| `i8` | `"200"` | -56 | clear | none |
| `i8` | `"-129"` | 127 | clear | none |
| `i8` | `"-200"` | 56 | clear | none |
| `sat_u8`, `strict_u8`, `basic_u8<handler>` | `"300"` | 44 | clear | none |
| `sat_i8` | `"200"` | -56 | clear | none |
| `bounded_uint<0U, 200U>` | `"300"` | 44 | clear | none |
| `bounded_uint<0U, 200U>` | `"456"` | 200 | clear | none |
| `bounded_int<-100, 100>` | `"300"` | 44 | clear | none |
| `bounded_int<-100, 100>` | `"-246"` | 10 | clear | none |

For the bounded rows the number is outside `[Min, Max]`, but its low 8 bits are inside, so the
domain check of the bounded constructor passes on the truncated value.

Controls in the same program: `u8 >> "255"` stores 255 and `i8 >> "-128"` stores -128.

Code: `include/boost/safe_numbers/iostream.hpp:40-51` reads a `std::uint32_t` (or `std::int32_t`)
and assigns `static_cast<LibType>(static_cast<std::uint8_t>(temp))` without a range check.

The 16, 32 and 64-bit targets are not affected: the standard extraction of the underlying type
sets the fail bit for them (checked for `u16`, `i16`, `u32`, `i32`, `u64`, `i64` one past each
limit, with libstdc++ and libc++).

## Reproduce

review/findings/L01-F1-01/run.sh
