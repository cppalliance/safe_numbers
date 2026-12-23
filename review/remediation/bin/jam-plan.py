#!/usr/bin/env python3
"""Translate a Boost test Jamfile into a flat plan file for jam-suite.sh.

The plan is independent of the C++ standard and of the optimization level.
It depends only on the toolset family (gcc or clang) and the target OS.
Feature checks ([ requires ... ] and check-target-builds) are not evaluated
here: they are emitted as plan lines and evaluated by jam-suite.sh with the
real compiler.

Plan format (tab separated, '-' marks an empty field):
  #plan 1
  #feature  NAME DEFINE
  #ctb      ID SRC LIBS YES_FLAGS YES_LIBS NO_FLAGS NO_LIBS
  #libut    NAME SRCS FLAGS LIBS REQS
  #note     TEXT
  KIND TARGET SKIP SRCS FLAGS LINKS REQS VARIANT ARGS INPUTS
Paths in SRCS are relative to the library root. FLAGS and LINKS may contain
?ID (expands to the flags or the libs of the check ID), @LIB@ (library
root), and LINKS may contain @libut and @boosttest.
"""
import argparse
import os
import re
import sys

TEST_RULES = ("run", "run-fail", "compile", "compile-fail", "link", "link-fail")
SRC_EXT = (".cpp", ".cc", ".cxx", ".C")
IGNORE_STMT = ("import", "import-search", "require-b2", "use-project",
               "constant", "path-constant", "modules.poke", "using")
# Boost libraries that need compiled sources when linked (explicit table).
COMPILED_BOOST_LIBS = {
    "serialization", "wave", "log", "locale", "python", "mpi", "graph_parallel",
    "iostreams", "program_options", "filesystem", "regex", "thread", "fiber",
    "context", "coroutine", "process", "stacktrace", "nowide", "url", "json",
}
# Features that do not change how the compiler is driven.
IGNORED_FEATURES = {
    "test-info", "testing.arg", "testing.input-file", "threading", "runtime-link",
    "dependency", "debug-symbols", "optimization", "inlining", "install-type",
    "location", "instruction-set", "cxxstd", "cxxstd-dialect", "visibility",
}
COND_RE = re.compile(r"^((?:<[^>]+>[^,:<>]*)(?:,<[^>]+>[^,:<>]*)*):(<.+)$")
PROP_RE = re.compile(r"^<([^>]+)>(.*)$")


# ---------------------------------------------------------------- tokenizer

def tokenize(text):
    """Split Jam text into (token, line, quoted) tuples. Strips # comments."""
    toks = []
    i = 0
    n = len(text)
    line = 1
    while i < n:
        c = text[i]
        if c == "\n":
            line += 1
            i += 1
            continue
        if c in " \t\r":
            i += 1
            continue
        if c == "#":
            while i < n and text[i] != "\n":
                i += 1
            continue
        buf = []
        quoted = False
        start = line
        while i < n and text[i] not in " \t\r\n":
            ch = text[i]
            if ch == '"':
                quoted = True
                i += 1
                while i < n and text[i] != '"':
                    if text[i] == "\\" and i + 1 < n:
                        buf.append(text[i + 1])
                        i += 2
                        continue
                    if text[i] == "\n":
                        line += 1
                    buf.append(text[i])
                    i += 1
                i += 1
                continue
            buf.append(ch)
            i += 1
        toks.append(("".join(buf), start, quoted))
    return toks


def split_statements(toks):
    """Split on the standalone ; token (unquoted)."""
    stmts = []
    cur = []
    for t in toks:
        if t[0] == ";" and not t[2]:
            if cur:
                stmts.append(cur)
            cur = []
        else:
            cur.append(t)
    if cur:
        stmts.append(cur)
    return stmts


def split_fields(toks):
    """Split on standalone : tokens at bracket depth 0."""
    fields = [[]]
    depth = 0
    for t in toks:
        if not t[2] and t[0] == "[":
            depth += 1
        elif not t[2] and t[0] == "]":
            depth -= 1
        if not t[2] and t[0] == ":" and depth == 0:
            fields.append([])
        else:
            fields[-1].append(t)
    return fields


