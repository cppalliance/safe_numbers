#!/usr/bin/env bash
# Tripwire for the safe_numbers adversarial review.
#
#   bash review/hooks/tripwire.sh --baseline   record the current state of the library files
#   bash review/hooks/tripwire.sh              compare against the baseline
#
# Exit 0: library files unchanged since the baseline.
# Exit 1: something under the protected paths changed (details printed).
# Exit 2: setup problem (not a git repo, no baseline).

set -u

root="${CLAUDE_PROJECT_DIR:-}"
if [ -z "$root" ]; then
    root="$(git rev-parse --show-toplevel 2>/dev/null)" || { echo "TRIPWIRE: not inside a git repository" >&2; exit 2; }
fi
cd "$root" || exit 2

baseline_file="review/.tripwire-baseline"
protected="include test doc examples extra meta modules CMakeLists.txt build.jam"

existing=""
for p in $protected; do
    [ -e "$p" ] && existing="$existing $p"
done

snapshot() {
    # Tracked changes (content-hashed), plus untracked files with their content hashes.
    # shellcheck disable=SC2086
    echo "status:"
    git status --porcelain --untracked-files=all -- $existing
    echo "diff-hash:"
    # shellcheck disable=SC2086
    git diff HEAD -- $existing | git hash-object --stdin
    echo "untracked:"
    # shellcheck disable=SC2086
    git ls-files --others --exclude-standard -- $existing | while IFS= read -r f; do
        printf '%s %s\n' "$(git hash-object -- "$f")" "$f"
    done
    echo "head:"
    git rev-parse HEAD
}

if [ "${1:-}" = "--baseline" ]; then
    mkdir -p review
    snapshot > "$baseline_file"
    echo "TRIPWIRE: baseline recorded in $baseline_file"
    if [ -n "$(sed -n '/^status:/,/^diff-hash:/p' "$baseline_file" | sed '1d;$d')" ]; then
        echo "TRIPWIRE: note: the library already had uncommitted changes when the baseline was taken:"
        sed -n '/^status:/,/^diff-hash:/p' "$baseline_file" | sed '1d;$d'
    fi
    exit 0
fi

if [ ! -f "$baseline_file" ]; then
    echo "TRIPWIRE: no baseline; run: bash review/hooks/tripwire.sh --baseline" >&2
    exit 2
fi

current="$(snapshot)"
if [ "$current" = "$(cat "$baseline_file")" ]; then
    echo "TRIPWIRE: clean"
    exit 0
fi

echo "TRIPWIRE: library files changed since the baseline!"
echo "--- baseline"
cat "$baseline_file"
echo "--- now"
echo "$current"
echo "Inspect with: git status -- $existing ; git diff -- $existing"
exit 1
