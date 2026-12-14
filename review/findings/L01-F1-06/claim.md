---
id: L01-F1-06
lane: L01
framing: F1
title: Failed floating-point from_chars overwrites the output argument with 0.0 instead of leaving it unmodified
contract: C.CHARCONV.FROM.3
class: soundness
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2, gcc-ubsan, gcc-ca, simd-array, clang-O0, clang-O2, clang-ubsan, clang-asan, clang-fuzz]
upstream: none
related: HX-02
---
## Expected (per contract)

C.CHARCONV.FROM.3 (ANSWERED(Q-06)), "Applies to: integer and float `from_chars`, every target type":
"(a) When `ec != std::errc{}` (`invalid_argument` or `result_out_of_range`), `value` is unmodified:
it holds exactly the value it had before the call." "The float overloads are included (the
question listed "xyz" and "1e400" into `f64`)."

C.CHARCONV.FLOAT.1: "Answer (Q-06): on failure the output argument follows `std::from_chars`
(unmodified, C.CHARCONV.FROM.3)."

## Observed

Every failing parse through the floating-point overload sets the output to 0.0. The target was
preset to 1.5 in each row:

| target | text | ec | value after | plain `double`/`float` after the same Boost.Charconv call |
|---|---|---|---|---|
| `f64` | `"xyz"`, `""` | `invalid_argument` | 0.0 | 1.5 |
| `f64` | `"1e400"`, `"-1e400"`, `"1e-400"` | `result_out_of_range` | 0.0 | 1.5 |
| `f32` | `"xyz"` | `invalid_argument` | 0.0 | 1.5 |
| `f32` | `"1e39"`, `"1e-50"` | `result_out_of_range` | 0.0 | 1.5 |
| `sat_f64` | `"xyz"` | `invalid_argument` | 0.0 | 1.5 |
| `bounded_float<-1.0, 2.0>` | `"xyz"` | `invalid_argument` | 0.0 | 1.5 |

`ec` and `ptr` are the ones Boost.Charconv returns for the underlying type; only the output
argument differs. The Boost.Charconv in this tree leaves a plain `double` or `float` unmodified on
both error codes, so the overwrite comes from the wrapper.

Code: `include/boost/safe_numbers/charconv.hpp:47-49` parses into a zero-initialized temporary and
assigns `value = T{result}` unconditionally. HX-02 reports the same pattern in the integer
overload (`charconv.hpp:26-28`) and covers integer targets only; this is the second overload.

Not covered here: bounded targets whose range excludes 0.0 throw `std::domain_error` from the same
assignment (C.CHARCONV.FROM.4).

## Reproduce

review/findings/L01-F1-06/run.sh
