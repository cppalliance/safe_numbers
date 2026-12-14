---
id: L10-F4-04
lane: L10
framing: F4
title: The library headers do not compile when function-like min and max macros are defined before them, which is what <windows.h> does unless NOMINMAX is set; the Boost dependencies compile under the same macros
contract: SPEC-GAP
class: api
proposed-severity: S3
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

No clause covers macro hygiene, so this is filed as SPEC-GAP. The closest statements:

- C.API.HEADERS.1 (DOC): "Each public header compiles on its own."
- The Boost min/max guideline, which the Boost inspect tool enforces: `tools/inspect/doc/inspect.qbk:124-125`
  ("`-minmax`: Checks for violations of the Boost min/max quidelines.") and
  `tools/inspect/src/minmax_check.cpp:93` ("violation of Boost min/max guidelines"), in the Boost tree
  this library lives in. Boost.Config documents the remedy,
  `libs/config/doc/macro_reference.qbk:1152-1161`: "Sometimes you have a function name with the same
  name as a C macro, for example 'min' and 'max' member functions, in which case one can prevent the
  function being expanded as a macro using: `someclass.min BOOST_PREVENT_MACRO_SUBSTITUTION(arg1, arg2);`
  [...] `(someclass.max)(arg1, arg2);`".
- The library applies the remedy in two places only: `random.hpp:66-67`, `:84-85`, `:112-113`, `:122-123`
  (`(std::numeric_limits<SafeT>::min)()`, `auto min BOOST_PREVENT_MACRO_SUBSTITUTION ()`) and
  `detail/float_basis.hpp:2010` (`(std::numeric_limits<T>::max)()`).

`<windows.h>` (minwindef.h) defines `#define max(a,b) (((a) > (b)) ? (a) : (b))` and
`#define min(a,b) (((a) < (b)) ? (a) : (b))` unless `NOMINMAX` is defined. A translation unit that
includes `<windows.h>` and then `<boost/safe_numbers.hpp>` is ordinary user code on Windows and is
expected to compile.

## Observed

`repro.cpp` includes the standard headers and the Boost headers the library depends on, then
defines the two macros exactly as minwindef.h does, then includes `<boost/safe_numbers.hpp>`
(`-DSN_FORM=1`). The build is rejected in all ten configs:

- GCC 16.2: 116 errors of the form
  `include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:509:82: error: macro 'max' requires 2 arguments, but only 1 given`;
- Apple Clang 21: 18 errors of the form
  `include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:509:82: error: too few arguments provided to function-like macro invocation`
  (Clang stops at its error limit).

The 116 GCC errors are unparenthesized `std::numeric_limits<T>::max()`, `::min()`, `std::min(...)` and
`std::max(...)` uses, by file: `detail/signed_integer_basis.hpp` 36, `limits.hpp` 31,
`bounded_integers.hpp` 22, `detail/unsigned_integer_basis.hpp` 13, `literals.hpp` 11,
`detail/float_basis.hpp` 3. (`simd.hpp` is not part of the convenience header and was not built here;
its headers have unparenthesized uses of the same kind.)

Controls, checked by `run.sh` in every config:

- form 0, no macros: builds and returns 0;
- form 2, the macros defined before the Boost dependencies (Boost.Int128, Boost.Charconv,
  Boost.Core, Boost.ThrowException) and no safe_numbers header: builds and returns 0. The
  dependencies are protected; only the safe_numbers headers fail.

Limits of the reproducer and of the claim:

- The macros are defined by hand, not by a real `<windows.h>`, and the host compilers are GCC and
  Clang, not MSVC. The macro definitions are character for character those of minwindef.h, and
  the failure is in the preprocessor, before any compiler-specific code.
- The scenario is outside the C++ standard. [macro.names] says that a translation unit that
  includes a standard library header shall not `#define` a name declared in any standard library
  header, and `min` and `max` are declared in `<algorithm>`. So neither the reproducer nor a TU
  that includes `<windows.h>` without `NOMINMAX` is strictly conforming, and the reproducer breaks
  that rule on purpose: the rule violation is the scenario under test, not an accident of the
  test code. The claim therefore rests on the Boost min/max guideline and on what the Windows SDK
  does, not on the language. A validator who counts only strictly conforming translation units
  as valid usage should read this as S4 (a portability note), not S3.

## Reproduce
review/findings/L10-F4-04/run.sh
