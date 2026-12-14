---
id: L11-F4-03
lane: L11
framing: F4
title: With BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT on GCC 13.3 (Ubuntu 24.04) at -O2 a constant signed addition or subtraction overflow (i32{INT32_MAX} + i32{1}, every width, throwing and strict) is never diagnosed, and on GCC 11.5 and 12.5 neither is unsigned subtraction, unsigned multiplication or any signed + - *, although the docs say GCC reports every case and list GCC 11 and later as supported
contract: C.CA.DIAG.1
class: diagnostics
proposed-severity: S3
configs-observed: [linux-aarch64 gcc-O2, linux-aarch64 gcc-ubsan, linux-aarch64 gcc-ca, linux-aarch64 simd-array]
upstream: none
---
## Expected (per contract)

C.CA.DIAG.1 (DOC): "A build error is produced when a constant operand: ... (d) overflows or
underflows `+ - *`: policies `throw_exception`, `strict` ... GCC is the reference: it reports
every case as a compile error that names the condition ... A few toolchains (Cygwin gcc) may miss
(d)."

doc/modules/ROOT/pages/compile_time_checks.adoc:

- :44-46 the table row "Addition, subtraction, multiplication | overflows or underflows |
  `throw_exception`, `strict`".
- :89 "*GCC* reports every case as a clean compile error that names the condition, and is the
  reference toolset for the diagnostic."
- :92 "Add, subtract and multiply overflow additionally depend on the optimizer folding
  `__builtin_add_overflow` (and its siblings) through the call chain. This works on the mainstream
  GCC and Clang targets (x86_64 and 32-bit Linux, Apple Silicon, and so on), but a few niche
  toolchains, for example Cygwin's gcc, do not perform that fold, so on those the
  arithmetic-overflow diagnostic may not fire."

doc/modules/ROOT/pages/overview.adoc:41: the supported compilers start at "GCC 11 and later".
GCC 13.3 is the system compiler of Ubuntu 24.04.

So with GCC 11, 12 or 13 on Linux x86-64 or aarch64, at `-O2` with the macro defined,
`i32{INT32_MAX} + i32{1}` as the only statement of a function must be a build error
("signed addition overflow"), as `i32{INT32_MAX} * i32{2}` and `u8{200} + u8{100}` are.

## Observed

`repro.cpp` holds one operation with constant operands in a `[[gnu::noinline]]` function.
`run.sh` defines the macro, builds the control `i32{INT32_MAX} * i32{2}` (form 0), then nine signed
additions and subtractions.

In the harness set up inside the local container `clion/ubuntu-arm64/cpp-env:1.0` (Ubuntu 24.04
aarch64; `sn-setup` picks `/usr/bin/g++-13`, GCC 13.3.0; `sn-matrix` run there):

| config | result |
|---|---|
| gcc-O2, gcc-ca, simd-array, gcc-ubsan (GCC 13.3) | VIOLATION |
| gcc-O0 | pass (checks inert) |
| clang-O2, clang-asan (Clang 18.1.3) | pass (all nine forms rejected) |

GCC 13.3, `-O2`, macro defined:

| Form | Expression | Result |
|---|---|---|
| 0 (control) | `i32{INT32_MAX} * i32{2}` | compile error "signed multiplication overflow" |
| 1 | `i32{INT32_MAX} + i32{1}` | builds; throws "Overflow detected in i32 addition" |
| 2 | `i32{INT32_MIN} + i32{-1}` | builds; throws "Underflow detected in i32 addition" |
| 3 | `i32{INT32_MIN} - i32{1}` | builds; throws "Underflow detected in i32 subtraction" |
| 4 | `i32{INT32_MAX} - i32{-1}` | builds; throws "Overflow detected in i32 subtraction" |
| 5 | `i8{INT8_MAX} + i8{1}` | builds; throws "Overflow detected in i8 addition" |
| 6 | `i16{INT16_MIN} - i16{1}` | builds; throws "Underflow detected in i16 subtraction" |
| 7 | `i64{INT64_MAX} + i64{1}` | builds; throws "Overflow detected in i64 addition" |
| 8 | `i32 v{INT32_MAX}; v += i32{1};` | builds; throws "Overflow detected in i32 addition" |
| 9 | `add<overflow_policy::throw_exception>(i32{INT32_MAX}, i32{1})` | builds; throws "Overflow detected in i32 addition" |

