# jam-suite: run a Boost test Jamfile without b2

Gate G3 ("every Jamfile entry same or better than the baseline") needs a result per
Jamfile entry for a library root that b2 cannot see (a worktree outside the Boost
superproject). `jam-suite.sh` parses the library's `test/Jamfile` or `test/Jamfile.v2`,
drives the compiler directly, and writes one line per entry:

    <kind> <target> <status>

`kind` is `run`, `run-fail`, `compile`, `compile-fail`, `link` or `link-fail`. `status` is
one of:

| Status | Meaning |
|---|---|
| `pass` | b2 would report success (run: exit 0; run-fail: build ok and nonzero exit; compile-fail: compiler error) |
| `fail-build` | compile or link failed (run, run-fail, compile, link); or a compile-fail that failed for a harness reason (missing source, missing header, bad option, no `error:` in the output) |
| `fail-run` | built, but the exit status was wrong (nonzero for run, zero for run-fail) |
| `fail-timeout` | a compile or a run hit its time limit (never counts as a run-fail pass) |
| `fail-unexpected-compile` | a compile-fail or link-fail entry compiled |
| `skipped:<reason>` | not translatable or not applicable (see the skip reasons below) |

Files: `jam-suite.sh` (entry point, POSIX sh), `jam-plan.py` (Jamfile to plan, host python3),
`jam-diff.py` (compare two result files), `jam-docker.sh` (run in a container),
`record-baselines.sh` and `record-baselines-container.sh` (the baseline matrix).

## Usage

    RD=/Users/mattborland/Documents/boost/libs/safe_numbers/review/remediation
    WT=/Users/mattborland/Documents/sn-remediation
    B=/Users/mattborland/Documents/boost

    $RD/bin/jam-suite.sh --lib-root $WT/random-k18 --boost $B \
        --cxx /opt/homebrew/bin/g++-16 --toolset gcc --std 14 --opt -O2 \
        --jobs 14 --timeout 300 \
        --test-lib $WT/_deps/boost_test/gcc16/libboost_unit_test_framework.a \
        --out $WT/_runs/random-k18-gcc16-cxx14-O2.txt
    /usr/bin/python3 -I $RD/bin/jam-diff.py \
        $RD/baseline/random-2c337ba-gcc16-cxx14-O2.txt $WT/_runs/random-k18-gcc16-cxx14-O2.txt

Options: `--lib-root`, `--boost`, `--out` (required); `--cxx` (default `c++`); `--toolset
gcc|clang` (family, default from `--version`); `--std` (`03 11 14 17 20 2a`, default 14);
`--dialect iso|gnu` (`-std=c++N` or `-std=gnu++N`, default iso; use gnu to enable
`__float128` literals); `--opt` (default `-O2`; `-O3` for the CI floor); `--jobs`;
`--timeout` (run, default 120 s); `--compile-timeout` (compile or link, default 900 s);
`--test-lib` (Boost.Test static library); `--filter REGEX` (awk ERE on `"kind target"`);
`--extra-flags` (added after the Jamfile flags, no spaces inside one flag); `--ndebug`;
`--plan FILE`; `--plan-only`; `--target-os`; `--work`; `--log-dir` (default `OUT.logs`, one
log per entry plus `_checks.log` and `_libut.log`); `--note TEXT`; `--keep-work`.

The result file starts with `#` header lines (library rev, compiler, flags, library revs
and modified-file counts of the in-flight checkouts that supply every other header) and
then the sorted result lines. `jam-diff.py` ignores `#` lines.

Diff: `jam-diff.py BASE BRANCH` prints REGRESSIONS (pass in BASE and anything else in
BRANCH, including skipped and missing), IMPROVEMENTS, CHANGED (neither side passes),
and entries only in one file. Exit 1 on any regression. `jam-diff.py --counts FILE` prints
the pass, fail and skip counts. A run with `--filter` is not comparable with a full
baseline (every filtered-out entry shows as missing).

