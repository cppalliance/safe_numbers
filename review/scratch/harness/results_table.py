import os
import re
import sys

root = sys.argv[1]
rows = []
for cfg in ('gcc-O2', 'clang-O2'):
    d = os.path.join(root, cfg)
    for mode in ('full', 'throw', 'strict'):
        for t in ('u8', 'i8', 'u16', 'i16'):
            f = os.path.join(d, '%s-%s.txt' % (mode, t))
            if not os.path.exists(f):
                rows.append((cfg, mode, t, 'missing', '', ''))
                continue
            txt = open(f).read()
            m = re.search(r'^SWEEP \w+: (\d+) cases, (\d+) mismatches, ([\d.]+) s', txt, re.M)
            if not m:
                rows.append((cfg, mode, t, 'no SWEEP line', '', ''))
                continue
            rows.append((cfg, mode, t, '{:,}'.format(int(m.group(1))), m.group(2), m.group(3)))
print('| Config | Mode | Type | Cases | Mismatches | Seconds |')
print('|---|---|---|---:|---:|---:|')
for r in rows:
    print('| %s | %s | %s | %s | %s | %s |' % r)
