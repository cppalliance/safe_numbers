---
id: L11-F4-02
lane: L11
framing: F4
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, GCC at -O2 builds a main() that holds five constant violations in try blocks (the BOOST_TEST_THROWS(x / u32{0}, ...) shape that the page says becomes a build error) without any diagnostic; at -Os and -Oz the page's examples are lost next to one more use of the operator, and at -Og none is diagnosed
contract: C.CA.DIAG.1
class: diagnostics
proposed-severity: S3
configs-observed: [gcc-O2, gcc-ubsan, gcc-ca, simd-array]
upstream: none
---
## Expected (per contract)

C.CA.DIAG.1 (DOC): "A build error is produced when a constant operand: (a) makes the divisor zero
in `/` or `%` ... (c) shifts past the type width on U ... (d) overflows or underflows `+ - *` ...
GCC is the reference: it reports every case as a compile error that names the condition".

C.CA.SCOPE.1 (DOC): "Active only on GCC, or Clang 14 or later, with optimization (`-O1` or
higher). Inert at `-O0` and on MSVC."

doc/modules/ROOT/pages/compile_time_checks.adoc:

- :62-73 the listing: :66-69 four examples, each marked "build error", and :71
  `u32 ok(u32 a, u32 b) { return a / b; }  // fine: runtime operands, no check emitted`.
- :88 "GCC, or Clang 14 or later, with optimization enabled (`-O1` or higher)."
- :89 "*GCC* reports every case as a clean compile error that names the condition, and is the
  reference toolset for the diagnostic."
- :90 the hedge "more conservative through deep call chains" is made for Clang only.
- :94-99 (CAUTION) "Because the check fires on any provably constant violation, code that
  deliberately exercises a runtime error path with constant operands will fail to build with the
  feature on. A test such as `BOOST_TEST_THROWS(x / u32{0}, std::domain_error)` constructs a
  constant zero divisor, so it becomes a build error rather than a caught exception."
- :130 for CMake "an optimized build type (`Release` or `RelWithDebInfo`) is required for the
  checks to be active"; both use `-O2` or `-O3` with GCC.
- :18 limits the feature to "values the optimizer can prove are constant". In the programs below
  both operands of every violation are literals in the statement itself.

So with GCC at `-O2` and the macro defined, a `main` that holds tests of the documented exceptions
with constant operands, in the form the CAUTION describes, must be a build error, however many
such tests it holds.

## Observed

`repro.cpp` is a `main` with `SN_LINES` statements of the form
`try { static_cast<void>(u32{10} / u32{0}); ++returned; } catch (const std::domain_error&) { ++caught; }`
(what `BOOST_TEST_THROWS` expands to, without Boost.Core). `run.sh` defines the macro in every
config.

### A. GCC at `-O2` and `-O3`: several violations in `main`

GCC 16.2 (darwin-arm64), `-O2`, macro defined (gcc-O2, gcc-ca, simd-array; gcc-ubsan is the same):

| Operator | one violation in `main` (control) | five violations in `main` |
|---|---|---|
| `u32{10} / u32{0}` and four more `u32 / u32{0}` | compile error "unsigned division by zero" | builds; at runtime 5 threw, 0 returned |
| `u8{200} + u8{100}` and four more overflowing `u8` sums | compile error "unsigned addition overflow" | builds; 5 threw |
| `u32{1} << u32{40}` and four more shifts past the width | compile error "unsigned left shift past type width" | builds; 5 threw |

The same five-line programs (scratch runs with the same source layout, outside `run.sh`):

- also build at `-O2` for five `i32{INT32_MAX} + i32{k}`, five `u32` subtractions below zero and
  five overflowing `u32` products;
- also build when the five lines sit in a `static` function that `main` calls once;
- are rejected with five errors when the lines sit in a function with external linkage;
- at `-O3`: the division, shift and signed addition programs build; the `u32` subtraction program
  gets 3 of its 5 errors;
