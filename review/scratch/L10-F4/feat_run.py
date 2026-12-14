#!/usr/bin/env python3
# Runs the accept-only feature cases grouped per type: one TU per type, one function per case.
# A diagnostic whose source line falls inside a case's function flags that case.
import sys, os, re, subprocess, importlib.util, concurrent.futures
ROOT = "/Users/mattborland/Documents/boost/libs/safe_numbers"
HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location('b', os.path.join(HERE, 'battery.py'))
src_b = open(os.path.join(HERE, 'battery.py')).read()
PRELUDE = re.search(r"PRELUDE = r'''(.*?)'''", src_b, re.S).group(1)
spec = importlib.util.spec_from_file_location('c', os.path.join(HERE, 'cases_features.py'))
m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
cfg = sys.argv[1]
groups = {}
for name, exp, code in m.cases():
    t = name.split()[-1]
    groups.setdefault(t, []).append((name, code))
def run(t):
    lines = (PRELUDE + m.EXTRA_INC).split('\n')
    spans = []
    for i, (name, code) in enumerate(groups[t]):
        body = code.replace('void test()', 'void test_%d()' % i).rstrip('\n').split('\n')
        start = len(lines) + 1
        lines += body
        spans.append((start, len(lines), name))
    src = os.path.join(HERE, 'bat', 'feat_%s.cpp' % t)
    open(src, 'w').write('\n'.join(lines) + '\n')
    p = subprocess.run(['review/harness/bin/sn-cxx', cfg, src, '-fsyntax-only'], cwd=ROOT, capture_output=True, text=True)
    log = p.stdout + p.stderr
    bad = {}
    base = os.path.basename(src)
    for mm in re.finditer(re.escape(base) + r':(\d+):\d+: (error|note|required from|  required from)?([^\n]*)', log):
        ln = int(mm.group(1))
        for (s, e, name) in spans:
            if s <= ln <= e:
                bad.setdefault(name, mm.group(0)[:230])
    return t, p.returncode, bad, log
with concurrent.futures.ThreadPoolExecutor(max_workers=int(sys.argv[2]) if len(sys.argv) > 2 else 4) as ex:
    for t, rc, bad, log in ex.map(run, list(groups)):
        print('%s %s rc=%d cases=%d flagged=%d' % (cfg, t, rc, len(groups[t]), len(bad)))
        for name, first in bad.items():
            print('   REJECTED %s :: %s' % (name, first))
        if rc != 0 and not bad:
            print('   (errors outside case bodies)'); print(log[:1500])
        open(os.path.join(HERE, 'bat', 'feat_%s_%s.log' % (t, cfg)), 'w').write(log)
