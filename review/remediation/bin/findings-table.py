#!/usr/bin/env python3
"""Run every review/findings/<id>/run.sh through sn-matrix and print one row per finding.

  findings-table.py <tree with include/> <jobs> [config...]     (default configs: gcc-O2 clang-O2)

The headers, tests, examples and docs come from <tree>, the harness and the findings from this
repository, so a frozen worktree can be measured while the live headers change.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

REPO = os.path.realpath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
CLUSTERS = os.path.join(REPO, "review", "triage", "CLUSTERS.md")


def cluster_of():
    """Maps each finding id to its cluster and to the text in parentheses of its Members line."""
    out, cluster = {}, None
    for line in open(CLUSTERS, encoding="ascii", errors="replace"):
        head = re.match(r"### (K-\d+)", line)
        if head:
            cluster = head.group(1)
        if cluster and line.startswith("- **Members:**"):
            for fid, text in re.findall(r"((?:HX|L\d\d)-[F\d-]+) \(([^)]*)\)", line):
                out.setdefault(fid, (cluster, text))
    return out


def main():
    tree, jobs = os.path.realpath(sys.argv[1]), int(sys.argv[2])
    configs = sys.argv[3:] or ["gcc-O2", "clang-O2"]
    root = tempfile.mkdtemp(prefix="sn-findings.")
    for name in os.listdir(tree):
        if name not in ("review", ".git"):
            os.symlink(os.path.join(tree, name), os.path.join(root, name))
    os.symlink(os.path.join(REPO, "review"), os.path.join(root, "review"))

    base = os.path.join(REPO, "review", "findings")
    ids = sorted(d for d in os.listdir(base) if os.path.isfile(os.path.join(base, d, "run.sh")))
    clusters = cluster_of()

    def run(task):
        fid, cfg = task
        proc = subprocess.run(["review/harness/bin/sn-matrix", f"review/findings/{fid}/run.sh", cfg],
                              cwd=root, capture_output=True, text=True, errors="replace")
        rows = [l for l in proc.stdout.splitlines() if l.startswith(cfg + " ")]
        text = rows[0][len(cfg):].strip() if rows else "no result: " + proc.stderr.strip()[:100]
        return re.sub(r"\s*\[\d+s\]$", "", text)

    tasks = [(fid, cfg) for fid in ids for cfg in configs]
    with ThreadPoolExecutor(jobs) as pool:
        results = dict(zip(tasks, pool.map(run, tasks)))
    shutil.rmtree(root)

    print(f"tree: {tree}")
    for fid in ids:
        cluster, text = clusters.get(fid, ("none", "not in a cluster"))
        cells = " | ".join(results[(fid, cfg)] for cfg in configs)
        upstream = "upstream" if "upstream" in text else "own"
        print(f"{cluster} | {fid} | {upstream} | {cells}")


main()
