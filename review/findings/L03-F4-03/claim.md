---
id: L03-F4-03
lane: L03
framing: F4
title: from_be_bytes<T>(to_be_bytes(x)), the round trip of the contract, does not compile (nor the le and ne forms); from_*_bytes accept only an argument of the exact type std::span<const std::byte, N>, so a std::array and a span of mutable bytes are rejected
contract: C.CONV.BYTES.3
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.CONV.BYTES.3 (DOC), title "from byte spans", applies to `from_be_bytes<T> from_le_bytes<T>
from_ne_bytes<T>`: "With a fixed extent equal to `sizeof(T)`: returns the value. With a fixed extent
that differs: compile error (`static_assert`). With a dynamic extent: throws `std::domain_error` when
`bytes.size() != sizeof(T)`, otherwise returns the value. `from_X_bytes(to_X_bytes(x)) == x`."

C.CONV.BYTES.2 (DOC): `to_be_bytes to_le_bytes to_ne_bytes` "Return
`std::array<std::byte, sizeof(T)>`".

doc/modules/ROOT/pages/byte_conversions.adoc, the same text for the three functions (:146-169,
:200-223, :256-279):

- "Reconstructs a safe integer value from a big-endian byte array."
- "A span of bytes in big-endian order. May have a fixed extent or `std::dynamic_extent`."
- "**Fixed extent matches `sizeof(T)`**: Compiles and executes normally."
- "**Dynamic extent**: Checks at runtime and throws `std::domain_error` if the sizes do not match."

The synopsis on the same page declares the parameter as `const std::span<const std::byte, N> bytes`.

## Observed

The functions are declared
`template <non_bounded_integral_library_type T, std::size_t N> from_be_bytes(const std::span<const std::byte, N> bytes)`
(`include/boost/safe_numbers/byte_conversions.hpp:70-71`, `:112-113`, `:160-161`). `N` is deduced
from the argument, and template argument deduction applies no conversion, so an argument that is
not itself a `std::span<const std::byte, N>` leaves the call without a viable candidate.

Each row is a separate build of `repro.cpp` (`-DSN_FORM=n`) and each fails to compile, in all ten
configs:

| form | call | argument |
|---|---|---|
| 1 | `from_be_bytes<u32>(to_be_bytes(x))` | the `std::array<std::byte, 4>` returned by `to_be_bytes` |
| 2 | `from_le_bytes<u32>(to_le_bytes(x))` | the array returned by `to_le_bytes` |
| 3 | `from_ne_bytes<u32>(to_ne_bytes(x))` | the array returned by `to_ne_bytes` |
| 4 | `from_be_bytes<u32>(bytes)` | `std::span<std::byte, 4>` over a `std::array<std::byte, 4>` |
| 5 | `from_be_bytes<u32>(bytes)` | `std::span<std::byte>` over a `std::vector<std::byte>` |
| 6 | `from_le_bytes<u32>(bytes)` | `std::span<std::byte, 4>` |
| 7 | `from_ne_bytes<u32>(bytes)` | `std::span<std::byte>` |

Diagnostics:

- form 1, GCC 16.2: `error: no matching function for call to 'from_be_bytes<boost::safe_numbers::u32>(std::array<std::byte, 4>)'`
- form 4, GCC 16.2: `error: no matching function for call to
  'from_be_bytes<boost::safe_numbers::u32>(const std::span<std::byte, 4>&)'`
- form 4, Apple Clang 21: `error: no matching function for call to 'from_be_bytes'`, with
  `byte_conversions.hpp:71:61: note: candidate template ignored: could not match 'const std::byte'
  against 'std::byte'`

Control, checked by `run.sh` in every config: the same TU without `SN_FORM` calls the functions with
`std::span<const std::byte, 4>` and `std::span<const std::byte>` over the same bytes; it builds,
returns the values and throws `std::domain_error` for a span of 3 bytes.

If a form builds, the reproducer checks the value and, for the dynamic forms, that a span of 3
bytes throws `std::domain_error`.

Further observations, not part of the reproducer (gcc-O2 and clang-O2, `-fsyntax-only`):

- Also rejected: a `std::array<std::byte, 4>` lvalue (const or not), a `std::vector<std::byte>`, a
  `std::byte[4]`, `std::span {buffer}` with a non-const `buffer`, and `s.first<4>()` of a
  `std::span<std::byte>`.
- Accepted: `std::span<const std::byte, 4> {bytes}` (the form of examples/byte_conversions.cpp),
  `std::span<const std::byte>`, `std::span {const_array}`, `std::as_bytes(std::span {buffer})`, and the
  call with both template arguments given, `from_be_bytes<u32, 4>(to_be_bytes(x))`.

## Reproduce

review/findings/L03-F4-03/run.sh