On the darwin-arm64 host (`sn-matrix`: GCC 16.2, Apple Clang 21, Clang 23) every config passes:
all nine forms are rejected.

Sweeps outside `sn-matrix` (one object per form, constant operands, macro defined, `-O2`; the
392 forms cover C.CA.DIAG.1 (a) to (e) on the 8 to 64 bit types):

| Compiler | Forms tried | Not diagnosed |
|---|---|---|
| GCC 11.5.0, x86-64 Linux (official image `gcc:11`) | 58 (`u32`, `i32`, `strict_i32`) | 20: `u32 0 - 1`, `u32 MAX * 2`, every `i32` and `strict_i32` `+`, `-`, `*`, `+=` overflow, and `i32 % 0`, `x % i32{0}` with their `strict_` forms |
| GCC 12.5.0, x86-64 Linux (official image `gcc:12`) | 58 | 16: `u32 0 - 1`, `u32 MAX * 2`, every `i32` and `strict_i32` `+`, `-`, `*`, `+=` overflow |
| GCC 13.3.0, aarch64 Linux (Ubuntu 24.04 package) | 392 | 44: every signed `+`, `-`, `+=` overflow form of `i8` to `i64`, throwing and `strict_`, and `strict_add` |
| GCC 14.4.0, x86-64 Linux (official image `gcc:14`) | 58 | 0 |
| GCC 14.2.0, i586 Linux (`clion/alpine-i386/cpp-env:1.0`) | 160 (32 and 64 bit types) | 0 |
| GCC 16.2.0, darwin-arm64 | 392 | 0 |

GCC 13.3 by level, the 58-form subset: `-O1` diagnoses all 58; `-O2`, `-O3` and `-Os` miss the
same ten `i32` and `strict_i32` addition and subtraction forms.

On every one of these compilers the unsigned addition (`u32 MAX + 1`, the form of the page's
example `u8{200} + u8{100}`), the zero divisors of `/`, the shifts and `MIN / -1` are diagnosed.

Check for the distribution's default flags. The Ubuntu GCC 13.3 enables `-fPIE`,
`-fstack-protector-strong`, `-fstack-clash-protection` and `_FORTIFY_SOURCE=3` by default. Forms 1
and 3 build all the same with `-fno-stack-protector -fno-stack-clash-protection
-ftrivial-auto-var-init=uninitialized -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -fcf-protection=none
-fno-pie -no-pie` (and with each of the first, fourth and last alone), and the control stays
rejected. On the host, GCC 16.2 with `-fstack-protector-strong -fstack-clash-protection
-D_FORTIFY_SOURCE=3 -fPIE` still rejects forms 1 and 3. The official `gcc:11` and `gcc:12` images
carry no such defaults. A GCC 13 other than Ubuntu's 13.3.0 on aarch64 was not available.

The compiler does know the outcome. GCC 13.3 `-O2` compiles form 1 (`operation()` holding
`i32{INT32_MAX} + i32{1}`) to an unconditional
`bl boost::safe_numbers::detail::throw_exception_outlined<std::overflow_error>(...)`: the helper
is inlined and the overflow is folded, but no diagnostic is issued.

