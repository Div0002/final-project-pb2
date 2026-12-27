#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SEED="${YOCTO_SEED_DIR:-}"

if [[ "$ROOT" == /mnt/yocto-storage/* ]]; then
    mountpoint -q /mnt/yocto-storage || {
        echo "ERROR: Yocto storage is not mounted."
        exit 1
    }
fi

mkdir -p "$ROOT/layers"

while read -r name url branch revision; do
    dest="$ROOT/layers/$name"

    echo "=== Preparing $name ==="

    if [[ -d "$dest/.git" ]]; then
        if [[ "$(git -C "$dest" rev-parse HEAD 2>/dev/null || true)" != "$revision" ]] ||
           [[ -n "$(git -C "$dest" status --porcelain)" ]]; then
            echo "ERROR: Existing repository differs from expected clean revision: $dest"
            exit 1
        fi
    else
        if [[ -e "$dest" ]]; then
            echo "ERROR: Destination already exists: $dest"
            exit 1
        fi

        git init -q "$dest"
        git -C "$dest" remote add origin "$url"

        if [[ -n "$SEED" && -d "$SEED/$name/.git" ]]; then
            git -C "$dest" fetch --depth=1 "$SEED/$name" "$revision"
        else
            git -C "$dest" fetch --depth=1 origin "$revision" ||
                git -C "$dest" fetch origin "$branch"
        fi

        git -C "$dest" checkout --detach "$revision"
    fi

    test "$(git -C "$dest" rev-parse HEAD)" = "$revision"
    echo "PASS: $name $revision"
done < "$ROOT/yocto-sources.txt"
