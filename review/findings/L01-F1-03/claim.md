---
id: L01-F1-03
lane: L01
framing: F1
title: Wide stream extraction into u128 and i128 parses non-digit wide characters as digits and stores a number with the stream still good
contract: C.IO.IN.3
class: soundness
proposed-severity: S1
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: int128
---
## Expected (per contract)

C.IO.IN.3 (DOC, iostream.adoc:72-73), for `operator>>` of every library type: "Input that is not a
number sets the stream's fail bit "as with any standard stream extraction" and does not throw".

C.IO.IN.1 (DOC): "A valid number that the target can hold is parsed and stored." Oracle: "round
trip; builtin extraction".

The operators are templates over `charT` (iostream.adoc:23-36; C.IO.OUT.1 says "any `charT`"), so
`std::wistream` is in scope. The reference is the builtin extraction (`unsigned long long`,
`long long`) from the same `std::wistringstream`, and the library's own `u64` and `i64`, which
agree with the builtin on every row.

## Observed

On a `std::wistringstream`, `u128` and `i128` accept any wide character whose low 8 bits are an
ASCII digit (or a hex letter in hex mode, or `-` for `i128`) as that ASCII character:

| target | wide text | stored | fail bit | builtin and `u64`/`i64` |
|---|---|---|---|---|
| `u128` | `L"123"` (control) | 123 | clear | 123 |
| `u128`, `i128` | U+0431 U+0432 U+0433 (three Cyrillic letters) | 123 | clear | fail bit, 0, nothing consumed |
| `u128` | U+0131 (dotless i) | 1 | clear | fail bit, 0 |
| `u128` | `12` then U+0433 | 123 | clear | 12, the letter stays in the stream |
| `i128` | U+012D then `5` | -5 | clear | fail bit, 0 |
| `u128`, `std::hex` | U+0141 (L with stroke) | 10 | clear | fail bit, 0 |

No exception is thrown and `is.fail()` is false, so text that contains no number at all yields a
number.

Code: `include/boost/safe_numbers/iostream.hpp:52-57` forwards to the Boost.Int128 extraction
(`is >> temp` with `temp` a `boost::int128::uint128` or `int128`). That operator copies the token
into a `char` buffer with `*first++ = static_cast<char>(*t_first++)`
(`libs/int128/include/boost/int128/iostream.hpp:64-67`), which keeps only the low byte of each
`wchar_t`, and then parses the narrowed buffer. The 8 to 64-bit types are not affected: they use
the standard `num_get`.

Marked `upstream: int128` because the narrowing is in Boost.Int128; safe_numbers relies on it for
the `u128` and `i128` extraction guarantee.

## Reproduce

review/findings/L01-F1-03/run.sh
