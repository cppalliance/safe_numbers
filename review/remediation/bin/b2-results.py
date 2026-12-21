#!/usr/bin/env python3
# Turn a b2 test log into one "<target> <status>" line per test target, so two runs can be
# compared with jam-diff.py. Use a fresh --build-dir per run: an up-to-date target prints nothing.
# Usage: b2-results.py LOG [--expect PLAN] > RESULTS
#   PLAN is a jam-plan.py plan file; targets it lists that the log never mentions are "missing".
import re
import sys


def main():
    args = sys.argv[1:]
    if not args:
        sys.stderr.write("usage: b2-results.py LOG [--expect PLAN]\n")
        return 2
    log = args[0]
    plan = None
    if "--expect" in args:
        plan = args[args.index("--expect") + 1]

    status = {}
    test_re = re.compile(r"/([^/]+)\.test/")
    for line in open(log, errors="replace"):
        line = line.rstrip("\n")
        m = test_re.search(line)
        if not m:
            continue
        name = m.group(1)
        if line.startswith("**passed**"):
            status.setdefault(name, "pass")
        elif line.startswith("...failed "):
            action = line.split()[1]
            # A failure overrides a pass of the same target (b2 prints at most one of them).
            status[name] = "fail:" + action
        elif line.startswith("...skipped "):
            if status.get(name, "").startswith("fail"):
                continue
            status[name] = "skipped:lack-of-dependency"

    kinds = {}
    if plan:
        for line in open(plan):
            if line.startswith("#"):
                continue
            f = line.rstrip("\n").split("\t")
            if len(f) < 2 or f[0] == "stmt":
                continue
            kinds[f[1]] = f[0]
        for name in kinds:
            status.setdefault(name, "missing")

    for name in sorted(status):
        print("%s %s %s" % (kinds.get(name, "test"), name, status[name]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
