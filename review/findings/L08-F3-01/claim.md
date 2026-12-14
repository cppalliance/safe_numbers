---
id: L08-F3-01
lane: L08
framing: F3
title: simd::vec<T, N> has one mangled name but another layout and calling convention per backend and per ISA flag set, so a program whose translation units are built with different flags (std::simd backend with and without -mavx2, or -std=c++23 with -std=c++26) links without a diagnostic and then returns wrong lanes, throws std::overflow_error where no lane fails, does not throw where a lane fails, or faults
contract: SPEC-GAP
class: ub
proposed-severity: S2
configs-observed: [gcc-O0, gcc-O2]   # step 2 of run.sh: Docker image gcc:16 (linux/amd64, GCC 16.2.0); every host config selects the array backend in both units and passes
upstream: none
related: L08-F1-01                   # not the same root cause: the std::simd backend units only build with -Wno-template-body
---
## Expected (per contract)

SPEC-GAP. No clause of CONTRACT.md and no doc page says what a program may expect when its
translation units select different lane storage for `simd::vec<T, N>`. The closest doc lines are in
doc/modules/ROOT/pages/simd.adoc, section Backends:

- :49-58, the backend table: the `std::simd` backend is selected when "The standard library provides
  `<simd>`: today GCC 16 libstdc++ with `-std=c++26` on x86 (SSE2 or later)", lane storage
  `std::simd::vec<basis_type, N>`; the fallback in "Every other C++20 configuration, or whenever
  `BOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND` is defined", lane storage `std::array<basis_type, N>`.
- :62: "Both backends run the same safe number logic, and the interface is identical except for the
  `std::simd::vec` conversions listed below."
- :64-65: "The default lane count `N` is implementation defined: one native register on the
  `std::simd` backend and 16 bytes worth of lanes on the fallback. Use an explicit `N` whenever the
  layout matters, for example in a data structure or a file format."
- :78-79, the note on `-Wpsabi`: the page knows that vectors of 32 bytes touch the ABI of a unit
  built without AVX, and says nothing about units built with different flags.

The page has no statement that every translation unit of a program must be built with the same
`-std=` level, the same ISA flags or the same backend macro, and no mechanism rejects a mix.

