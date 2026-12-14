---
id: L06-F3-05
lane: L06
framing: F2
title: div_ceil and next_multiple_of on a bounded_uint call std::terminate when an intermediate value is outside [Min, Max], although the exact result is inside the domain
contract: C.UTIL.DIVCEIL.1
class: completeness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: D-15
---
## Expected (per contract)

C.UTIL.DIVCEIL.1 (ANSWERED(Q-11)), applies to "every integer safe type (`integral_library_type`; the
page names U and `bounded_uint`)": "`div_ceil(a, b)` returns the smallest integer not less than the
exact quotient. `next_multiple_of(a, b)` returns the smallest `m >= a` with `m % b == 0` [...]; it
returns `a` when `a` is a multiple of `b`". Item (a): "`b == 0`, and a result that cannot be returned
([...] a bounded result outside `[Min, Max]`), must reach the caller as an error through the type's
policy". Item (b): "ending in `std::terminate` is a finding (S2)".

`doc/modules/ROOT/pages/integer_utilities.adoc:308, :337`: "Works with all safe integer types: `u8`,
`u16`, `u32`, `u64`, `u128`, and `bounded_uint<Min, Max>`."

C.UTIL.ABSDIFF.1 item (a) and (b): the same rule for `abs_diff` on a bounded type with `|a - b|`
outside `[Min, Max]`.

PLAN 2.1: when the exact result is representable in the result type, the library must return it
and report no error.

## Observed

The same seven violations in all ten configs (full output compared per config; only the wording
of the terminate message differs between libstdc++ and libc++abi). Each call ran in a forked child.
Type `bounded_uint<10U, 100U>` (the domain excludes 0 and 1):

| call | exact result | outcome |
|---|---|---|
| `div_ceil({100}, {10})` | 10, inside `[10, 100]` | `std::terminate`; in flight: `std::domain_error` "bounded_uint modulo result out of range" |
| `div_ceil({95}, {10})` | 10, inside | `std::terminate`; "bounded_uint division result out of range" |
| `next_multiple_of({50}, {10})` | 50, inside | `std::terminate`; "bounded_uint division result out of range" |
| `next_multiple_of({55}, {10})` | 60, inside | `std::terminate`; "bounded_uint division result out of range" |

`div_ceil` (`include/boost/safe_numbers/integer_utilities.hpp:172-195`) computes `a / b`, `a % b`,
`static_cast<T>(0)` and `T{0 or 1}` as values of the bounded type `T`. The quotient (9), the
remainder (0) and the increment (0 or 1) are outside `[10, 100]`, so a bounded operator or the
checking constructor throws although the final result is representable. Both functions are
`noexcept`, so the exception ends the process. `next_multiple_of` calls `div_ceil` (:197-201).
For a `bounded_uint` whose `Min` is above 0 no call can return, because `static_cast<T>(0)` alone
throws: on `bounded_uint<1U, 100U>`, 0 of 510 sampled `div_ceil` calls returned (gcc-O2).

Results that cannot be returned also end in `std::terminate` instead of reaching the caller:

| call | reason | outcome |
|---|---|---|
| `div_ceil(bounded_uint<0U, 100U>{7}, {0})` | divisor 0 | `std::terminate`; "bounded_uint division by zero" |
| `next_multiple_of(bounded_uint<0U, 100U>{95}, {30})` | exact result 120 above Max | `std::terminate`; "bounded_uint multiplication result out of range" |
| `abs_diff(bounded_uint<10U, 100U>{50}, {45})` | exact result 5 below Min | `std::terminate`; "bounded_uint subtraction result out of range" |

Controls: `div_ceil(bounded_uint<0U, 100U>{7}, {2})` returns 4,
`next_multiple_of(bounded_uint<0U, 100U>{55}, {10})` returns 60 and
`abs_diff(bounded_uint<10U, 100U>{80}, {20})` returns 60.

The second table is the `noexcept` defect that D-15 describes for the scalar types, shown here on
bounded operands. The first table is specific to bounded types and would remain a spurious error
if only the `noexcept` were removed.

## Reproduce

review/findings/L06-F3-05/run.sh
