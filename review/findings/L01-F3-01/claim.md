---
id: L01-F3-01
lane: L01
framing: F3
title: std::vformat (and fmt::format with a runtime string) on u128 and i128 with a width of 2^31 or more is a signed integer overflow in the width parser; the wrapped width is used or std::length_error is thrown instead of std::format_error
contract: C.FMT.ERR.1
class: ub
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: int128
---
## Expected (per contract)

PLAN 2.5: UBSan is the oracle for undefined behavior inside the library and the libraries it
relies on (`upstream: int128`). Formatting a `u128` with a format string that is chosen at run
time must not execute a signed integer overflow, whatever the string contains.

For the value channel the clause is C.FMT.ERR.1 (DERIVED), both formatters: "A spec the underlying
formatter rejects is rejected the same way (compile-time format error or `std::format_error`)."
Read literally, "the underlying formatter" of `u128` is the Boost.Int128 formatter itself, which
does not reject the spec, so the clause alone does not decide the rows below. The reference used
here is the one C.FMT.STD.1 (DOC) names as its oracle, "`std::format` on the underlying value",
and the docs' "same as built-in integer types" (doc/modules/ROOT/pages/format.adoc:49; :14, :80
and :143 list width among the supported specs for every integer type, `u128` and `i128` included): for the
same runtime spec `unsigned long long` and `unsigned __int128` throw `std::format_error` on
libstdc++ 16 ("invalid width or precision in format-spec") and on libc++ ("The numeric value of
the format specifier is too large"), and so do `u8` to `u64` and `i8` to `i64`, which inherit the
standard parser. A validator who does not accept that reference can still decide the finding on
the UBSan report alone.

## Observed

`std::vformat(spec, std::make_format_args(v))` with `v` a `u128` or an `i128` and a width of 2^31
or more in `spec`:

| spec | `unsigned long long`, `u64` | `u128{7}` | `i128{-7}` |
|---|---|---|---|
| `{:4294967301}` (2^32 + 5) | `std::format_error` | returns `"    7"` | returns `"   -7"` |
| `{:04294967301x}` | `std::format_error` | returns `"00007"` | returns `"-0007"` |
| `{:*<4294967301}` | `std::format_error` | returns `"7****"` | returns `"-7***"` |
| `{:18446744073709551621}` (2^64 + 5) | `std::format_error` | returns `"    7"` | returns `"   -7"` |
| `{:2147483648}` (2^31) | `std::format_error` | throws `std::length_error` | throws `std::length_error` |

Under UBSan (gcc-ubsan, clang-ubsan, clang-fuzz) the first row aborts with

```
boost/int128/format.hpp:153:41: runtime error: signed integer overflow: 429496730 * 10 cannot be represented in type 'int'
```

Not part of the reproducer (it would allocate): `{:99999999999999999999}` returns a string of
1661992959 characters on both standard libraries (seen in a scratch probe).

With a literal format string the same width is rejected at compile time on GCC 16 and Apple
Clang 21, because the overflow happens in constant evaluation ("call to consteval function ... is
not a constant expression"; build `repro.cpp` with `-DL01_F3_01_LITERAL`). The defect is therefore
reachable only with a runtime format string: `std::vformat`, `std::vformat_to`, and
`std::runtime_format` in C++26.

Code: `include/boost/safe_numbers/format.hpp:21-31` inherits `parse` from
`std::formatter<boost::int128::uint128>` / `<int128>`. In Boost.Int128 (commit b00074c),
`include/boost/int128/format.hpp:151-155`:

```cpp
while (it != ctx.end() && *it >= '0' && *it <= '9')
{
    padding_digits = padding_digits * 10 + (*it - '0');
    ++it;
}
```

`padding_digits` is an `int` with no bound. A wrapped negative value reaches
`static_cast<std::size_t>(padding_digits)` at `:416-419`, which gives the `std::length_error`.

{fmt}: `include/boost/int128/fmt_format.hpp:151` has the same loop, reached through
`<boost/safe_numbers/fmt_format.hpp>`. With {fmt} 12.2.1 (header only),
`fmt::format(fmt::runtime("{:4294967301}"), u128{7U})` returns `"    7"` and `{:2147483648}` throws
`std::length_error`, where `unsigned long long` and `u64` throw `fmt::format_error("number is too
big")`; clang-ubsan reports `fmt_format.hpp:151:41: runtime error: signed integer overflow`.
Companion (not run by `run.sh`, needs {fmt} on the include path):

```
review/harness/bin/sn-cxx clang-ubsan review/findings/L01-F3-01/repro_fmt.cpp -o /tmp/r -I/opt/homebrew/include && /tmp/r
```

Severity note: the overflow needs a format string chosen at run time, so the proposal is S2 and
not S1. A validator who reads PLAN 3 literally ("UB reachable from valid user code") may rate it S1.

## Reproduce

review/findings/L01-F3-01/run.sh
