# Generates h6_part<k>.cpp: bounded types over many bound shapes, each run through sweep<T>().
import random, sys
random.seed(20261212)
parts = int(sys.argv[1])
outdir = sys.argv[2]

def ulit(v):
    return ("%dU" % v) if v <= 0xFFFFFFFF else ("%dULL" % v)

def slit(v):
    if v == -(1 << 63):
        return "(-9223372036854775807LL - 1)"
    if -(1 << 31) <= v < (1 << 31):
        return "%d" % v if v != -(1 << 31) else "(-2147483647 - 1)"
    return "%dLL" % v

types = []
# unsigned
prev = -1
for bits in (8, 16, 32, 64):
    tmax = (1 << bits) - 1
    first = prev + 1 if prev >= 0 else 1      # smallest Max that selects this basis
    shapes = [(0, tmax), (1, tmax), (0, tmax - 1), (tmax - 1, tmax), (tmax - 3, tmax - 1), (0, first), (first - 1 if first > 1 else 0, first),
              (0, first + 1), (1, first + 5), (tmax // 2, tmax // 2 + 1), (tmax // 2 - 1, tmax // 2 + 2), (2, tmax), (0, (tmax + 1) // 2), ((tmax + 1) // 2, tmax)]
    for k in range(1, bits):
        p = 1 << k
        if p > first and random.random() < 0.35:
            shapes.append((random.choice([0, 1, p // 2, p - 1]), p))
            shapes.append((random.choice([0, 3, p // 2 + 1]), p - 1))
    for _ in range(14):
        hi = random.randint(first, tmax)
        lo = random.randint(0, hi - 1)
        shapes.append((lo, hi))
    for _ in range(6):
        hi = random.randint(first, tmax)
        lo = max(0, hi - random.randint(1, 60))
        shapes.append((lo, hi))
    for lo, hi in shapes:
        if lo < hi and hi >= first and hi <= tmax:
            types.append(("bounded_uint<%s, %s>" % (ulit(lo), ulit(hi)), lo, hi))
    prev = tmax
# signed
pmin, pmax = None, None
for bits in (8, 16, 32, 64):
    tmin, tmax = -(1 << (bits - 1)), (1 << (bits - 1)) - 1
    def selects(lo, hi):
        return tmin <= lo < hi <= tmax and (pmin is None or lo < pmin or hi > pmax)
    shapes = [(tmin, tmax), (tmin + 1, tmax), (tmin, tmax - 1), (tmin, tmin + 1), (tmax - 1, tmax), (tmin, 0), (0, tmax), (tmin, -1), (1, tmax), (-1, tmax),
              (tmin, 1), (tmin + 1, tmax - 1), (-tmax, tmax), (tmin, tmin + 2), (tmax - 2, tmax), (tmin // 2, tmax), (tmin, tmax // 2)]
    if pmin is not None:
        shapes += [(pmin - 1, 0), (0, pmax + 1), (pmin - 1, pmin), (pmax, pmax + 1), (pmin - 1, pmax + 1), (-1, pmax + 1), (pmin - 2, -1), (pmin - 1, pmax), (pmin, pmax + 1)]
    for _ in range(16):
        lo = random.randint(tmin, tmax - 1)
        hi = random.randint(lo + 1, tmax)
        shapes.append((lo, hi))
    for _ in range(8):
        lo = random.randint(tmin, tmax - 1)
        hi = min(tmax, lo + random.randint(1, 60))
        shapes.append((lo, hi))
    for _ in range(6):
        m = random.randint(1, tmax)
        shapes.append((-m, m))
        shapes.append((-m - 1 if -m - 1 >= tmin else -m, m))
    for lo, hi in shapes:
        if selects(lo, hi):
            types.append(("bounded_int<%s, %s>" % (slit(lo), slit(hi)), lo, hi))
    pmin, pmax = tmin, tmax

def wide(v):
    if v == -(1 << 63):
        return "(static_cast<wide>(-9223372036854775807LL) - 1)"
    if v > (1 << 63) - 1:
        return "static_cast<wide>(%dULL)" % v
    return "static_cast<wide>(%dLL)" % v

for k in range(parts):
    with open("%s/h6_part%d.cpp" % (outdir, k), "w") as f:
        f.write('#include "h6_sweep.hpp"\n\nint main()\n{\n')
        for i, (t, lo, hi) in enumerate(types):
            if i % parts == k:
                f.write('    sweep<%s>("%s", %s, %s);\n' % (t, t, wide(lo), wide(hi)))
        f.write('    std::printf("cases=%ld failures=%ld\\n", g_cases, g_fail);\n    return g_fail ? 1 : 0;\n}\n')
print(len(types), "types")
