---
id: L04-F1-01
lane: L04
framing: F3
title: to_chars in base 2 of a value that uses every bit of its type steps a pointer before its digit buffer; Clang rejects the call in constant evaluation while it succeeds at runtime
contract: C.CHARCONV.TO.1
class: ub
proposed-severity: S2
configs-observed: [clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: charconv
---
## Expected (per contract)

C.CHARCONV.TO.1: `boost::charconv::to_chars(first, last, value, base)` writes the value in `base`
(2 to 36) for every integer safe type, and "The function is `constexpr`"
(doc/modules/ROOT/pages/charconv.adoc:130 shows `constexpr auto to_chars(...)`).
C.UINT.CONSTEXPR.1 and PLAN 2.4: an operation that succeeds evaluates to the same value in constant
evaluation and at runtime. PLAN 2.5: constant evaluation rejects core-language undefined behavior, so
a call the evaluator rejects for that reason has undefined behavior at runtime as well.

So `to_chars(buf, buf + 140, u8{255}, 2)` must be usable in a constant expression and yield the 8
characters `11111111`, as it does at runtime.

## Observed

With Apple Clang 21 and Clang 23, `to_chars` in base 2 is not a constant expression when the value
needs as many binary digits as the type has bits:

- unsigned types: every value with the top bit set (`u8{128}`..`u8{255}`, `u16{65535}`,
  `u32{4294967295}`, `u64{2^64-1}`, `u128{2^128-1}`; policy forms such as `sat_u8{255}` too);
- signed types: the minimum (`i8{-128}`, `i16{-32768}`, `i32{-2^31}`, `i64{-2^63}`, `i128{-2^127}`).

Clang's diagnostic for `u8{255}`:

```
boost/charconv/detail/to_chars_integer_impl.hpp:394:21: note: cannot refer to element -1 of array of 8 elements in a constant expression
  394 |                 *end-- = static_cast<char>(zero + (unsigned_value & 1U)); // 1<<1 - 1
note: in call to 'to_chars_integer_impl<unsigned char, unsigned char>(&buf[0], &buf[150], 255, 2)'
include/boost/safe_numbers/charconv.hpp:38:12: note: in call to 'to_chars(&buf[0], &buf[150], 255, 2)'
```

The internal buffer has `sizeof(T) * CHAR_BIT` elements and is filled from the back with `*end--`.
After the digit for the top bit is stored in element 0, the post-decrement forms a pointer to
element -1, which is undefined behavior ([expr.add]) whether or not it is dereferenced.

Facts about the other side of the differential:

- At runtime the same calls return `ec == std::errc{}` and the correct text in every config
  (gcc-O0, gcc-O2, gcc-ubsan, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz); no sanitizer
  reports the pointer step.
- GCC 16 accepts the calls in constant evaluation and yields the correct text.
- Controls in the reproducer: `u8{127}` and `i8{-127}` in base 2, and `u8{255}` in bases 3, 10 and
  16, are constant expressions on both compilers. Only base 2 is affected (the widest text per bit).
- `from_chars` is not affected.

The reproducer uses the constant-evaluability probe (`SN_IS_CONSTANT`) so that it builds in every
config; it prints one `VIOLATION` line per call that is not a constant expression and checks the
runtime text of each call.

## Reproduce
review/findings/L04-F1-01/run.sh clang-O2

(`run.sh` defaults to gcc-O2, where the contract holds; every clang config reports the violation.)
