#!/usr/bin/env python3
"""Compare two jam-suite result files.

usage: jam-diff.py BASE BRANCH      print regressions, improvements, changes
       jam-diff.py --counts FILE    print pass/fail/skip counts

A regression is an entry that is pass in BASE and anything else in BRANCH,
including missing from BRANCH or skipped in BRANCH. Exit status 1 if any
regression exists, 2 on usage or parse errors or an empty file, 0 otherwise.
A warning is printed when the compiler, flags or toolset header lines differ.
"""
import sys


def load(path):
    res = {}
    try:
        f = open(path)
    except OSError as e:
        sys.stderr.write("jam-diff: %s\n" % e)
        sys.exit(2)
    with f:
        for n, ln in enumerate(f, 1):
            ln = ln.rstrip("\n")
            if not ln or ln.startswith("#"):
                continue
            parts = ln.split(" ")
            if len(parts) != 3:
                sys.stderr.write("%s:%d: bad line: %s\n" % (path, n, ln))
                sys.exit(2)
            key = (parts[0], parts[1])
            if key in res:
                sys.stderr.write("%s:%d: duplicate entry %s %s\n" % (path, n, key[0], key[1]))
                sys.exit(2)
            res[key] = parts[2]
    return res


def header(path):
    """The '# key: value' lines of a result file."""
    h = {}
    with open(path) as f:
        for ln in f:
            if not ln.startswith("# "):
                continue
            k, sep, v = ln[2:].rstrip("\n").partition(": ")
            if sep and k not in h:
                h[k] = v
    return h


def counts(res):
    p = sum(1 for v in res.values() if v == "pass")
    s = sum(1 for v in res.values() if v.startswith("skipped:"))
    return p, len(res) - p - s, s


def fmt(key, *states):
    return "  %s %s: %s" % (key[0], key[1], " -> ".join(states))


def main(argv):
    if len(argv) == 3 and argv[1] == "--counts":
        p, f, s = counts(load(argv[2]))
        print("pass %d fail %d skipped %d total %d" % (p, f, s, p + f + s))
        return 0
    if len(argv) != 3:
        sys.stderr.write(__doc__)
        return 2
    base = load(argv[1])
    br = load(argv[2])
    if not base or not br:
        sys.stderr.write("jam-diff: %s has no entries\n" % (argv[1] if not base else argv[2]))
        return 2
    hb = header(argv[1])
    hr = header(argv[2])
    for key in ("compiler", "flags", "toolset"):
        if hb.get(key) != hr.get(key):
            print("WARNING: header '%s' differs: base [%s] branch [%s]" % (key, hb.get(key), hr.get(key)))
    regress = []
    improve = []
    changed = []
    only_base = []
    only_br = []
    for key in sorted(set(base) | set(br)):
        b = base.get(key)
        r = br.get(key)
        if b is None:
            only_br.append((key, r))
        elif r is None:
            only_base.append((key, b))
        elif b == r:
            continue
        elif b == "pass":
            regress.append((key, b, r))
        elif r == "pass":
            improve.append((key, b, r))
        else:
            changed.append((key, b, r))
    for key, b in only_base:
        if b == "pass":
            regress.append((key, b, "MISSING"))
    print("base:   pass %d fail %d skipped %d" % counts(base))
    print("branch: pass %d fail %d skipped %d" % counts(br))
    print("REGRESSIONS (%d): pass in base, not pass in branch" % len(regress))
    for key, b, r in regress:
        print(fmt(key, b, r))
    print("IMPROVEMENTS (%d)" % len(improve))
    for key, b, r in improve:
        print(fmt(key, b, r))
    print("CHANGED, neither side passes (%d)" % len(changed))
    for key, b, r in changed:
        print(fmt(key, b, r))
    print("ONLY IN BASE (%d)" % len(only_base))
    for key, b in only_base:
        print("  %s %s: %s" % (key[0], key[1], b))
    print("ONLY IN BRANCH (%d)" % len(only_br))
    for key, r in only_br:
        print("  %s %s: %s" % (key[0], key[1], r))
    return 1 if regress else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
