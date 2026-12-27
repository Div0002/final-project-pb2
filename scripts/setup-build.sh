#!/usr/bin/env bash
set -e

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if [[ "$ROOT" == /mnt/yocto-storage/* ]]; then
    mountpoint -q /mnt/yocto-storage || {
        echo "ERROR: Yocto storage is not mounted."
        exit 1
    }
fi

export BITBAKEDIR="$ROOT/layers/bitbake"
export TEMPLATECONF="$ROOT/layers/openembedded-core/meta/conf/templates/default"

source "$ROOT/layers/openembedded-core/oe-init-build-env" "$ROOT/build"

cp "$ROOT/conf/pb2-bblayers.conf" "$ROOT/build/conf/bblayers.conf"

if ! grep -Fxq 'require ${TOPDIR}/../conf/pb2-base.conf' conf/local.conf; then
    cat >> conf/local.conf <<'CONF'

require ${TOPDIR}/../conf/pb2-base.conf
include ${TOPDIR}/conf/pb2-cache.conf
CONF
fi

if [[ -n "${PB2_DL_DIR:-}" || -n "${PB2_SSTATE_DIR:-}" ]]; then
    {
        if [[ -n "${PB2_DL_DIR:-}" ]]; then
            printf 'DL_DIR = "%s"\n' "$PB2_DL_DIR"
        fi
        if [[ -n "${PB2_SSTATE_DIR:-}" ]]; then
            printf 'SSTATE_DIR = "%s"\n' "$PB2_SSTATE_DIR"
        fi
    } > conf/pb2-cache.conf
fi

echo "PASS: PocketBeagle 2 build environment configured"
