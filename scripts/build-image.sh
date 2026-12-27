#!/usr/bin/env bash
set -e
set -o pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if [[ "$ROOT" == /mnt/yocto-storage/* ]]; then
    mountpoint -q /mnt/yocto-storage
fi

test -s "$ROOT/build/conf/pb2-auth.conf"
test -s "$ROOT/build/conf/pb2-ssh.pub"

export BITBAKEDIR="$ROOT/layers/bitbake"
source "$ROOT/layers/openembedded-core/oe-init-build-env" "$ROOT/build"

LOG="$ROOT/build/core-image-minimal.log"

if bitbake core-image-minimal 2>&1 | tee "$LOG"; then
    echo "PASS: Yocto image build completed" | tee -a "$LOG"
else
    rc=$?
    echo "FAIL: Yocto image build exited with status $rc" | tee -a "$LOG"
    exit "$rc"
fi
