---
id: L11-F4-04
lane: L11
framing: F4
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT on Clang, the report of a caught violation does not say where it is: the compile error names only a line of the library header, and the link error names neither a source line nor the violated precondition, although the page promises the report "at the exact call site, with a message describing the violated precondition"
contract: SPEC-GAP
class: diagnostics
proposed-severity: S4
configs-observed: [clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
---
## Expected (per contract)

No clause of CONTRACT.md states what the diagnostic must contain beyond C.CA.DIAG.1 ("GCC ...
reports every case as a compile error that names the condition ... Clang 14 or later catches the
common cases and may report through a link error against `_compile_assert_fail`"). The closest
doc lines are in doc/modules/ROOT/pages/compile_time_checks.adoc:

- :77 (Benefits) "Bugs that would only show up on a specific runtime input are surfaced at build
  time, at the exact call site, with a message describing the violated precondition."
- :14 "the compiler stops the build and names the problem."
- :90 "*Clang* (14 or later) catches the common cases ..., but ... may report a caught violation
  as a link error against an undefined `+_compile_assert_fail+` symbol rather than a compile
  error."
- C.CA.SCOPE.1 / :88: Clang 14 or later is a supported compiler for the feature.

The page admits the link-error form for Clang. It does not say that the location is lost, in
either form, or that the link-error form loses the message as well. So on Clang the report of
`u32{10} / u32{0}` (the page's first example, a "common case" by :90) is expected to lead to the
line of that expression, as the GCC report does, and to say "division by zero".

## Observed

`repro.cpp` holds the page's first example on a marked line, in a plain function (shape 1) and
inside a `try` block (shape 2). `run.sh` builds each shape with the macro and reads the output of
the failed build.

Apple Clang 21 `-O2` (clang-O2; the same in clang-ubsan, clang-asan and clang-fuzz with Clang 23):

Shape 1, the whole diagnostic apart from the macro expansion notes and the include chain:

```
include/boost/safe_numbers/detail/unsigned_integer_basis.hpp:1749:13: error: call to
'boost::safe_numbers::detail::_compile_assert_fail_6()' declared with 'error' attribute: unsigned division by zero
```

The only mention of the user's file is the include chain ("In file included from ...repro.cpp:1").
Neither the line of the expression (`repro.cpp:21`) nor the function `shares_per_holder()`
appears. `-g` does not change the output (Apple Clang 21, Clang 23.1.7, Clang 18.1.3).

Shape 2, the whole output:

```
Undefined symbols for architecture arm64:
  "boost::safe_numbers::detail::_compile_assert_fail_6()", referenced from:
      shares_per_holder_or_zero() in repro-59fc32.o
      _main in repro-59fc32.o
ld: symbol(s) not found for architecture arm64
```

No source line, and no text that names the precondition: the symbol carries a counter
(`__COUNTER__`, detail/compile_assert.hpp:137-141), whose value depends on the order of the checks
in the headers.

Clang 18.1.3 with GNU ld on Linux aarch64 (local container; `sn-matrix` in the harness set up
there reports the same four `VIOLATION` configs): shape 2 without `-g` gives
"in function `shares_per_holder_or_zero()': repro.cpp:(.text+0xc): undefined reference to
`boost::safe_numbers::detail::_compile_assert_fail_6()'"; with `-g` the linker attributes the
reference to the library, "in function `...div_helper...apply...':
.../detail/unsigned_integer_basis.hpp:1749: undefined reference to ...", and the user's function
is not named either.

GCC 16.2 (every GCC config passes) and GCC 13.3, both shapes: the error text
"unsigned division by zero" and the chain
"inlined from 'boost::safe_numbers::u32 shares_per_holder()' at .../repro.cpp:21:27".

Which operations take the link-error form on Clang (scratch probes, see L11-F4-01 for the sweep):
every operation on a `strict_` type, `div_ceil`, and any diagnosed operation that sits in a `try`
block, in a `noexcept` function or in a function with a live local that has a destructor. A
standalone probe with no library code shows the rule: Clang issues the `error` attribute
diagnostic for a plain call only, and compiles a surviving call that is an `invoke`.

Cause. On GCC the diagnostic carries the inlining chain, which ends at the user's line. Clang
reports the location of the call to the failure function itself, which is the macro expansion
inside the operator helper (detail/compile_assert.hpp:128-135, used at
detail/unsigned_integer_basis.hpp:1749), and adds no inlining chain. The checks are written in the
library's own functions, so "the line it is invoked at" (the header's comment at
compile_assert.hpp:20-21) is a library line for every user.

Harm: none at runtime. In a translation unit with many divisions the Clang user learns that one of
them divides by a constant zero, but not which one; in the link-error form the user learns only
that some check failed in a named function.

## Reproduce
review/findings/L11-F4-04/run.sh

(`run.sh` defines the macro itself and does not run the program. A shape that the config does not
reject is skipped. For a rejected shape the output must name the marked line of `repro.cpp`
outside the include chain and contain the text "division by zero"; otherwise the script prints
the `VIOLATION` line with the first error line of the build.)
