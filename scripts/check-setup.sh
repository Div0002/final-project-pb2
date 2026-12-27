#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

echo "=== Shell syntax ==="
bash -n scripts/fetch-yocto.sh
bash -n scripts/setup-build.sh
bash -n scripts/provision-ssh.sh
bash -n scripts/build-image.sh
bash -n scripts/run-hardware-smoke.sh
sh -n tests/hardware-smoke-target.sh
bash -n scripts/provision-ssh.sh
bash -n scripts/build-image.sh
bash -n scripts/run-hardware-smoke.sh
sh -n tests/hardware-smoke-target.sh

echo "=== Source manifest ==="
awk '
BEGIN {
    required["bitbake"] = 1
    required["openembedded-core"] = 1
    required["meta-yocto"] = 1
    required["meta-arm"] = 1
    required["meta-ti"] = 1
}
{
    if (NF != 4 || !($1 in required) || seen[$1]++ ||
        $2 !~ /^https:\/\// ||
        length($4) != 40 || $4 ~ /[^0-9a-f]/) {
        print "Invalid manifest entry: " $0
        failed = 1
    }
}
END {
    for (name in required)
        if (!seen[name]) failed = 1
    exit failed
}
' yocto-sources.txt

echo "=== Target machine ==="
grep -Fxq 'MACHINE = "pocketbeagle2"' conf/pb2-base.conf

echo "=== Generated directories excluded ==="
git check-ignore -q layers/example
git check-ignore -q build/example

echo "PASS: Yocto setup checks"