The clauses whose statements the observed results contradict (symptoms, not the gap itself):
C.SIMD.RULE.1 (lane `i` equals the scalar operation on lane `i`), C.SIMD.RULE.2 (a failing lane
throws the scalar exception), C.SIMD.POLICY.1 (a handler's return values become the failing lanes).

Expectation used by the reproducer: each translation unit gets the documented lanes whatever flags
another unit of the program was built with, or the program is rejected when it is linked.

## Observed

All observations: GCC 16.2.0, x86-64 (Docker image `gcc:16`, linux/amd64), libstdc++ 16. A unit that
selects the `std::simd` backend is built with `-Wno-template-body`; without that flag the backend
does not compile (L08-F1-01).

### 1. One name, several layouts (single translation unit per build)

`typeid(simd::vec<u32, 8>).name()` is
`N5boost12safe_numbers4simd3vecINS0_6detail22unsigned_integer_basisIjLNS0_15overflow_policyE0EEELi8EEE`
in all four builds below. The class and its `storage_type` are not the same:

| build | `storage_type` of `simd::vec<u32, 8>` | `vec<u32, 8>` sizeof / alignof | `vec<u32, 3>` | `vec<u8, 5>` | `vec<f64, 3>` |
|---|---|---|---|---|---|
| `-std=c++23` | `detail::simd_impl::array_vec<unsigned int, 8>` | 32 / 4 | 12 / 4 | 5 / 1 | 24 / 8 |
| `-std=c++26` | `std::simd::basic_vec<unsigned int, std::simd::_Abi<8, 2, 0ull>>` | 32 / 16 | 16 / 16 | 8 / 8 | 32 / 16 |
| `-std=c++26 -mavx2` | `std::simd::basic_vec<unsigned int, std::simd::_Abi<8, 1, 0ull>>` | 32 / 32 | 16 / 16 | 8 / 8 | 32 / 32 |
| `-std=c++26 -DBOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND` | `detail::simd_impl::array_vec<unsigned int, 8>` | 32 / 4 | 12 / 4 | 5 / 1 | 24 / 8 |

So an explicit `N` does not fix the layout (simd.adoc:65): size and alignment of `simd::vec<u32, 3>`,
`simd::vec<u8, 5>` and `simd::vec<f64, 3>` differ between the backends, and the alignment of
`simd::vec<u32, 8>` differs between all three storage kinds.

libstdc++ keeps its own vector types apart, the wrapper does not:

- The ISA is part of the `std::simd` type (`_Abi<8, 2, 0ull>` against `_Abi<8, 1, 0ull>` above) and
  of the template arguments of its functions that are not always inlined:
  `struct _TargetTraits : _ArchTraits, _OptTraits`, "You must use this type as template argument to
  function templates that are not declared always_inline (to avoid issues when linking code compiled
  with different compiler flags)" (`bits/simd_details.h:781-787`), used for example as
  `template <_TargetTraits _Traits = {}>` on `operator/=` (`bits/simd_vec.h:1455`).
- A function `unsigned sum8_part1(std::simd::vec<unsigned, 8>)` defined in a unit built with
  `-std=c++26` and called from a unit built with `-std=c++26 -mavx2` does not link: "undefined
  reference to `sum8_part1(std::simd::basic_vec<unsigned int, std::simd::_Abi<8, 1, 0ull> >)'" (the
  definition is `_Z10sum8_part1NSt4simd9basic_vecIjNS_4_AbiILi8ELi2ELy0EEEEE`).
- The same function with a `simd::vec<u32, 8>` parameter has the mangled name
  `_Z10sum8_part1N5boost12safe_numbers4simd3vecINS0_6detail22unsigned_integer_basisIjLNS0_15overflow_policyE0EEELi8EEE`
  in both units. The program links and prints a sum other than 108 (4282099431 in one run at `-O2`).
- A return type is not part of the mangled name of an ordinary function, for either type. The
  reproducer therefore passes the vector as a parameter in its two crossing checks.
- `simd::vec<T, N>`, its member functions and every function template of `boost::safe_numbers::simd`
  and `detail::simd_impl` that is instantiated on it have the same mangled names for every storage.
  The two objects built from `repro.cpp` define, as weak symbols under the same name in both objects,
  87 (`-O0`), 6 (`-O1`) and 1 (`-O2`) library functions in mix 1, and 65, 6 and 1 in mix 2. The one
  left at `-O2` is `throw_exception_outlined`, which does not depend on the storage; the six at
  `-O1` are that function, one scalar `add_helper::apply` and four `replay_binary` instantiations,
  which take and return `simd::vec` objects. The linker keeps one definition of each.

### 2. The program of `repro.cpp`

One source, built twice (`-DPART=1`, `-DPART=2`) and linked. The functions of the two parts are
ordinary functions with different names. In the checks `sum`, `wrap` and `throws` each part uses
`simd::vec` only inside its own functions, which take and return builtin values: no vector crosses
a translation unit boundary. In the two `pass` checks one part calls a function of the other part
that takes a `simd::vec<u32, N>` by value and returns the builtin sum of its lanes. `x` is 10.

Controls (all checks pass, both link orders, `-O0 -g` and `-O2`): both parts `-std=c++26`; part 1
`-std=c++23` and part 2 `-std=c++26` with `BOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND` in both (so
the standard level alone changes nothing); every host config of the harness (array backend in both
parts).

Mix 1: part 1 `-std=c++26`, part 2 `-std=c++26 -mavx2` (the `std::simd` backend in both, no library
macro differs). Mix 2: part 1 `-std=c++23` (array backend), part 2 `-std=c++26` (`std::simd` backend).
"1, 2" and "2, 1" give the order of the two objects on the link line. Values marked "varies" are
not the same in every build.

| flags | mix, order | check | documented | observed |
|---|---|---|---|---|
| `-O0 -g` | 1, both | `sum8`: lanes of `vec<u32, 8>{x} + {0, ..., 7}` summed (no vector crosses) | 108 in both parts | 0 in the part whose object is second |
| `-O0 -g` | 1, both | `wrap8`: `vec<basic_u32<wrapping>, 8>{x, ..., x + 6, max} + {0, ..., 0, 1}` (no vector crosses) | 91 | 0 in the part whose object is second |
| `-O0 -g` | 2, order 1, 2 | `sum4`: lanes of `vec<u32, 4>{x} + {0, 1, 2, 3}` summed (no vector crosses) | 46 | part 2: 0 |
| `-O0 -g` | 2, order 2, 1 | `sum4` | 46, no exception | part 1 throws `std::overflow_error` |
| `-O0 -g` | 2, both | `wrap4`: `vec<basic_u32<wrapping>, 4>{x, x + 1, x + 2, max} + {0, 0, 0, 1}` (no vector crosses) | 33 | 0 (part 2) or 12 (part 1) |
| `-O1` | 1, order 2, 1 | `throws8`: `vec<u32, 8>{x, ..., x, max} += {1, ..., 1}` (no vector crosses) | `std::overflow_error` | part 1 does not throw; lane 0 of the result is 11 |
| `-O1` | 1, order 1, 2 | `wrap8` (no vector crosses) | 91 | SIGSEGV |
| `-O1` | 2, both | `wrap4` (no vector crosses) | 33 | 4294967295 (part 2) or 4 (part 1) |
| `-O0 -g`, `-O2` (both orders), `-O1` (order 2, 1) | 1 | `pass8`: `vec<u32, 8>{x, ..., x + 7}` passed by value to the other part | 108 | part 1: 62; part 2: 80 at `-O2`, varies at `-O0` and `-O1` |
| `-O0 -g`, `-O1`, `-O2` | 2, both | `pass4`: `vec<u32, 4>{x, x + 1, x + 2, x + 3}` passed by value to the other part | 46 | at `-O2` part 1: a value other than 46 (8416992 here, varies), part 2: 46; at `-O1` 183 and 35; at `-O0` part 1: 0, part 2 varies |

At `-O2` the six checks without a crossing vector pass in both mixes in this program: the library
functions are inlined, and `replay_binary` becomes a local clone. With
`BOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND` defined in only one of two `-std=c++26` units the results
are of the same kinds as in mix 2 (same mechanism; not part of `run.sh`, because a library macro
that differs between units is a difference the user wrote).

No build step prints a diagnostic. With the default warning flags (no `-w`, `-O1`) the three kinds
of units (`-std=c++23`; `-std=c++26 -Wno-template-body`; the same with `-mavx2`) compile without a
warning, part 1 of mix 1 also with `-Wall -Wextra`, and the link prints nothing.

## Reproduce
review/findings/L08-F3-01/run.sh

`run.sh gcc-O0` and `run.sh gcc-O2` exit 1. Step 1 builds both parts on the host through `sn-cxx`
with the flags of the config and links them (the control: array backend in both parts, passes).
Step 2 runs in the local Docker image `gcc:16` (`--pull=never --network none`, linux/amd64, tree
mounted read-only), because no host config can select the `std::simd` backend
(review/harness/ENV.md, config `gcc16-cxx26`): it builds the parts with `-O0 -g` or `-O2`, runs
control A and control B (exit 2 if one fails), then mix 1 (skipped when the CPU has no AVX2) and
mix 2, each in both link orders. A `VIOLATION` line of a mix is the violation. The other configs run
step 1 only and exit 0. Without Docker or the image the script exits 2.

Direct commands for mix 1 at `-O1`, from the repo root (`R` is the Boost root):

```
docker run --rm --pull=never --network none --platform linux/amd64 -v "$R":"$R":ro -w "$R/libs/safe_numbers" gcc:16 sh -c "
  F='-O1 -w -Wno-template-body -std=c++26 -I include -I $R' S=review/findings/L08-F3-01/repro.cpp
  g++ \$F -DPART=1 -c \$S -o /tmp/p1.o && g++ \$F -mavx2 -DPART=2 -c \$S -o /tmp/p2.o &&
  g++ /tmp/p2.o /tmp/p1.o -o /tmp/prog && /tmp/prog"
```
