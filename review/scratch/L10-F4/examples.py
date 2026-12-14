#!/usr/bin/env python3
# Builds every host example the docs include and diffs its output with the "Output:" block of the page.
import os, re, subprocess, sys, glob
ROOT = "/Users/mattborland/Documents/boost/libs/safe_numbers"
cfg = sys.argv[1]
expected = {}
for page in glob.glob(os.path.join(ROOT, 'doc/modules/ROOT/pages/*.adoc')):
    txt = open(page).read()
    for m in re.finditer(r'include::example\$([\w/]+\.cpp)\[\]\n----\n(.*?)(?=\n====)', txt, re.S):
        name = m.group(1)
        rest = m.group(2)
        om = re.search(r'Output:\n----\n(.*?)\n----', rest, re.S)
        expected.setdefault(name, []).append((os.path.basename(page), om.group(1) if om else None))
out_dir = '/tmp/l10f4_examples_' + cfg
os.makedirs(out_dir, exist_ok=True)
for src in sorted(glob.glob(os.path.join(ROOT, 'examples/*.cpp'))):
    name = os.path.basename(src)
    if 'cuda' in name or 'sycl' in name or name.startswith('compile_fail') or 'fmt' in name or 'stacktrace' in name or 'safe_numerics' in name:
        print('%-45s skipped' % name); continue
    exe = os.path.join(out_dir, name[:-4])
    p = subprocess.run(['review/harness/bin/sn-cxx', cfg, src, '-o', exe], cwd=ROOT, capture_output=True, text=True)
    if p.returncode != 0:
        mm = re.search(r'error: (.*)', p.stdout + p.stderr)
        print('%-45s BUILD-FAIL %s' % (name, (mm.group(1) if mm else '')[:200])); continue
    try:
        r = subprocess.run([exe], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=60)
    except subprocess.TimeoutExpired:
        print('%-45s TIMEOUT' % name); continue
    got = r.stdout.rstrip('\n')
    exps = expected.get(name)
    if not exps:
        print('%-45s rc=%d (not included by a page)' % (name, r.returncode)); continue
    for page, exp in exps:
        if exp is None:
            print('%-45s rc=%d %s: no Output block' % (name, r.returncode, page)); continue
        if got.strip() == exp.strip():
            print('%-45s rc=%d %s: output matches' % (name, r.returncode, page))
        else:
            import difflib
            gl, el = [x.rstrip() for x in got.strip().split('\n')], [x.rstrip() for x in exp.strip().split('\n')]
            d = [l for l in difflib.unified_diff(el, gl, 'docs', 'got', lineterm='', n=0) if not l.startswith(('---', '+++', '@@'))]
            if not d:
                print('%-45s rc=%d %s: output matches (trailing space only)' % (name, r.returncode, page)); continue
            print('%-45s rc=%d %s: OUTPUT DIFFERS (%d diff lines)' % (name, r.returncode, page, len(d)))
            for l in d[:14]:
                print('      ' + l[:170])
