---
id: L08-F1-03
lane: L08
framing: F1
title: partial_load and partial_store use all N lanes instead of min(size, N) when the size or count type is narrower than int and cannot represent N (8-bit size type with N >= 256, 8-bit difference type with N >= 128), so lanes are not zero filled and elements beyond the range are overwritten
contract: C.SIMD.LOAD.1
class: soundness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

C.SIMD.LOAD.1 (Status DOC, doc/modules/ROOT/pages/simd.adoc:182-190, :207-215): "`partial_load`
reads `min(size, N)` elements and zero fills the remaining lanes. `partial_store` writes
`min(size, N)` lanes and nothing beyond." simd.adoc:209: the loads and stores take "contiguous
ranges of exactly the element type (`std::array`, `std::vector`, `std::span`, built-in arrays), or
an iterator and a count"; the synopsis (simd.adoc:185-190) declares them for any range `R&&` and
for any iterator `It` with `std::iter_difference_t<It> n`.

The library accepts every type for which `std::data` and `std::size` work
(`impl::contiguous_sized_range`, `detail/simd/vec.hpp:707-715`) and every
`std::contiguous_iterator`. So for a range whose `size()` is 100 and `V = simd::vec<u8, 300>`:

- `partial_load<V>(range)`: lanes 0 to 99 are the elements, lanes 100 to 299 are 0;
- `partial_store(v, range)`: elements 0 to 99 are written, no other element is touched;

and the same for `partial_load<V>(first, 50)` and `partial_store(v, first, 50)` with
`V = simd::vec<u8, 200>`, whatever integer type `size()` returns and whatever the iterator's
difference type is.

## Observed

All ten configs. The range is a fixed capacity buffer of 512 constructed elements whose `size()`
returns `std::uint8_t` (value 100); elements from index 100 on hold 238. The iterator is a
`std::contiguous_iterator` (checked by `static_assert`) with `difference_type = std::int8_t`.

```
VIOLATION: partial_load<vec<u8, 300>> of a range with size() == 100 (size type std::uint8_t): lane 100 is 238, documented 0
VIOLATION: partial_store(vec<u8, 300>, range with size() == 100 (size type std::uint8_t)): element 100 is 7, documented 238 (elements written beyond size())
VIOLATION: partial_load<vec<u8, 256>> of a range with size() == 100 (size type std::uint8_t): lane 100 is 238, documented 0
VIOLATION: partial_store(vec<u8, 256>, range with size() == 100 (size type std::uint8_t)): element 100 is 7, documented 238 (elements written beyond size())
VIOLATION: partial_load<vec<u8, 128>>(iterator with an 8-bit difference type, 50): lane 50 is 238, documented 0
VIOLATION: partial_store(vec<u8, 128>, iterator with an 8-bit difference type, 50): element 50 is 7, documented 238 (elements written beyond the count)
VIOLATION: partial_load<vec<u8, 200>>(iterator with an 8-bit difference type, 50): lane 50 is 238, documented 0
VIOLATION: partial_store(vec<u8, 200>, iterator with an 8-bit difference type, 50): element 50 is 7, documented 238 (elements written beyond the count)
```

`partial_load` returns the elements behind the range instead of zeros, and `partial_store` writes
all N lanes. In the reproducer those accesses stay inside the 512 element storage, so the program
itself has no undefined behavior; with a buffer that ends at `size()` the same calls read and
write past its end.

Controls in the same program, all as documented: `std::size_t` size type with N = 300;
`std::uint8_t` size type with N = 200; the 8-bit iterator with N = 100.

Reach: the four range types the docs name (`std::array`, `std::vector`, `std::span`, built-in
arrays) cannot trigger it, because `std::size` returns `std::size_t` for them and their iterators
have a `std::ptrdiff_t` difference type. Boost.Container's `stored_size<std::uint8_t>` option does
not trigger it either (`size()` still returns an 8 byte type; checked). The trigger is a user
defined range or iterator with an 8-bit size or difference type together with a lane count of at
least 256 or 128. A 16-bit size type needs N >= 65536 (not built).

Fact about the cause: `impl::clamp_count` (`detail/simd/vec.hpp:750-762`) compares
`n < static_cast<R>(lanes)`, where `R` is the type of `std::size(r)` or the iterator's difference
type. `static_cast<std::uint8_t>(300)` is 44 and `static_cast<std::uint8_t>(256)` is 0, so a size
of 100 is not below it and the function returns `lanes`. `static_cast<std::int8_t>(200)` is -56 and
`static_cast<std::int8_t>(128)` is -128, so no count from 0 up is below it.

## Reproduce
review/findings/L08-F1-03/run.sh