# ---------------------------------------------------------------- evaluator

class Plan(object):
    """State shared by every Jamfile of one plan."""

    def __init__(self, libroot, boost, toolset, target_os):
        self.libroot = os.path.normpath(libroot)
        self.boost = boost
        self.toolset = toolset
        self.target_os = target_os
        self.features = {}       # name -> define
        self.own_features = {}   # build.jam feature -> default value
        self.used_features = []
        self.ctbs = {}           # key -> id
        self.ctb_lines = []
        self.notes = []
        self.entries = []
        self.explicit = set()
        self.libut = None
        self.raw_counts = {}     # jamfile -> raw test statement count
        self.parsed_counts = {}

    def note(self, msg):
        if msg not in self.notes:
            self.notes.append(msg)

    def rel(self, path):
        """Path relative to the library root."""
        return os.path.relpath(os.path.normpath(path), self.libroot)

    def load_feature_table(self):
        path = os.path.join(self.boost, "libs", "config", "checks", "Jamfile.v2")
        pat = re.compile(r"^obj\s+(\S+)\s*:\s*test_case\.cpp\s+\S+\s*:\s*<define>(\S+)\s*;")
        with open(path) as f:
            for ln in f:
                m = pat.match(ln)
                if m:
                    self.features[m.group(1)] = m.group(2)

    def load_own_features(self):
        """Features that the library declares in build.jam; the first value is the default."""
        path = os.path.join(self.libroot, "build.jam")
        if os.path.exists(path):
            with open(path) as f:
                for m in re.finditer(r"^feature\.feature\s+(\S+)\s*:\s*(\S+)", f.read(), re.M):
                    self.own_features[m.group(1)] = m.group(2)

    def use_feature(self, name):
        if name not in self.features:
            return False
        if name not in self.used_features:
            self.used_features.append(name)
        return True


