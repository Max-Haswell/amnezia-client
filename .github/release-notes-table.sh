#!/usr/bin/env bash
set -euo pipefail

previous_tag="${1:-}"
current_tag="${2:-}"

if [ -n "$previous_tag" ]; then
    range=("${previous_tag}..${current_tag}")
else
    range=(--max-count=50 "$current_tag")
fi

index=0
while IFS=$'\t' read -r sha subject; do
    if [ -z "${sha}" ]; then
        continue
    fi
    index=$((index + 1))
    subject="${subject//|/\\|}"
    printf '| %d | %s | [%s](https://github.com/%s/commit/%s) |\n' \
        "$index" "$subject" "$sha" "${GITHUB_REPOSITORY}" "$sha"
done < <(git log --no-merges --reverse --pretty=format:'%h%x09%s' "${range[@]}"; echo)
