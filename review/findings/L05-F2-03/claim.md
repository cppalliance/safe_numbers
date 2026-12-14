---
id: L05-F2-03
lane: L05
framing: F2
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT on Clang, a shared library that contains a diagnosed operation links without an error, and the operation then ends the process at runtime (undefined _compile_assert_fail symbol) instead of throwing the documented exception
contract: C.CA.NOCHANGE.1
class: completeness
proposed-severity: S2
configs-observed: [clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: L05-F2-01
---
## Expected (per contract)

C.CA.NOCHANGE.1 (applies to "every program that builds with the macro defined"): the feature
"never changes program behavior": runtime results, exceptions and exits are identical with the
macro on and off, and the runtime checks always apply. Doc lines
(doc/modules/ROOT/pages/compile_time_checks.adoc):

- :85 "The runtime checks always apply; this only adds earlier detection for the constant cases
  the optimizer can prove."
- :88 "It is inert at `-O0` and on MSVC, and never changes program behavior."
- :90 "*Clang* (14 or later) catches the common cases ..., but ... may report a caught violation
  as a link error against an undefined `+_compile_assert_fail+` symbol rather than a compile
  error."

C.CA.SCOPE.1 names Clang 14 or later as a supported compiler for the feature.

C.UINT.DIV.1 and C.SINT.DIV.1: division by zero on `u32` and `i32` throws `std::domain_error`.

So a binary built with the macro must either fail to build (the violation is reported) or behave
like the binary built without it: `u32{10U} / u32{0U}` inside a `try` block throws
`std::domain_error`, which the `catch` clause handles.

## Observed

`repro.cpp` built with `-DSN_PLUGIN` is a shared library with two functions. Each runs a division
by zero inside `try { ... } catch (const std::domain_error&) { return -1; }`:

- `sn_plugin_const_div`: `u32 {10U} / u32 {0U}` (constant operands, the page's own example at :66);
- `sn_plugin_runtime_div(num, den)`: `n / d` on `i32` inside `if (d == i32 {0})` with runtime
  operands (the shape of L05-F2-01).

The host (the same source without `-DSN_PLUGIN`) loads the library with `dlopen` and calls each
function in a forked child.

| Build of the shared library | Macro off | Macro on |
|---|---|---|
| Apple Clang 21, `-O2`, `-shared -undefined dynamic_lookup` (macOS) | both functions return -1 | links (exit 0); both calls end the process with signal 11 |
| Clang 18.1.3, `-O2`, `-shared -fPIC`, default link (Ubuntu 24.04 arm64, local container, outside `sn-matrix`) | both functions return -1 | links (exit 0), `nm -D --undefined-only` lists two `_compile_assert_fail_N`; both calls end the process with exit status 127: `symbol lookup error: ./plugin_on.so: undefined symbol: _ZN5boost12safe_numbers6detail22_compile_assert_fail_6Ev` |
| Apple Clang 21, `-O0` | both functions return -1 | both functions return -1 (checks inert) |
| GCC 16.2 `-O2` (macOS), GCC 13.3 `-O2` (Ubuntu) | both functions return -1 | compile error "unsigned division by zero" and "signed division by zero" (reported at build time) |

With the macro on and a loader that binds eagerly (`RTLD_NOW`), `dlopen` fails instead
("symbol not found in flat namespace" on macOS, "undefined symbol" on Linux).

So with Clang the violation is not reported when the shared library is built, and the documented
`std::domain_error` is replaced by the end of the process. An executable that links the
translation unit directly, or that is linked against the shared library by name, does get the
link error the page describes (checked with Clang 18 and GNU ld); the report is lost only for a
library that is loaded at runtime (plugin, extension module), where the link step accepts
undefined symbols: the default for `-shared` on ELF platforms, `-undefined dynamic_lookup` on
macOS.

Code: the check calls a function that is declared but never defined
(include/boost/safe_numbers/detail/compile_assert.hpp:128-141). On GCC the `error` attribute turns
the surviving call into a compile error. On Clang the call survives to the object file, and the
call sits before the runtime check that throws
(detail/unsigned_integer_basis.hpp:1749 before :1753; detail/signed_integer_basis.hpp:2229 before
:2238).

## Reproduce
review/findings/L05-F2-03/run.sh

(`run.sh` builds the host, then the shared library without the macro as a control (exit 2 if the
host does not report two caught exceptions), then the shared library with the macro. A build
stopped by the check counts as "contract holds" for this finding, which is the outcome in every
GCC config.)