- at `-O1`: every program is rejected with all five errors;
- with `BOOST_TEST_THROWS` from Boost.Core in place of the local macro: five lines of
  `x / u32{0}` and `x % u32{0}`, four `u8` additions, four shifts build at `-O2` and the program
  prints "No errors detected."; a file with three such division and modulo lines gets one error.

The `-O2` assembly of `main` for the division program shows the operands as constants next to an
out-of-line call, five times:
`mov w1, 0` / `mov w0, 10` / `bl div_helper<throw_exception, unsigned int>::apply(...)`.

GCC 13.3 on Linux aarch64 (local container `clion/ubuntu-arm64/cpp-env:1.0`), same source: five
`u8` additions and five shifts in `main` or in a `static` function build at `-O2` and `-O3`, and
the division, addition and shift programs build at `-O1` as well. With the harness set up inside
that container (`sn-setup`, `sn-matrix`): `VIOLATION` in gcc-O2, gcc-ubsan, gcc-ca and simd-array.

Apple Clang 21 `-O2` rejects all of these programs (at link time); `run.sh` does not compare Clang.

### B. GCC at `-Os` and `-Oz`: one violation next to another use of the operator

One violation in `main` plus one function `u32 ok(u32 a, u32 b) { return a / b; }` (the page's own
`ok()`), GCC 16.2:

| Example | alone, `-Os` or `-Oz` | next to one runtime use of the operator, `-Os` or `-Oz` |
|---|---|---|
| `u32{10} / u32{0}` | rejected | builds; throws "Unsigned u32 division by zero" |
| `u8{200} + u8{100}` | rejected | builds; throws "Overflow detected in u8 addition" |
| `u32{1} << u32{40}` | rejected | builds; throws "Left shift past the end of u32 type width" |

The listing of the page as one file (:62-73): GCC 16.2 at `-O1`, `-O2`, `-O3` reports four errors;
at `-Os` and `-Oz` three, `bad_div` is lost because `ok()` of the same listing divides `u32`.
Without another use, all 392 forms of C.CA.DIAG.1 tried on the 8 to 64 bit types are rejected at
`-Os` and `-Oz`, so one example tried on its own shows the feature working. GCC 13.3 on Linux:
three of the four examples build at `-Os` next to one other use.

### C. GCC at `-Og`: nothing is diagnosed

At `-Og` each of the four examples of the page builds, alone or not (GCC 16.2 and GCC 13.3), and
the page's listing compiles without an error.

In B and C the program prints "the header compiled the checks in": `-Os`, `-Oz` and `-Og` define
`__OPTIMIZE__`, which is the header's only condition
(include/boost/safe_numbers/detail/compile_assert.hpp:58-61). The page does not name these
levels; whether they fall under "`-O1` or higher" is for the validator to weigh. Part A is at the
levels the page names.

### Cause

Each check sits inside an operator helper (`div_helper::apply`, `add_helper::apply`, ...) and
tests `__builtin_constant_p` of the helper's own parameters, so it can fire only after GCC has
inlined the helper into the function that holds the constants. In part A the assembly shows that
GCC left the helper out of line (five calls with constant arguments); the same holds for the
`-Os` programs of part B. For `-Og` only the outcome was observed (nothing is diagnosed); why was
not isolated. The library's own tests of the feature force
`<optimization>speed <inlining>full` and hold one violation per file (test/Jamfile:163-174;
test/compile_fail_ca_*.cpp).

L05-F2 noted the `-Og` case in its hunt log and did not file it.

## Reproduce
review/findings/L11-F4-02/run.sh

(`run.sh` defines the macro itself. Per operator the control is one violation in `main` at the
level of the config, which must be rejected; in an `-O0` config it is not and the operator is
skipped. Then: A, five violations at the level of the config; B, one violation next to one runtime
use with `-Os` appended; C, one violation with `-Og` appended. A program that builds is run and
prints the `VIOLATION` line, which starts with the part in brackets and ends with the number of
exceptions. `SN_PARTS=A review/findings/L11-F4-02/run.sh gcc-O2` runs part A alone, the case at the
levels the page names. Clang configs exit 0 without comparing.)
