import re, subprocess, sys, os, glob, tempfile
root = '.'
docs = glob.glob('doc/modules/ROOT/pages/*.adoc') + glob.glob('doc/modules/ROOT/partials/*.adoc')
want = {}
for d in docs:
    s = open(d).read()
    for m in re.finditer(r'include::example\$([A-Za-z0-9_]+\.cpp)\[\]\n----\n\n?(?:Output|Example output|Possible output)[^\n]*:\n----\n(.*?)\n----', s, re.S):
        want.setdefault(m.group(1), []).append((d, m.group(2)))
names = sys.argv[1:] or sorted(want)
tmp = tempfile.mkdtemp(prefix='l05ex')
for n in names:
    if n not in want:
        print('NO-DOC-OUTPUT', n); continue
    src = os.path.join('examples', n)
    exe = os.path.join(tmp, n + '.exe')
    for cfg in ['gcc-O2']:
        r = subprocess.run(['review/harness/bin/sn-cxx', cfg, src, '-o', exe], capture_output=True, text=True)
        if r.returncode != 0:
            print('BUILD-FAIL', cfg, n, r.stderr[:300].replace('\n', ' | ')); continue
        try:
            p = subprocess.run([exe], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=60)
        except Exception as e:
            print('RUN-FAIL', cfg, n, e); continue
        out = '\n'.join(l.rstrip() for l in p.stdout.rstrip('\n').split('\n'))
        for (d, w) in want[n]:
            w = '\n'.join(l.rstrip() for l in w.split('\n'))
            if out.strip() == w.strip():
                print('same', cfg, n, 'rc', p.returncode)
            else:
                print('DIFF', cfg, n, 'rc', p.returncode, 'doc', d)
                import difflib
                for l in difflib.unified_diff(w.strip().split('\n'), out.strip().split('\n'), 'doc', 'actual', lineterm='', n=0):
                    print('   ', l)
