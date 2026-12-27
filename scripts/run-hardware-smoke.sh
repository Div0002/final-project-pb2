#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if [[ "$ROOT" == /mnt/yocto-storage/* ]]; then
    mountpoint -q /mnt/yocto-storage
fi

if ! ssh -T \
    -o IdentitiesOnly=yes \
    -o StrictHostKeyChecking=yes \
    -o HostKeyAlias=pb2-yocto-final \
    -o ConnectTimeout=10 \
    -i "${PB2_SSH_KEY:-$HOME/.ssh/id_ed25519_pb2}" \
    root@192.168.7.2 sh -s < "$ROOT/tests/hardware-smoke-target.sh"; then
    echo "FAIL: Remote hardware smoke test"
    exit 1
fi

read -r -p "Did the RGB LED illuminate blue, green and red? Type yes: " answer

if [[ "$answer" != yes ]]; then
    echo "FAIL: Visual RGB LED verification"
    exit 1
fi

echo "PASS: Complete hardware smoke test"
