#!/usr/bin/env python3
# Screening runner: groups cases into chunks (one function per case), finds which cases draw a
# diagnostic, then confirms every case that disagrees with its expectation by a whole-TU build.
# usage: screen_run.py <casefile.py> <config> [jobs] [chunk]
import sys, os, re, subprocess, importlib.util, concurrent.futures, hashlib
ROOT = "/Users/mattborland/Documents/boost/libs/safe_numbers"
HERE = os.path.dirname(os.path.abspath(__file__))
src_b = open(os.path.join(HERE, 'battery.py')).read()
PRELUDE = re.search(r"PRELUDE = r'''(.*?)'''", src_b, re.S).group(1)
casefile, cfg = sys.argv[1], sys.argv[2]
jobs = int(sys.argv[3]) if len(sys.argv) > 3 else 4
chunk = int(sys.argv[4]) if len(sys.argv) > 4 else 60
spec = importlib.util.spec_from_file_location('c', casefile)
m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
extra = getattr(m, 'EXTRA_INC', '')
cases = m.cases()
tag = os.path.splitext(os.path.basename(casefile))[0]
extra_flags = ['-ferror-limit=0'] if cfg.startswith('clang') else ['-fmax-errors=0']

def compile_src(src):
    p = subprocess.run(['review/harness/bin/sn-cxx', cfg, src, '-fsyntax-only'] + extra_flags, cwd=ROOT, capture_output=True, text=True)
    return p.returncode, p.stdout + p.stderr

def run_chunk(k):
    part = cases[k:k + chunk]
    lines = (PRELUDE + extra).split('\n')
    spans = []
    for i, (name, exp, code) in enumerate(part):
        body = code.replace('void test()', 'void test_%d()' % i).rstrip('\n').split('\n')
        start = len(lines) + 1
        lines += body
        spans.append((start, len(lines), name, exp, code))
    src = os.path.join(HERE, 'bat', 'scr_%s_%s_%d.cpp' % (tag, cfg, k))
    open(src, 'w').write('\n'.join(lines) + '\n')
    rc, log = compile_src(src)
    flagged = set()
    base = os.path.basename(src)
    for mm in re.finditer(re.escape(base) + r':(\d+):\d+', log):
        ln = int(mm.group(1))
        for (s, e, name, exp, code) in spans:
            if s <= ln <= e:
                flagged.add(name)
    leads = []
    for (s, e, name, exp, code) in spans:
        rejected = name in flagged
        if (exp == 'R' and not rejected) or (exp == 'A' and rejected):
            leads.append((name, exp, code))
    return leads, len(part)

def confirm(item):
    name, exp, code = item
    h = hashlib.md5((name + code + cfg).encode()).hexdigest()[:10]
    src = os.path.join(HERE, 'bat', 'cf_%s.cpp' % h)
    open(src, 'w').write(PRELUDE + extra + '\n' + code + '\n')
    rc, log = compile_src(src)
    ok = (rc == 0)
    mm = re.search(r'error: (.*)', log)
    first = mm.group(1)[:200] if mm else ''
    sm = re.search(r'(?:static assertion failed|static_assert failed)[^\n]*', log)
    if sm:
        first = sm.group(0)[:200]
    return name, exp, ok, first, os.path.basename(src)

leads = []
total = 0
with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
    for l, n in ex.map(run_chunk, range(0, len(cases), chunk)):
        leads += l
        total += n
    print('%s %s: %d cases screened, %d need a whole-TU check' % (tag, cfg, total, len(leads)))
    res = list(ex.map(confirm, leads))
real = []
for name, exp, ok, first, src in res:
    if (exp == 'R' and ok) or (exp == 'A' and not ok):
        real.append((name, exp, ok, first, src))
print('%s %s: confirmed leads: %d' % (tag, cfg, len(real)))
for name, exp, ok, first, src in real:
    print('LEAD-%s\t%s\t%s\t%s' % ('ACCEPTED' if ok else 'REJECTED', name, first, src))
with open(os.path.join(HERE, 'scr_%s_%s.txt' % (tag, cfg)), 'w') as f:
    f.write('screened %d, whole-TU checks %d, confirmed leads %d\n' % (total, len(leads), len(real)))
    for name, exp, ok, first, src in res:
        f.write('%s\t%s\texpect=%s\tbuilt=%s\t%s\t%s\n' % ('LEAD' if ((exp == 'R' and ok) or (exp == 'A' and not ok)) else 'refuted', name, exp, ok, first, src))
