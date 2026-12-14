#!/usr/bin/env bash
# Install the safe_numbers adversarial review into a safe_numbers checkout.
#   ./install.sh /path/to/safe_numbers
# Copies dot-claude/ -> <repo>/.claude/ and review/ -> <repo>/review/.
# Refuses to overwrite any existing file.
set -euo pipefail
repo="${1:?usage: ./install.sh /path/to/safe_numbers}"
here="$(cd "$(dirname "$0")" && pwd)"
[ -f "$repo/include/boost/safe_numbers.hpp" ] || { echo "$repo does not look like a safe_numbers checkout" >&2; exit 1; }
conflicts=0
while IFS= read -r f; do
    dest="$repo/${f/#dot-claude/.claude}"
    if [ -e "$dest" ]; then echo "exists, not overwriting: $dest" >&2; conflicts=1; fi
done < <(cd "$here" && find dot-claude review -type f)
[ "$conflicts" -eq 0 ] || { echo "Nothing installed. Move the files above aside and re-run." >&2; exit 1; }
(cd "$here" && find dot-claude review -type f) | while IFS= read -r f; do
    dest="$repo/${f/#dot-claude/.claude}"
    mkdir -p "$(dirname "$dest")"
    cp -p "$here/$f" "$dest"
    echo "installed ${dest#"$repo"/}"
done
chmod +x "$repo/review/hooks/guard.py" "$repo/review/hooks/tripwire.sh" "$repo/review/set-model.sh"
echo
echo "Done. Next: merge review/settings.review.json into .claude/settings.local.json,"
echo "then run 'claude --model opus' in $repo and type /sn-review contract"