Command lines for the three pilot libraries (baseline file names are in `baseline/`):

    # Random (branch worktree random-k18), also run -std 11 and 20, and appleclang21
    $RD/bin/jam-suite.sh --lib-root $WT/random-k18 --boost $B --cxx /opt/homebrew/bin/g++-16 \
        --toolset gcc --std 14 --jobs 14 --timeout 300 \
        --test-lib $WT/_deps/boost_test/gcc16/libboost_unit_test_framework.a \
        --out $WT/_runs/random-k18-gcc16-cxx14-O2.txt
    $RD/bin/jam-suite.sh --lib-root $WT/random-k18 --boost $B --cxx /usr/bin/clang++ \
        --toolset clang --std 14 --jobs 14 --timeout 300 \
        --test-lib $WT/_deps/boost_test/appleclang21/libboost_unit_test_framework.a \
        --out $WT/_runs/random-k18-appleclang21-cxx14-O2.txt

    # Core (branch worktree core-k09); no Boost.Test needed
    $RD/bin/jam-suite.sh --lib-root $WT/core-k09 --boost $B --cxx /opt/homebrew/bin/g++-16 \
        --toolset gcc --std 11 --jobs 14 --out $WT/_runs/core-k09-gcc16-cxx11-O2.txt

    # Charconv (branch worktree charconv-<name>)
    $RD/bin/jam-suite.sh --lib-root $WT/charconv-<name> --boost $B --cxx /opt/homebrew/bin/g++-16 \
        --toolset gcc --std 20 --jobs 14 --out $WT/_runs/charconv-<name>-gcc16-cxx20-O2.txt

## Baselines

`baseline/<lib>-<rev>-<toolchain>-<std>-<opt>.txt`, recorded at the detached origin/develop
roots `$WT/random-base` (2c337ba), `$WT/core-base` (172dba2), `$WT/charconv-base` (e869922).
Host runs: `record-baselines.sh` (g++-16 as `gcc16`, Apple clang 21 as `appleclang21`, `-O2`,
iso dialect). Container runs: `record-baselines-container.sh` (g++ 9.4 as `gcc9` in
`clion/ubuntu-x64-2004/cpp-env:1.0`; `cxx11` and `cxx2a` are iso, `gnu11` and `gnu2a` are
`-std=gnu++N`, where `has_float128` succeeds and `test_float128` runs; `test_float128` is
`fail-build` there on develop because of `-Werror=maybe-uninitialized` at
`test_float128.cpp:247`, so `gnu11-O2-nowmu` and `gnu2a-O2-nowmu` add
`-Wno-error=maybe-uninitialized` to give it a real result). The stdout of each
run and the per-entry logs are in `$WT/_runs/<stem>.stdout` and `$WT/_runs/<stem>/`.
Compare a branch only with the baseline of the same toolchain, standard, dialect and `-O`.

## What the runner reproduces from b2

* Whole-file tokenizer: statements end at the standalone `;` token, fields at standalone
  `:`; `#` comments, quotes (also mid-token), `$(var)` expansion, `local` variables, and
  `-<property>` removal (matched against the project's conditional string before conditions
  are evaluated).