class Project(object):
    def __init__(self, plan, directory, parent=None, prefix=""):
        self.plan = plan
        self.dir = directory
        self.prefix = prefix
        self.vars = {}
        self.reqs = list(parent.reqs) if parent else []
        self.aliases = {}
        self.syslibs = set()
        self.locallibs = {}
        self.libs = {}           # all lib statements with sources
        self.libut_ref = None
        self.pending = []        # entries of this project

    # ---- expression evaluation
    def expand_token(self, tok):
        whole = re.match(r"^\$\(([^)\[]*)\)$", tok)
        if whole:
            return list(self.vars.get(whole.group(1), []))
        parts = re.split(r"(\$\([^)]*\))", tok)
        results = [""]
        for p in parts:
            if p == "":
                continue
            m = re.match(r"^\$\(([^)\[]*)\)$", p)
            vals = self.vars.get(m.group(1), []) if m else [p]
            results = [r + v for r in results for v in vals]
        return results

    def eval_tokens(self, toks):
        out = []
        i = 0
        while i < len(toks):
            t, line, q = toks[i]
            if t == "[" and not q:
                depth = 1
                j = i + 1
                while j < len(toks) and depth:
                    if not toks[j][2] and toks[j][0] == "[":
                        depth += 1
                    elif not toks[j][2] and toks[j][0] == "]":
                        depth -= 1
                    j += 1
                out.extend(self.call_rule(toks[i + 1:j - 1], line))
                i = j
                continue
            out.extend(self.expand_token(t))
            i += 1
        return out

    def call_rule(self, inner, line):
        if not inner:
            return []
        name = inner[0][0]
        groups = split_fields(inner[1:])
        vals = [self.eval_tokens(g) for g in groups]
        if name == "requires":
            return [("requires", n) for n in vals[0]]
        if name == "check-target-builds":
            target = vals[0][0] if vals and vals[0] else ""
            yes = vals[1] if len(vals) > 1 else []
            no = vals[2] if len(vals) > 2 else []
            return [("ctb", target, tuple(yes), tuple(no))]
        self.plan.note("unknown-rule-in-expression %s line %d" % (name, line))
        return []

    # ---- properties
    def flatten(self, items):
        cur = []
        for it in items:
            if isinstance(it, str) and it.startswith("-<"):
                tgt = it[1:]
                cur = [x for x in cur if x != tgt]
            else:
                cur.append(it)
        return cur

    def cond_true(self, cond, state):
        for part in cond.split(","):
            m = PROP_RE.match(part)
            if not m:
                return False
            feat, val = m.group(1), m.group(2)
            if feat == "toolset":
                if val != self.plan.toolset:
                    return False
            elif feat == "target-os":
                if val != self.plan.target_os:
                    return False
            elif feat in state:
                if state[feat] != val:
                    return False
            else:
                return False
        return True

    def resolve(self, items, usage=False):
        """Turn a property list into a result dict."""
        plan = self.plan
        cur = self.flatten(items)
        state = {"link": "static", "rtti": "on", "exception-handling": "on",
                 "warnings": "on", "variant": "any"}
        state.update(plan.own_features)
        for it in cur:
            if isinstance(it, str) and not COND_RE.match(it):
                m = PROP_RE.match(it)
                if m and m.group(1) in ("link", "rtti", "exception-handling", "warnings", "variant"):
                    state[m.group(1)] = m.group(2)
        flat = []
        for it in cur:
            if isinstance(it, str):
                m = COND_RE.match(it)
                if m:
                    if self.cond_true(m.group(1), state):
                        flat.append(m.group(2))
                    continue
            flat.append(it)
        res = {"flags": [], "libs": [], "reqs": [], "ctbs": [], "variant": "any",
               "skip": None, "needs_libut": False, "link": "static",
               "warnings": "on", "werror": False, "eh": True, "rtti": True,
               "ordered": []}

        def skip(reason):
            if res["skip"] is None:
                res["skip"] = reason

        for it in flat:
            if isinstance(it, tuple):
                if it[0] == "requires":
                    if not plan.use_feature(it[1]):
                        skip("unknown-feature-" + it[1])
                    elif it[1] not in res["reqs"]:
                        res["reqs"].append(it[1])
                elif it[0] == "ctb":
                    cid = self.register_ctb(it)
                    if cid:
                        res["ctbs"].append(cid)
                    else:
                        skip("unresolved-check-target-builds-" + it[1])
                continue
            if it in ("release", "debug"):
                res["variant"] = it
                continue
            m = PROP_RE.match(it)
            if not m:
                plan.note("unknown-property %s" % it)
                continue
            feat, val = m.group(1), m.group(2)
            if feat == "define":
                res["ordered"].append(("f", "-D" + val))
            elif feat in ("cxxflags", "cflags"):
                for w in val.split():
                    res["ordered"].append(("f", w))
            elif feat == "linkflags":
                for w in val.split():
                    res["ordered"].append(("l", w))
            elif feat == "include":
                res["ordered"].append(("f", "-I@LIB@/" + plan.rel(os.path.join(self.dir, val))))
            elif feat == "warnings":
                res["warnings"] = val
            elif feat == "warnings-as-errors":
                res["werror"] = (val == "on")
            elif feat == "exception-handling":
                res["eh"] = (val == "on")
            elif feat == "rtti":
                res["rtti"] = (val == "on")
            elif feat == "link":
                res["link"] = val
            elif feat == "variant":
                res["variant"] = val
            elif feat == "build":
                if val == "no":
                    skip("build-no")
            elif feat == "toolset":
                if val != plan.toolset:
                    skip("toolset-" + val)
            elif feat == "target-os":
                if val != plan.target_os:
                    skip("target-os-" + val)
            elif feat == "library":
                self.apply_libref(val, res)
            elif feat in IGNORED_FEATURES:
                pass
            else:
                plan.note("ignored-feature <%s>%s" % (feat, val))
        if res["link"] == "shared":
            skip("link-shared")
        if res["variant"] == "profile":
            skip("variant-profile")
        return res

    def apply_libref(self, ref, res):
        plan = self.plan
        ref = ref.split("/<")[0]
        m = re.match(r"^/boost/([^/]+)//(.+)$", ref)
        if m:
            lib, target = m.group(1), m.group(2)
            if lib == "test" and target == "boost_unit_test_framework":
                res["libs"].append("@boosttest")
                return
            if plan.libut and target == plan.libut["name"]:
                res["libs"].append("@libut")
                res["needs_libut"] = True
                res["ordered"].extend(plan.libut["usage"])
                for cid in plan.libut["usage_ctbs"]:
                    res["ctbs"].append(cid)
                return
            if lib in COMPILED_BOOST_LIBS:
                if res["skip"] is None:
                    res["skip"] = "needs-boost_" + lib
                return
            return  # header-only library
        if ref in self.aliases:
            for src in self.aliases[ref]:
                if src.startswith("/boost/"):
                    self.apply_libref(src, res)
                else:
                    plan.note("alias-source-ignored %s" % src)
            return
        if ref in self.syslibs:
            res["libs"].append("-l" + ref)
            return
        if ref in self.locallibs:
            if res["skip"] is None:
                res["skip"] = "local-lib-" + ref
            return
        plan.note("unknown-library %s" % ref)
        res["libs"].append("-l" + ref)

    def register_ctb(self, it):
        _, target, yes, no = it
        plan = self.plan
        if "//" not in target:
            return None
        path, name = target.split("//", 1)
        jdir = os.path.normpath(os.path.join(self.dir, path))
        key = (jdir, name, tuple(yes), tuple(no))
        if key in plan.ctbs:
            return plan.ctbs[key]
        jf = None
        for cand in ("Jamfile.v2", "Jamfile"):
            if os.path.exists(os.path.join(jdir, cand)):
                jf = os.path.join(jdir, cand)
                break
        if jf is None:
            return None
        sub = Project(plan, jdir)
        with open(jf) as f:
            sub_stmts = split_statements(tokenize(f.read()))
        exe_src = None
        exe_libs = []
        for st in sub_stmts:
            toks = st
            if toks[0][0] == "local":
                toks = toks[1:]
            if toks[0][0] == "lib" and len(split_fields(toks[1:])) == 1:
                for v in sub.eval_tokens(toks[1:]):
                    sub.syslibs.add(v)
            elif toks[0][0] == "exe":
                fields = split_fields(toks[1:])
                vals = sub.eval_tokens(fields[0])
                srcv = sub.eval_tokens(fields[1]) if len(fields) > 1 else []
                if vals and vals[0] == name:
                    srcs = [v for v in srcv if v.endswith(SRC_EXT)]
                    exe_src = os.path.join(jdir, srcs[0]) if srcs else None
                    for v in srcv:
                        if v in sub.syslibs:
                            exe_libs.append("-l" + v)
        if exe_src is None:
            return None
        yr = self.resolve(list(yes))
        nr = self.resolve(list(no))
        cid = "c%d" % (len(plan.ctbs) + 1)
        plan.ctbs[key] = cid

        def fl(r):
            return " ".join([w for k, w in r["ordered"] if k == "f"]) or "-"

        def lb(r):
            ls = [w for k, w in r["ordered"] if k == "l"] + r["libs"]
            return " ".join(ls) or "-"
        plan.ctb_lines.append("\t".join([
            "#ctb", cid, plan.rel(exe_src), " ".join(exe_libs) or "-",
            fl(yr), lb(yr), fl(nr), lb(nr)]))
        return cid

    # ---- statements
    def run_file(self, path):
        with open(path) as f:
            text = f.read()
        self.plan.raw_counts[path] = len(re.findall(
            r"(?m)^[ \t]*(?:run|run-fail|compile|compile-fail|link|link-fail)[ \t\n]",
            "\n".join(re.sub(r"#.*$", "", ln) for ln in text.split("\n"))))
        self.plan.parsed_counts[path] = 0
        self.cur_path = path
        for st in split_statements(tokenize(text)):
            self.statement(st)

    def statement(self, toks):
        plan = self.plan
        first = toks[0][0]
        line = toks[0][1]
        if first == "local":
            toks = toks[1:]
            if not toks:
                return
            first = toks[0][0]
        if len(toks) >= 2 and toks[1][0] in ("=", "+=") and not toks[1][2]:
            vals = self.eval_tokens(toks[2:])
            if toks[1][0] == "+=":
                self.vars[first] = self.vars.get(first, []) + vals
            else:
                self.vars[first] = vals
            return
        if first == "project":
            for fld in split_fields(toks[1:])[1:]:
                if not fld:
                    continue
                kw = fld[0][0]
                if kw in ("requirements", "common-requirements"):
                    self.reqs.extend(self.eval_tokens(fld[1:]))
            return
        if first in TEST_RULES:
            self.add_test(first, toks, line)
            return
        if first == "alias":
            fields = split_fields(toks[1:])
            vals = self.eval_tokens(fields[0])
            if vals:
                srcs = self.eval_tokens(fields[1]) if len(fields) > 1 else []
                self.aliases[vals[0]] = srcs
            return
        if first == "lib":
            fields = split_fields(toks[1:])
            vals = self.eval_tokens(fields[0])
            if len(fields) == 1 and len(vals) >= 1:
                for v in vals:
                    self.syslibs.add(v)
                return
            name = vals[0]
            srcs = [v for v in (self.eval_tokens(fields[1]) if len(fields) > 1 else [])]
            req = self.eval_tokens(fields[2]) if len(fields) > 2 else []
            usage = self.eval_tokens(fields[4]) if len(fields) > 4 else []
            self.libs[name] = {"sources": srcs, "reqs": req, "usage": usage}
            self.locallibs[name] = srcs
            return
        if first == "explicit":
            for v in self.eval_tokens(toks[1:]):
                plan.explicit.add(v)
            return
        if first == "build-project":
            for v in self.eval_tokens(toks[1:]):
                sub_dir = os.path.normpath(os.path.join(self.dir, v))
                jf = None
                for cand in ("Jamfile.v2", "Jamfile"):
                    if os.path.exists(os.path.join(sub_dir, cand)):
                        jf = os.path.join(sub_dir, cand)
                        break
                if jf is None:
                    plan.entries.append(self.mk_skip("project", self.prefix + v, "missing-subproject"))
                    continue
                sub = Project(plan, sub_dir, parent=self, prefix=self.prefix + os.path.basename(sub_dir) + "/")
                sub.run_file(jf)
            return
        if first in IGNORE_STMT or first == "call-if":
            return
        if first in ("exe", "obj", "install", "make", "stage", "notfile"):
            fields = split_fields(toks[1:])
            vals = self.eval_tokens(fields[0])
            name = vals[0] if vals else "?"
            plan.entries.append(self.mk_skip(first, self.prefix + name, "unsupported-rule-" + first))
            return
        plan.entries.append(self.mk_skip("stmt", "line%d:%s" % (line, first), "unparsed-statement"))

    def mk_skip(self, kind, target, reason):
        return {"kind": kind, "target": target, "skip": reason, "srcs": [], "flags": [],
                "links": [], "reqs": [], "variant": "any", "args": [], "inputs": [],
                "name": target}

    def add_test(self, kind, toks, line):
        plan = self.plan
        fields = split_fields(toks[1:])
        while len(fields) < 5:
            fields.append([])
        srcs_raw = self.eval_tokens(fields[0])
        if kind in ("run", "run-fail"):
            # run sources : args : input-files : requirements : target-name
            args = self.eval_tokens(fields[1])
            inputs = self.eval_tokens(fields[2])
            ereqs = self.eval_tokens(fields[3])
            names = self.eval_tokens(fields[4])
        else:
            # compile sources : requirements : target-name
            args = []
            inputs = []
            ereqs = self.eval_tokens(fields[1])
            names = self.eval_tokens(fields[2])
        plan.parsed_counts[self.cur_path] += 1
        res = self.resolve(self.reqs + ereqs)
        skip = res["skip"]
        sources = []
        links = list(res["libs"])
        flags = []
        ctbs = list(res["ctbs"])
        reqs = list(res["reqs"])
        needs_libut = res["needs_libut"]
        first_src = None

        def add_source(tok):
            nonlocal skip, needs_libut
            if tok.endswith(SRC_EXT):
                p = plan.rel(os.path.join(self.dir, tok))
                sources.append(p)
                return True
            sub = {"libs": [], "skip": None, "ordered": [], "ctbs": [], "needs_libut": False}
            if tok.startswith("/boost/") or tok in self.aliases or tok in self.syslibs or tok in self.locallibs:
                if tok in self.aliases:
                    for s2 in self.aliases[tok]:
                        add_source(s2)
                    return True
                self.apply_libref(tok, sub)
                links.extend(sub["libs"])
                needs_libut = needs_libut or sub["needs_libut"]
                flags.extend([w for k, w in sub["ordered"] if k == "f"])
                ctbs.extend(sub["ctbs"])
                if sub["skip"] and skip is None:
                    skip = sub["skip"]
                return True
            if skip is None:
                skip = "unknown-source-" + tok
            return False

        for s in srcs_raw:
            add_source(s)
        for s in srcs_raw:
            if s.endswith(SRC_EXT):
                first_src = s
                break
        if len(names) >= 1:
            name = names[0]
        elif first_src:
            name = os.path.splitext(os.path.basename(first_src))[0]
        else:
            name = "line%d" % line
            if skip is None:
                skip = "no-source"
        for inp in inputs:
            if not os.path.exists(os.path.join(self.dir, inp)) and skip is None:
                skip = "input-file-missing-" + inp
        flag_list = []
        wmap = {"off": ["-w"], "on": ["-Wall"], "all": ["-Wall"], "extra": ["-Wall", "-Wextra"],
                "pedantic": ["-Wall", "-Wextra", "-pedantic"]}
        flag_list.extend(wmap.get(res["warnings"], []))
        if res["werror"]:
            flag_list.append("-Werror")
        if not res["eh"]:
            flag_list.append("-fno-exceptions")
        if not res["rtti"]:
            flag_list.append("-fno-rtti")
        for k, w in res["ordered"]:
            if k == "f":
                flag_list.append(w)
        flag_list.extend(flags)
        link_list = []
        for k, w in res["ordered"]:
            if k == "l":
                link_list.append(w)
        for l in links:
            if l not in link_list:
                link_list.append(l)
        for c in ctbs:
            tok = "?" + c
            if tok not in flag_list:
                flag_list.append(tok)
            if tok not in link_list:
                link_list.append(tok)
        if needs_libut and "@libut" not in link_list:
            link_list.insert(0, "@libut")
        for w in flag_list + link_list + args + inputs:
            if re.search(r"\s", w) and skip is None:
                skip = "value-with-space"
        plan.entries.append({
            "kind": kind, "target": self.prefix + name, "skip": skip,
            "srcs": sources, "flags": flag_list, "links": link_list,
            "reqs": reqs, "variant": res["variant"], "args": args, "inputs": inputs,
            "name": name})


