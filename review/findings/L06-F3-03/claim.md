---
id: L06-F3-03
lane: L06
framing: F3
title: bit_ceil on a bounded_uint returns 0 when the power of two does not fit the underlying type, and bit_ceil and bit_floor call std::terminate when the result is outside [Min, Max]
contract: C.BIT.CEIL.1
class: soundness
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: D-24
---
## Expected (per contract)

C.BIT.CEIL.1 (ANSWERED(Q-12)): "`bit_ceil(x)` returns the smallest power of two not less than `x`."

- Item (b): "for a `bounded_uint`, a `bit_ceil` or `bit_floor` result that lies outside `[Min, Max]`
  must be reported to the caller. It must not be stored in the returned object
  (C.BOUNDED.INVARIANT.1) and the call must not end in `std::terminate`. The `noexcept` of the
  synopsis is therefore not a promise for bounded arguments".
- Item (c): "the exemption of (a) covers the non-bounded types only. For a `bounded_uint`, a `bit_ceil`
  result that is not representable in the underlying type is in scope: undefined behavior or a
  silent wrong value there is S1."

C.BIT.STD.1: for `bit_floor` of a `bounded_uint` whose result is below `Min`, C.BIT.CEIL.1 governs.

## Observed

The same nine violations in all ten configs (full output compared per config; only the wording of
the terminate message differs between libstdc++ and libc++abi). Each call ran in a forked child.

Item (c): the power of two does not fit the underlying type. The call returns normally and the
returned object holds 0. Nothing is thrown and nothing terminates.

| call | exact result | returned |
|---|---|---|
| `bit_ceil(bounded_uint<0U, 255U>{200})` | 256 | 0 |
| `bit_ceil(bounded_uint<0U, 200U>{150})` | 256 | 0 |
| `bit_ceil(bounded_uint<0U, 65535U>{40000})` | 65536 | 0 |
| `bit_ceil(bounded_uint<0U, 4294967295U>{2147483649})` | 4294967296 | 0 |
| `bit_ceil(bounded_uint<0ULL, 18446744073709551615ULL>{9223372036854775809})` | 18446744073709551616 | 0 |

In the second row 0 is inside `[0, 200]` while the exact result 256 is outside it: the domain
check of the returned object passes on a value that is not the result.

Item (b): the result fits the underlying type but lies outside `[Min, Max]`. The checking
constructor throws `std::domain_error` ("bounded_uint value out of range") inside the `noexcept`
function and the process ends in `std::terminate` (SIGABRT).

| call | exact result | outcome |
|---|---|---|
| `bit_ceil(bounded_uint<0U, 50U>{40})` | 64 | `std::terminate` |
| `bit_ceil(bounded_uint<0U, 100000U>{70000})` | 131072 | `std::terminate` |
| `bit_floor(bounded_uint<10U, 20U>{12})` | 8 | `std::terminate` |
| `bit_ceil(bounded_uint<1U, 255U>{200})` | 256 (wraps to 0, and 0 < Min) | `std::terminate` |

Controls: `bit_ceil(bounded_uint<0U, 255U>{100})` returns 128 and `bit_floor` of the same value
returns 64.

Code: `include/boost/safe_numbers/bit.hpp:56-106`. Both functions are declared `noexcept` and
build the result with `UnsignedInt{bit_ceil(static_cast<underlying_type>(x))}` (and the `bit_floor`
equivalent). `boost::core::bit_ceil` yields 0 when the power of two does not fit, and no test is
made before that value goes to the checking constructor.

## Reproduce

review/findings/L06-F3-03/run.sh
