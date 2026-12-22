#!/usr/bin/env python3
# Build every test and example with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized build and
# record which ones the feature stops. b2 builds only a dozen entries that way, so this is the only
# wide check that a CONST_P change does not fire on run-time operands (or stop firing).
#
#   ca-sweep.py <include dir> <gcc|clang> <jobs> [--opt -O3] [--cxx PATH] > OUT
#
# One line per TU: name, then one of
#   ok                          builds, no failure symbol in the assembly
#   assert | <messages>         stopped by the error attribute (sorted distinct messages with counts)
#   link N                      builds, but N calls of a _compile_assert_fail symbol survive (Clang)
#   other | <first error>       fails for another reason (compare it with the base run)
# Compile-fail entries that are not about compile-assert are left out: they stop before the optimizer.
import collections
import concurrent.futures
import glob
import os
import re
import subprocess
import sys

B = "/Users/mattborland/Documents/boost"
SN = B + "/libs/safe_numbers"
CXX = {"gcc": "/opt/homebrew/bin/g++-16", "clang": "/usr/bin/clang++"}


def main():
    inc, fam, jobs = sys.argv[1], sys.argv[2], int(sys.argv[3])
    opt = sys.argv[sys.argv.index("--opt") + 1] if "--opt" in sys.argv else "-O3"
    cxx = sys.argv[sys.argv.index("--cxx") + 1] if "--cxx" in sys.argv else CXX[fam]
    srcs = [s for s in sorted(glob.glob(SN + "/test/*.cpp") + glob.glob(SN + "/examples/*.cpp"))
            if not os.path.basename(s).startswith("compile_fail") or "_ca_" in os.path.basename(s)]

    def build(src):
        cmd = [cxx, "-std=c++20", "-w", opt, "-I", inc, "-I", B, "-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT"]
        cmd += ["-finline-functions", "-fmax-errors=0", "-fno-diagnostics-show-caret"] if fam == "gcc" \
            else ["-ferror-limit=0", "-fno-caret-diagnostics"]
        r = subprocess.run(cmd + ["-S", "-o", "-", src], capture_output=True, text=True, timeout=900)
        name = os.path.relpath(src, SN)
        if r.returncode == 0:
            n = len(re.findall(r"^\s+(?:bl|b|call|callq|jmp)\s+\S*_compile_assert_fail_", r.stdout, re.M))
            return name, "link %d" % n if n else "ok"
        msgs = collections.Counter()
        first = ""
        for text in r.stderr.splitlines():
            m = re.search(r"(?:fatal )?error: (.*)", text)
            if not m:
                continue
            a = re.search(r"_compile_assert_fail_\S* declared with (?:attribute error|'error' attribute): (.*)", m.group(1))
            if a:
                msgs[a.group(1)] += 1
            elif not first:
                first = m.group(1)
        if first or not msgs:
            return name, "other | %s" % (first or r.stderr[-200:].replace("\n", " "))
        return name, "assert | " + "; ".join("%s x%d" % kv for kv in sorted(msgs.items()))

    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        for name, text in pool.map(build, srcs):
            print(name + "\t" + text, flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