# ---------------------------------------------------------------- library under test

def load_libut(plan):
    build = None
    for cand in ("build/Jamfile.v2", "build/Jamfile"):
        p = os.path.join(plan.libroot, cand)
        if os.path.exists(p):
            build = p
            break
    if build is None:
        return
    proj = Project(plan, os.path.dirname(build))
    proj.run_file(build)
    for name, spec in proj.libs.items():
        if not name.startswith("boost_") or not spec["sources"]:
            continue
        # Own requirements
        res = proj.resolve(spec["reqs"])
        usage = proj.resolve(spec["usage"], usage=True)
        srcs = [plan.rel(os.path.join(proj.dir, s)) for s in spec["sources"] if s.endswith(SRC_EXT)]
        flags = [w for k, w in res["ordered"] if k == "f"]
        libs = [w for k, w in res["ordered"] if k == "l"] + res["libs"]
        for c in res["ctbs"]:
            flags.append("?" + c)
            libs.append("?" + c)
        uflags = [("f", w) for k, w in usage["ordered"] if k == "f"]
        plan.libut = {
            "name": name, "srcs": srcs, "flags": flags, "libs": libs,
            "reqs": res["reqs"], "usage": uflags, "usage_ctbs": usage["ctbs"],
            "skip": res["skip"]}
        return


