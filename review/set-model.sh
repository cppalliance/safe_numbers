#!/usr/bin/env bash
# Switch the model used by the Mythos-tier review agents (sn-contract, sn-hunter, sn-validator).
#
#   review/set-model.sh claude-mythos-5-2   # default in the package
#   review/set-model.sh fable               # Claude Fable 5.2 (same model, extra safeguards)
#   review/set-model.sh opus                # cheaper dry run of the whole pipeline
#
# sn-harness, sn-triage and sn-design-critic stay on opus; edit their front matter by hand if needed.

set -euo pipefail

model="${1:?usage: review/set-model.sh <model-id-or-alias>   e.g. claude-mythos-5-2 | fable | opus}"
root="$(cd "$(dirname "$0")/.." && pwd)"

for agent in sn-contract sn-hunter sn-validator; do
    file="$root/.claude/agents/$agent.md"
    [ -f "$file" ] || { echo "missing $file" >&2; exit 1; }
    # Replace the first `model:` line (the one in the front matter). Portable: no sed -i.
    awk -v m="$model" '!done && /^model:/ { print "model: " m; done = 1; next } { print }' "$file" > "$file.tmp"
    mv "$file.tmp" "$file"
    echo "$agent -> $model"
done
