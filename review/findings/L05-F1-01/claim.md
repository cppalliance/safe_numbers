---
id: L05-F1-01
lane: L05
framing: F1
title: On the Windows intrinsic branch (cl.exe x64 and x86, needs-msvc-confirmation) an overflowing i64 multiplication on a handler type passes 0 to on_error instead of the wrapped product, so the documented wrapping_handler returns 0
contract: C.HANDLER.FALLBACK.1
class: soundness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.HANDLER.FALLBACK.1 (a), DOC: for integer add, sub, mul the value argument of `on_error` is
`wrap(R)`, the exact result modulo `2^N` (doc/modules/ROOT/pages/policies.adoc:170-176: "The value
argument is a defined fallback, chosen so that returning it unchanged gives wrapping semantics";
"Integer add, sub, mul, ...: The two's complement wrapped result").

C.HANDLER.RESULT.1: the value `on_error` returns is the result of the operation
(policies.adoc:167).

C.HANDLER.WIDTH.1: the same rules hold for every width.

C.POLICY.CONSTEXPR.1 and PLAN 2.4: a handler that returns a value gives the same result in
constant evaluation and at runtime.

So with the handler of policies.adoc:145-155 (`wrapping_handler`, which returns its argument) and
`using wrap_i64 = basic_i64<wrapping_handler>;`, `wrap_i64{INT64_MAX} * wrap_i64{2}` must be
`wrap_i64{-2}` on every supported compiler, in both contexts.

## Observed

Scope of the evidence: **this was not run with MSVC.** No compiler on the review host takes the
branch in question, because `detail/config.hpp` selects it with two values it computes only under
`cl.exe`:

- `BOOST_SAFE_NUMBERS_HAS_BUILTIN(x)` is `0` when `__has_builtin` is not defined (config.hpp:14-18);
- `BOOST_SAFENUMBERS_HAS_WINDOWS_X64_INTRIN` is defined for `_M_AMD64` (config.hpp:29-31), and
  `BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN` for `_M_IX86` (config.hpp:36-38).

Under GCC and Clang the reproducer pre-defines the include guard of `detail/config.hpp`, sets
exactly those two values (the x64 pair), and repeats the header's other definitions in their
GCC or Clang host form. `signed_integer_basis.hpp` and every other library header are compiled
unchanged. Under `cl.exe` the same file uses the library as shipped (the preamble is skipped).

Code path (include/boost/safe_numbers/detail/signed_integer_basis.hpp):

- `:1639-1726`: the `signed_intrin_mul` compiled when `__builtin_mul_overflow` is not reported and
  one of the two Windows macros is defined. Its `std::int64_t` branch (`:1676-1725`) stores
  `result = 0` on each of its four overflow and underflow paths (`:1690`, `:1698`, `:1709`, `:1717`).
- `:1943-1970`: `signed_mul_helper::apply` calls it at runtime for every non-128-bit basis.
- `:1921-1931`: for a handler policy the helper passes that `result` to `on_error` as the fallback.
- `:1801-1816`: constant evaluation runs `signed_no_intrin_mul`, which stores the wrapped product.

Result through that branch, identical in all ten configs of the review host:

| Expression (`wrap_i64 = basic_i64<wrapping_handler>`) | Runtime | `wrap(R)` | Constant evaluation |
|---|---|---|---|
| `{9223372036854775807} * {2}` | 0 | -2 | -2 |
| `{-9223372036854775808} * {-1}` | 0 | -9223372036854775808 | -9223372036854775808 |
| `{3037000500} * {3037000500}` | 0 | -9223372036709301616 | -9223372036709301616 |
| `{-3037000500} * {3037000500}` | 0 | 9223372036709301616 | 9223372036709301616 |
| `{9223372036854775807} * {9223372036854775807}` | 0 | 1 | 1 |
| `{-9223372036854775808} * {3}` | 0 | -9223372036854775808 | -9223372036854775808 |

`on_error` is called once with kind `overflow` or `underflow` as specified; only the value
argument is wrong. Any handler that uses the fallback is affected (`*`, `*=`).

Through the same branch these deliver the wrapped product or do not use it:
`basic_i8<H>`, `basic_i16<H>`, `basic_i32<H>` (`:1644-1675`), `overflowing_mul` and `checked_mul`
(they call `signed_no_intrin_mul`), `saturate` (the value is overwritten), `throw_exception` and
`strict` (no value), `basic_i128<H>` (routed to `signed_no_intrin_mul`, `:1947-1949`). The
unsigned types do not take a Windows multiplication branch at runtime
(unsigned_integer_basis.hpp:1549). A sweep of every operator, compound assignment and named
function on all ten integer types and all policy forms through the x64 and the x86 macro
(14,125,866 cases each, cpp_int reference; the add and subtract branches need stand-ins for
`_addcarry_u*` and `_subborrow_u*`, which the multiplication reproducer does not) differs only for `i64` handler multiplication
(15,309 cases: operator, `*=`, and the fallback seen by a handler that ignores it). The harness
sweep `review/harness/exhaustive/sweep.cpp` built through the x64 macro in the same way reports 0
mismatches for u8, i8, u16 and i16.

The library's own test of this rule covers 8-bit types only:
test/test_user_defined_handler.cpp:119-136 compares `wrap_u8` products with `overflowing_mul`
("The wrapping handler must match the value component of overflowing_* everywhere"), and the
`wrap_i8` checks (:174-190) do not multiply. No test multiplies a 64-bit handler type outside
SIMD lane comparisons against the scalar operator.

`cl.exe` for 32 and 64 bit targets is a CI toolset of the library (.drone.jsonnet:282-291:
`msvc-14.3` and `msvc-14.5`, `ADDRMD: '32,64'`).

What MSVC confirmation must check:

- that `cl.exe` leaves `__has_builtin` undefined, or reports `__builtin_mul_overflow` as absent,
  so that `:1639` is the branch compiled (the branch exists for that compiler; by reading,
  `clang-cl` defines `__has_builtin`, takes the builtin branch and is not affected);
- the table above with `cl /std:c++20 /EHsc /O2` and `/Od`, x64 and x86, by building
  `repro.cpp` as is.

Outside `sn-matrix`: the same `repro.cpp` built with i686 GCC 14.2 in the local
`clion/alpine-i386/cpp-env:1.0` container (32-bit, no `__int128`, so Boost.Int128 runs its
software paths as it does under `cl.exe`) prints the same table at `-O0` and `-O2`, with the x64
macro and with `BOOST_SAFENUMBERS_HAS_WINDOWS_X86_INTRIN` in its place.

## Reproduce

review/findings/L05-F1-01/run.sh

With MSVC (not run): `cl /std:c++20 /EHsc /I include /I %BOOST_ROOT% review\findings\L05-F1-01\repro.cpp`
