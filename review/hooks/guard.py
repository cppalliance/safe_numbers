#!/usr/bin/env python3
"""PreToolUse guard for the safe_numbers adversarial review agents.

Used from the `hooks:` front matter of .claude/agents/sn-*.md.

  guard.py --write-allow <prefix> [<prefix> ...]
      Edit / Write / NotebookEdit are allowed only for paths under one of the
      prefixes (relative to the project root). Everything else is blocked.

  guard.py --read-deny <prefix> [<prefix> ...]
      Read, Grep, Glob and Bash are blocked when they touch one of the prefixes.
      Grep/Glob whose search root contains a denied directory (e.g. the repo
      root) are blocked too, with a hint to pass a narrower path.

Both flags can be combined. Exit 0 allows the call; exit 2 blocks it and the
message on stderr is shown to the agent. The guard fails closed: unreadable
input blocks the call.
"""

import json
import os
import sys

WRITE_TOOLS = {"Edit", "Write", "NotebookEdit", "MultiEdit"}


def block(msg: str) -> None:
    print(f"Blocked by review guard: {msg}", file=sys.stderr)
    sys.exit(2)


def parse_args(argv):
    write_allow, read_deny, mode = [], [], None
    for a in argv:
        if a == "--write-allow":
            mode = "w"
        elif a == "--read-deny":
            mode = "r"
        elif mode == "w":
            write_allow.append(a.rstrip("/"))
        elif mode == "r":
            read_deny.append(a.rstrip("/"))
        else:
            block(f"bad guard arguments: {argv!r}")
    return write_allow, read_deny


def main() -> None:
    write_allow, read_deny = parse_args(sys.argv[1:])

    try:
        data = json.load(sys.stdin)
    except Exception as exc:  # fail closed
        block(f"cannot parse hook input ({exc})")

    tool = data.get("tool_name", "")
    ti = data.get("tool_input") or {}
    root = os.path.realpath(os.environ.get("CLAUDE_PROJECT_DIR") or data.get("cwd") or os.getcwd())
    cwd = os.path.realpath(data.get("cwd") or root)

    def resolve(p: str) -> str:
        p = os.path.expanduser(p)
        if not os.path.isabs(p):
            p = os.path.join(cwd, p)
        return os.path.realpath(p)

    def base(prefix: str) -> str:
        return os.path.realpath(os.path.join(root, prefix))

    def under(path: str, prefixes) -> bool:
        for pre in prefixes:
            b = base(pre)
            if path == b or path.startswith(b + os.sep):
                return True
        return False

    def contains_denied(path: str, prefixes) -> bool:
        """True if a denied directory lies inside `path` (path is an ancestor)."""
        for pre in prefixes:
            b = base(pre)
            if b == path or b.startswith(path.rstrip(os.sep) + os.sep):
                return True
        return False

    # ---- write allow-list -------------------------------------------------
    if write_allow and tool in WRITE_TOOLS:
        target = ti.get("file_path") or ti.get("notebook_path") or ""
        if not target:
            block(f"{tool} call without a file path")
        rp = resolve(target)
        if not under(rp, write_allow):
            allowed = ", ".join(p + "/" for p in write_allow)
            block(f"{tool} to {target} is outside this agent's write area ({allowed}). "
                  "The library is read-only during the review.")

    # ---- read deny-list ---------------------------------------------------
    if read_deny:
        denied = ", ".join(p + "/" for p in read_deny)
        if tool == "Read":
            target = ti.get("file_path") or ""
            if target and under(resolve(target), read_deny):
                block(f"reading {target} is not allowed for this agent ({denied} are off limits).")
        elif tool in ("Grep", "Glob"):
            search_root = resolve(ti.get("path") or cwd)
            pattern = str(ti.get("pattern") or "") + " " + str(ti.get("glob") or "")
            if under(search_root, read_deny) or any(p in pattern for p in read_deny):
                block(f"{tool} into {denied} is not allowed for this agent.")
            if contains_denied(search_root, read_deny):
                block(f"{tool} over {search_root} would include {denied}. "
                      "Pass a narrower path, e.g. path='include' or path='review/findings/<id>'.")
        elif tool == "Bash":
            cmd = str(ti.get("command") or "")
            for p in read_deny:
                if p in cmd or base(p) in cmd:
                    block(f"Bash commands may not touch {denied}.")

    sys.exit(0)


if __name__ == "__main__":
    main()