* Rules `run`, `run-fail` (`sources : args : input-files : requirements : name`),
  `compile`, `compile-fail`, `link`, `link-fail` (`sources : requirements : name`). The
  fifth (or third) field overrides the target name; otherwise the name is the first source's
  stem. Several sources in one entry work. `build-project ./dir` recurses (target names get a
  `dir/` prefix, the parent's project requirements are inherited). `explicit` names are dropped
  (listed as `#explicit` plan lines). `alias` targets are expanded.
* Properties: `<define>`, `<cxxflags>`, `<cflags>`, `<linkflags>`, `<include>`,
  `<warnings>` (off `-w`, on and all `-Wall`, extra `-Wall -Wextra`, pedantic adds
  `-pedantic`, as in b2 gcc.jam), `<warnings-as-errors>on` (`-Werror`), `<exception-handling>off`,
  `<rtti>off`, conditionals on `<toolset>` (family only; `gcc-4.4` style never matches) and
  `<target-os>`, comma conditions, conditions on `<link>` `<rtti>` and so on, `<build>no`,
  bare `release` or `debug` (`release` entries are skipped at `-O0`, `debug` entries at any
  other level). Single-valued features are replaced by the entry's value; define, cxxflags
  and library accumulate. Unknown features are listed as `#note ignored-feature` in the plan.
* `[ requires f ... ]`: `libs/config/checks/Jamfile.v2` gives the define for each feature;
  `jam-suite.sh` compiles `libs/config/checks/test_case.cpp` with `-D<define>` using the real
  compiler and standard. An unmet one gives `skipped:requires-<feature>`.
* `check-target-builds ../config//x "msg" : yes : no`: the `exe x` in that Jamfile is built
  with the real compiler; the yes or no properties then apply (Charconv: `-lquadmath` and
  `-DBOOST_CHARCONV_HAS_QUADMATH` for `has_float128`, on the library build and on every
  test). Note that `-std=c++N` (iso) rejects `-2.0Q`, so `has_float128` is false at iso
  unless `--dialect gnu` is given; baseline and branch must use the same dialect.
* The library under test (`build/Jamfile(.v2)` with a `lib boost_<name>` that has sources) is
  compiled once per run into a static library from the given root, with its own defines
  (`BOOST_CHARCONV_SOURCE=1`, `BOOST_RANDOM_SOURCE=1`) and its usage requirements
  (`BOOST_<LIB>_NO_LIB=1`) added to every test that references it. A library whose own
  requirements are not met makes its tests `skipped:libut-unavailable:<why>`.
* `/boost/test//boost_unit_test_framework` links the prebuilt static Boost.Test given by
  `--test-lib`. Other `/boost/<x>//boost_<x>` references are header-only, except an explicit
  table of libraries that need compiled sources (serialization, wave, log, locale, python, mpi,
  graph_parallel, iostreams, program_options, filesystem, regex, thread, fiber, context,
  coroutine, process, stacktrace, nowide, url, json): those entries are
  `skipped:needs-boost_<x>`.
* Include order: `-I <lib-root>/include` first (shadows the aggregated `<boost>/boost/`
  symlink tree), the Jamfile's own flags, then `-I <boost>` last. On Linux `-pthread` is
  added as b2 does. `-DNDEBUG` is not added unless `--ndebug` (b2 release defines it; the
  default keeps asserts on, which is stricter).
* Each entry builds and runs in its own scratch directory (cwd), so tests that write files
  do not touch the repository. Executables and objects are deleted after each entry.

Skip reasons: `link-shared` (shared libraries are not built), `local-lib-<name>` (a `lib` with
sources declared in the Jamfile, for example Core's `lib_typeid`), `needs-boost_<x>`,
`requires-<feature>`, `build-no`, `variant-release-only`, `variant-debug-only`,
`unsupported-rule-<rule>`, `unparsed-statement`, `unknown-source-<tok>`,
`input-file-missing-<f>`, `value-with-space`, `libut-<state>`, `no-boost-test-lib`. The
skip list is printed at the end of every run and is part of the result file, so a branch
run shows the same list as the baseline.

## Self-checks built in

* `jam-plan.py` counts the test-rule statements with a second, line based method and compares
  them with the entries it parsed; a mismatch exits with status 3 and prints both numbers.
* A compile-fail or link-fail entry is a pass only if the compiler exits nonzero, the output
  contains `error:` (or a linker error), and the output does not look like a harness problem
  (`No such file or directory`, `file not found`, unrecognized option, cannot find `-l`). A
  missing source file is `fail-build` for every kind.
* Duplicate target names are renamed `name#2` and noted.

## Plan file format

`jam-plan.py --lib-root R --boost B --toolset gcc|clang --target-os darwin|linux --out PLAN`.
Tab separated; `-` marks an empty field. It depends on the toolset family and the OS only, not
on the standard or the optimization level.

    #plan      1
    #toolset   FAMILY OS
    #jamfile   test/Jamfile
    #feature   NAME DEFINE                      used by [ requires NAME ]
    #ctb       ID SRC LIBS YES_FLAGS YES_LIBS NO_FLAGS NO_LIBS
    #libut     NAME SRCS FLAGS LIBS REQS        library under test (SRCS relative to the root)
    #explicit  TARGET                           dropped entries
    #note      TEXT                             ignored features, renames, unknown rules
    #stats     entries=N explicit_excluded=M
    KIND TARGET SKIP SRCS FLAGS LINKS REQS VARIANT ARGS INPUTS

`SRCS` are relative to the library root. In `FLAGS` and `LINKS`, `?ID` expands to the flags
or libs of check ID, `@LIB@` to the library root; `LINKS` may hold `@libut` and
`@boosttest`. `REQS` is a comma list of features. `jam-suite.sh --plan-only --out FILE` writes
the plan only; `--plan FILE` runs without python.

## Containers

The images differ in tools: `clion/ubuntu-x64-2004/cpp-env:1.0` has no python3 (dash,
bash, timeout), `clion/alpine-i386/cpp-env:1.0` has busybox `sh` only. `jam-docker.sh` makes the
plan on the host and runs `sh jam-suite.sh --plan` in the container. Everything is mounted
at the same absolute path (Boost root and worktrees read-only, `WT/_runs` writable), so no
path is rewritten and the `<boost>/boost/` symlinks keep resolving.

    $RD/bin/jam-docker.sh clion/ubuntu-x64-2004/cpp-env:1.0 \
        --lib-root $WT/charconv-base --boost $B --toolset gcc --cxx g++ \
        --std 11 --opt -O2 --jobs 6 --timeout 900 --compile-timeout 3600 \
        --out $WT/_runs/charconv-base-gcc9-cxx11-O2.txt

`--out` and `--log-dir` must be under `$WT/_runs`. Do not pass `--platform`. The wrapper
writes `OUT.plan` next to the result. A container run with Boost.Test (Random) needs a
static library built with that container's compiler: compile the 19 `UTF_SOURCES` of
`$B/libs/test/build/Jamfile.v2` (`$B/libs/test/src/*.cpp`) with `-std=c++11 -O2 -w -I $B`
inside the container, `ar rcs` them into
`$WT/_deps/boost_test/<toolchain>/libboost_unit_test_framework.a`, and pass `--test-lib`.
Not built yet: the Charconv and Core baselines do not link Boost.Test.

## Known limitations

* Only gcc and clang families. `<toolset>gcc-4.4` style conditions never match;
  `<toolset>msvc` and `<target-os>windows` conditions are false.
* Not translated: shared libraries, local `lib` targets with sources, libraries that need
  compiled Boost sources (see the table), `exe`, `obj`, `install`, `if` blocks and `rule`
  definitions (listed as `skipped:unsupported-rule-*` or `skipped:unparsed-statement`),
  `<testing.launcher>`, `<dependency>`, `<cxxstd>`, `<address-model>` and similar
  (ignored with a note).
* `check-target-builds` is limited to `dir//exe` targets whose Jamfile has an `exe` with
  sources and system `lib` names.
* Every non-lib-under-test header comes from `<boost>/boost/` (the superproject, with the
  in-flight checkouts of core, charconv, random, int128 and so on). Record `# dep:` lines
  differ between baseline and branch if one of those checkouts moved; read them when a
  difference looks unrelated.
* A timed-out compile or run is `fail-timeout`; `fail-timeout` in a baseline can hide a slow
  regression. Re-run a failing entry serially before trusting it.
* b2's default variant is debug (`-O0`); the runner takes the optimization level from
  `--opt` instead. `--opt -O0` gives the b2 debug variant, anything else the release variant.
* `<input-files>` of a `run` entry are copied into the working directory but not passed as
  arguments (b2 does the same).
* A bare `release` property selects the variant only; it does not add `-DNDEBUG` unless
  `--ndebug` is given.
* Features in `IGNORED_FEATURES` (jam-plan.py: test-info, threading, runtime-link,
  dependency, instruction-set, cxxstd and so on) are dropped silently; any other unknown
  feature is dropped with a `#note ignored-feature` plan line.
* The `# dep:` header lines list revisions and modified-file counts only for config, core,
  assert, throw_exception, type_traits, test, charconv, random, int128, math and
  multiprecision. The first baselines were recorded before math and multiprecision were added
  to the list (see the report for their revisions).
* One compile-fail pass says the compiler rejected the file, not that it rejected it for
  the reason the test intends; read the log for a new compile-fail pass.
