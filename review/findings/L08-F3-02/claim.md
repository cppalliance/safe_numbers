---
id: L08-F3-02
lane: L08
framing: F4
title: The six simd::vec comparisons do not compile with an operand that converts implicitly to the same vec (std::reference_wrapper), although vec.hpp declares them as hidden friends "so that implicit conversions (e.g. from std::reference_wrapper) work" and the scalar types accept that operand
contract: SPEC-GAP
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L10-F4-02                   # same family (a template defeats the implicit conversion), other code
---
## Expected (per contract)

SPEC-GAP. simd.adoc does not mention operands that convert to a vector, and C.SIMD.MIX.1 lists only
"two vectors of the same element type and lane count, or a vector and one value of its element
type". The closest statements:

- `include/boost/safe_numbers/detail/simd/vec.hpp:283-284`, above the six comparison operators of
  `vec`: "Same-type comparisons are hidden friends so that implicit conversions (e.g. from
  std::reference_wrapper) work. Each returns a per lane mask."
- C.API.REFWRAP.1 (Status DERIVED; applies to the same-type operators of U, S, F and the bounded
  types, not to `simd::vec`): "an operand of type `std::reference_wrapper<T>` (or
  `std::reference_wrapper<const T>`) converts implicitly to `T` and the operation behaves as for `T`."
  Source: test/test_reference_wrapper_operators.cpp (which has no `simd::vec` case) and
  `detail/unsigned_integer_basis.hpp:80-81`.
- `vec.hpp:449-451`: "vec op T and T op vec broadcast the element. Every other mix is a compile
  error, as in the scalar types: [...] built-in or other non-element operands."

Expectation used by the reproducer (the first statement): for `a` and `b` of type
`simd::vec<u32, 4>`, `a == std::cref(b)`, `a != std::cref(b)`, `a < std::cref(b)`,
`a <= std::cref(b)`, `a > std::cref(b)`, `a >= std::cref(b)` and `std::cref(b) == a` compile and
return the mask of the unwrapped comparison.

## Observed

Every config: the translation unit does not compile. GCC 16.2:

```
include/boost/safe_numbers/detail/simd/vec.hpp:494:27: error: static assertion failed: Can not
  perform equality between a simd::vec and a type other than its element type
```

and the same for "inequality" and "comparison"; with the wrapper on the left the message is "Can
not perform equality between a type other than the element type and a simd::vec". Apple Clang 21
reports the same static assertions (`vec.hpp:508-513`).

Facts about the cause, from the header:

- For `a == std::cref(b)` three candidates are found. The hidden friend
  `operator==(const vec&, const vec&)` (`vec.hpp:285`) needs a user-defined conversion for the second
  argument. The broadcast template `operator==(const vec<T, N>&, const T&)` (`vec.hpp:476-481`) is
  not viable (`T` is deduced as two types). The template
  `operator==(const vec<T, N>&, const U&)` with `requires (!std::is_same_v<U, T> && !is_vec_v<U>)`
  (`vec.hpp:490-497`) deduces `U = std::reference_wrapper<const vec>`, is an exact match and is
  chosen. Its body is the `static_assert`.
- That template accepts every operand type that is neither `T` nor a `vec`, so no implicit
  conversion to `vec` can ever reach the hidden friends.

Controls (build and pass in every config, `repro.cpp` with `-DCONTROL`): the same seven comparisons
with the unwrapped vector, and for the scalar element type `x < std::cref(y)`, `x == std::cref(y)`
and `x + std::cref(y)` with `x`, `y` of type `u32`.

Also observed, not part of the reproducer: `a + std::ref(b)` is rejected in the same way
("Can not perform addition between a simd::vec and a type other than its element type"). The
arithmetic operators of `vec` are namespace scope templates, not hidden friends, and no comment
claims the conversion for them; the scalar `u32 + std::ref(u32)` compiles.

## Reproduce
review/findings/L08-F3-02/run.sh

Step 1 builds and runs the control (`-DCONTROL`; exit 2 if it fails). Step 2 builds `repro.cpp`
as is. This is a "valid use is rejected" finding: a build that fails on the static assertion quoted
above exits 1; a build that succeeds runs the lane checks.