# ---------------------------------------------------------------- output

def find_jamfile(libroot):
    for cand in ("test/Jamfile.v2", "test/Jamfile"):
        p = os.path.join(libroot, cand)
        if os.path.exists(p):
            return p
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--lib-root", required=True)
    ap.add_argument("--boost", required=True)
    ap.add_argument("--toolset", required=True, choices=("gcc", "clang"))
    ap.add_argument("--target-os", required=True)
    ap.add_argument("--jamfile", default=None)
    ap.add_argument("--out", default="-")
    a = ap.parse_args()

    plan = Plan(a.lib_root, a.boost, a.toolset, a.target_os)
    plan.load_feature_table()
    plan.load_own_features()
    jf = a.jamfile or find_jamfile(plan.libroot)
    if jf is None:
        sys.stderr.write("jam-plan: no test Jamfile under %s\n" % plan.libroot)
        return 2
    load_libut(plan)
    top = Project(plan, os.path.dirname(jf))
    top.run_file(jf)

    # Raw statement count versus parsed test statements, per Jamfile.
    bad = False
    for path, raw in sorted(plan.raw_counts.items()):
        got = plan.parsed_counts.get(path, 0)
        if raw != got and path.startswith(os.path.join(plan.libroot, "test")):
            sys.stderr.write("jam-plan: statement count mismatch in %s: raw %d parsed %d\n" % (path, raw, got))
            bad = True

    entries = []
    seen = {}
    excluded = []
    for e in plan.entries:
        if e["name"] in plan.explicit and e["kind"] in TEST_RULES + ("exe", "install", "obj"):
            excluded.append(e["target"])
            continue
        if e["name"] in plan.explicit:
            excluded.append(e["target"])
            continue
        t = e["target"]
        if t in seen:
            seen[t] += 1
            plan.note("duplicate-target %s renamed" % t)
            e["target"] = "%s#%d" % (t, seen[t])
        else:
            seen[t] = 1
        entries.append(e)

    out = []
    out.append("#plan\t1")
    out.append("#toolset\t%s\t%s" % (plan.toolset, plan.target_os))
    out.append("#jamfile\t%s" % plan.rel(jf))
    for n in plan.used_features:
        out.append("#feature\t%s\t%s" % (n, plan.features[n]))
    out.extend(plan.ctb_lines)
    if plan.libut:
        lu = plan.libut
        out.append("\t".join(["#libut", lu["name"], " ".join(lu["srcs"]),
                              " ".join(lu["flags"]) or "-", " ".join(lu["libs"]) or "-",
                              ",".join(lu["reqs"]) or "-"]))
    for t in excluded:
        out.append("#explicit\t%s" % t)
    for n in plan.notes:
        out.append("#note\t%s" % n)
    out.append("#stats\tentries=%d explicit_excluded=%d" % (len(entries), len(excluded)))
    for e in entries:
        out.append("\t".join([
            e["kind"], e["target"], e["skip"] or "-",
            " ".join(e["srcs"]) or "-", " ".join(e["flags"]) or "-",
            " ".join(e["links"]) or "-", ",".join(e["reqs"]) or "-",
            e["variant"], " ".join(e["args"]) or "-", " ".join(e["inputs"]) or "-"]))
    text = "\n".join(out) + "\n"
    if a.out == "-":
        sys.stdout.write(text)
    else:
        with open(a.out, "w") as f:
            f.write(text)
    return 3 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