Cause, GCC 11 and 12. The missed checks are the ones that guard on the condition alone:
`BOOST_SAFE_NUMBERS_COMPILE_ASSERT_CONST_P(status == signed_overflow_status::no_error, "...")`
(include/boost/safe_numbers/detail/signed_integer_basis.hpp:738, :760, :1367, :1389, :1960, :1982),
`(!underflowed, ...)` and `(!overflowed, ...)` (detail/unsigned_integer_basis.hpp:1225, :1245,
:1560, :1580) and, on GCC 11, `(rhs_basis != BasisType{0}, "signed modulo by zero")`
(signed_integer_basis.hpp:2524). The header describes this limit itself
(detail/compile_assert.hpp:104-108): "GCC before 13 does not fold __builtin_constant_p when it is
applied to a value derived from an overflow builtin, or even to a comparison in a deep constexpr
call chain, so a guard on the condition is missed and the assertion never fires. Naming the raw
operands (plain integers, which fold on every supported GCC) makes the check fire on GCC 11 and 12
as well". Only two sites name their operands: the unsigned addition
(unsigned_integer_basis.hpp:696, :718) and the signed zero divisor of `/`
(signed_integer_basis.hpp:2229). Those two are diagnosed on GCC 11 and 12; the others listed here
are not.

Cause, GCC 13.3: not isolated. What is observed: only the signed addition and subtraction sites
(:738, :760, :1367, :1389) are missed; the signed multiplication and the unsigned subtraction and
multiplication sites, which guard on the condition in the same way, are diagnosed; `-O1`
diagnoses everything; and a standalone copy of the signed status computation with the same guard
(kept in the hunter's scratch directory) gets 1 from `__builtin_constant_p` on GCC 13.3. So the
header's sentence does not by itself explain the GCC 13 result.

The library's compile-fail tests of the feature cover only the unsigned addition among `+ - *`
(test/compile_fail_ca_unsigned_add_overflow.cpp).

## Reproduce

On the review host every config passes (the GCC there is 16.2):

    review/findings/L11-F4-03/run.sh
    review/harness/bin/sn-matrix review/findings/L11-F4-03/run.sh

Through the harness on Linux aarch64 with GCC 13.3 (local image, no network, Boost tree mounted
read-only; `include/`, the harness and this finding are copied to `/tmp/sn` inside the container,
where `sn-setup` and `sn-matrix` run). From the repo root:

    sh review/findings/L11-F4-03/linux-aarch64.sh

which runs (with `root` the Boost superproject and `repo` this repository):

    docker run --rm --network none -v "$root":"$root":ro clion/ubuntu-arm64/cpp-env:1.0 sh -c "
      mkdir -p /tmp/sn/review/findings && cd /tmp/sn &&
      cp -r $repo/include include &&
      cp -r $repo/review/harness review/harness &&
      cp -r $repo/review/findings/L11-F4-03 review/findings/L11-F4-03 &&
      export BOOST_ROOT=$root &&
      sh review/harness/bin/sn-setup > /tmp/setup.log 2>&1 &&
      sh review/harness/bin/sn-matrix review/findings/L11-F4-03/run.sh"

Any Ubuntu 24.04 environment with its packaged `g++` gives the same compiler.

Minimal check without the harness, inside such an environment (or inside the official `gcc:11` or
`gcc:12` image), from the repo root:

    g++ -std=c++20 -O2 -w -I include -I "$BOOST_ROOT" -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DSN_FORM=1 review/findings/L11-F4-03/repro.cpp -o /tmp/repro

Expected per the docs: a compile error "signed addition overflow". Observed with GCC 13.3, 12.5
and 11.5: the command succeeds and `/tmp/repro` prints the `VIOLATION` line. With `-DSN_FORM=0`
(the control) the same command is a compile error "signed multiplication overflow" on GCC 13.3;
on GCC 11.5 and 12.5 the control builds as well (the signed multiplication is one of the missed
forms there), so `run.sh` exits 0 on those two without comparing and the direct command is the
way to see them.

(`run.sh` defines the macro itself and exits 0 without comparing when the config does not reject
the control. A form that builds is run and prints the `VIOLATION` line with the exception.)
