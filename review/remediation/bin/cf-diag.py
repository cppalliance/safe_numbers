#!/usr/bin/env python3
# Record why every compile-fail entry of test/Jamfile fails: "still fails" is not enough when an
# API change can replace the intended diagnostic with another one.
#
#   cf-diag.py <include dir> <gcc|clang> [--ca] > OUT
#
# One line per entry: name, number of errors, then every error text (paths and columns removed).
# --ca also builds the compile_fail_ca_* entries (g++ only, -O3 or the level of $(ca-req-ON), with the compile-assert define).
import concurrent.futures
import os
import re
import subprocess
import sys

B = "/Users/mattborland/Documents/boost"
SN = B + "/libs/safe_numbers"
CXX = {"gcc": "/opt/homebrew/bin/g++-16", "clang": "/usr/bin/clang++"}


def main():
    inc, fam = sys.argv[1], sys.argv[2]
    want_ca = "--ca" in sys.argv
    entries = []
    for line in open(SN + "/test/Jamfile"):
        m = re.match(r"\s*compile-fail\s+(\S+\.cpp)", line)
        if m:
            ca = re.search(r"\$\(ca-req(-O\d)?\)", line)
            entries.append((m.group(1), (ca.group(1) or "-O3") if ca else ""))

    def build(entry):
        src, ca = entry
        name = os.path.basename(src)[:-4]
        if ca and not want_ca:
            return name, "not run (compile-assert)"
        cmd = [CXX[fam], "-std=c++20", "-w", "-I", inc, "-I", B]
        if fam == "gcc":
            cmd += ["-fmax-errors=0", "-fno-diagnostics-show-caret"]
        else:
            cmd += ["-ferror-limit=0", "-fno-caret-diagnostics"]
        if ca:
            cmd += [ca, "-finline-functions", "-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT", "-S", "-o", "/dev/null"]
        else:
            cmd += ["-fsyntax-only"]
        r = subprocess.run(cmd + [os.path.join(SN, "test", src)], capture_output=True, text=True, timeout=600)
        errs = []
        for text in r.stderr.splitlines():
            m = re.match(r"(.*?):(\d+):(?:\d+:)? (?:fatal )?error: (.*)", text)
            if m:
                errs.append(os.path.basename(m.group(1)) + ": " + m.group(3))
        if r.returncode == 0:
            return name, "COMPILES"
        return name, "%d | %s" % (len(errs), " || ".join(errs) if errs else r.stderr[-300:].replace("\n", " "))

    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        for name, text in sorted(pool.map(build, entries)):
            print(name + "\t" + text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
