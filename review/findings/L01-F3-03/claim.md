---
id: L01-F3-03
lane: L01
framing: F3
title: Floating-point to_chars with a precision within 6 of INT_MAX (scientific) or within 309 of INT_MAX (fixed) overflows a signed int in the size computation; with a buffer that holds the text the call returns value_too_large (GCC build) or success with "1.5e+00" (Clang build)
contract: C.CHARCONV.FLOAT.1
class: ub
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: charconv
---
## Expected (per contract)

C.CHARCONV.FLOAT.1 (DOC; ANSWERED(Q-06)): "the third `to_chars` overload takes a precision. The
result structs are as for integers."

C.CHARCONV.TO.1 (DOC), which defines those results: "On success `ptr` is one past the last
character written and `ec == std::errc{}`. When the buffer is too small
`ec == std::errc::value_too_large` and `ptr == last`."

doc/modules/ROOT/pages/charconv.adoc:220 and :230: `precision` is "the number of digits to emit
(significant or fractional, depending on `fmt`)". No upper limit is documented, and the parameter
is an `int`.

So `to_chars(first, last, f64{1.5}, chars_format::scientific, INT_MAX)` must write `1.`, then
INT_MAX digits, then `e+00` (2^31 + 5 characters) when the buffer holds them, and return
`value_too_large` otherwise.

PLAN 2.5: UBSan is the oracle for undefined behavior. PLAN 2.4: GCC and Clang must agree on the
value and on error versus no error.

## Observed

1. Undefined behavior. With a UBSan-instrumented Boost.Charconv (config clang-fuzz), a call with a
   64 byte buffer already reports

   ```
   boost/charconv/detail/dragonbox/floff.hpp:1530:42: runtime error: signed integer overflow: 2147483647 + 1 cannot be represented in type 'int'
   ```

   A scratch sweep over `scientific` and `fixed`, precisions INT_MAX - k for k < 700 and ten
   values reported seven sites, all in the same function: `floff.hpp:1530:42`, `:1538:59`,
   `:1538:83`, `:1556:46`, `:1556:76`, `:1560:63`, `:1623:88`. `general` and `hex` gave no report,
   and neither did negative precisions (INT_MIN + k).

2. Consequence with a buffer of 2^31 + 4096 bytes, `f64{1.5}`:

   | format, precision | characters needed | GCC 16 build of Boost.Charconv | Apple Clang 21 build |
   |---|---|---|---|
   | `scientific`, INT_MAX | 2147483653 | `value_too_large`, `ptr == last` | ok, 7 characters `1.5e+00` |
   | `scientific`, INT_MAX - 1 (scratch) | 2147483652 | `value_too_large` | ok, 2147483652 characters |
   | `scientific`, INT_MAX - 5 (scratch) | 2147483648 | `value_too_large` | ok, 2147483648 characters |
   | `fixed`, INT_MAX (scratch) | 2147483649 | `value_too_large` | ok, 2147483649 characters |
   | `fixed`, INT_MAX - 1 (scratch) | 2147483648 | `value_too_large` | ok, 2147483648 characters |
   | `scientific`, INT_MAX - 100 (control, in the reproducer) | 2147483553 | ok, 2147483553 characters | ok, 2147483553 characters |
   | `hex`, INT_MAX (scratch) | 2147483652 | ok, 2147483652 characters | ok, 2147483652 characters |

   The first row is the reproducer's violation: the GCC build reports an error for a buffer that
   holds the text, and the Clang build returns success with a text that has 1 digit after the point
   instead of INT_MAX. The two compilers disagree, as expected of undefined behavior.

3. With buffers of 0 to 700 bytes every result is in contract (`value_too_large`, `ptr == last`)
   on GCC and Clang at -O0 and -O2 (273000 calls in a scratch sweep). The overflow is then visible
   only to a sanitizer. This is why the proposed severity is S3; a validator who reads PLAN 3
   literally ("UB reachable from valid user code") may rate it higher.

Code: the wrapper (`include/boost/safe_numbers/charconv.hpp:62-68`) forwards `precision`
unchanged. In Boost.Charconv (commit aa2bcaf), `include/boost/charconv/detail/dragonbox/floff.hpp`:

```cpp
remaining_digits = precision + 1;                                                   // :1530
...
static_cast<std::size_t>(remaining_digits + exponent_print_length + (precision != 0 ? 1 : 0));   // :1537-1538
...
remaining_digits = precision + decimal_exponent_normalized + 1;                     // :1556 (fixed)
static_cast<std::size_t>(remaining_digits + (precision != 0 ? 1 : 0));              // :1559-1560
...
auto minimum_required_buffer_size = static_cast<std::size_t>(precision + 2);        // :1623
```

All operands are `int`; the sums are converted to `std::size_t` only after they have overflowed.

The reproducer allocates 2^31 + 4096 bytes with `std::malloc` and its control row writes about
2 GiB into them. It reads back only the first 6 and the last 5 characters of the control text.

## Reproduce

review/findings/L01-F3-03/run.sh
