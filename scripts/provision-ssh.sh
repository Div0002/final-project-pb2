#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PUBKEY="${1:?Usage: provision-ssh.sh /path/to/ssh-public-key.pub}"
CONF="$ROOT/build/conf"

if [[ "$ROOT" == /mnt/yocto-storage/* ]]; then
    mountpoint -q /mnt/yocto-storage
fi

test -d "$CONF"
umask 077

# Accept an Ed25519 public key, never a private key.
awk 'NR == 1 && $1 == "ssh-ed25519" && NF >= 2 { valid=1 }
     END { exit !(NR == 1 && valid) }' "$PUBKEY"
ssh-keygen -lf "$PUBKEY" > /dev/null

install -m 0600 "$PUBKEY" "$CONF/pb2-ssh.pub"

if [[ ! -s "$CONF/pb2-auth.conf" ]]; then
    echo "Choose a strong root password for local serial console recovery."
    hash="$(openssl passwd -6)"
    escaped_hash="$(printf '%s' "$hash" | sed 's/\$/\\$/g')"

    {
        printf 'PB2_ROOT_HASH = "%s"\n' "$escaped_hash"
        cat <<'CONFEOF'
INHERIT += "extrausers"
EXTRA_USERS_PARAMS:append = " usermod -p '${PB2_ROOT_HASH}' root;"
CONFEOF
    } > "$CONF/pb2-auth.conf"

    unset hash escaped_hash
else
    echo "Existing local root authentication retained."
fi

chmod 0600 "$CONF/pb2-auth.conf"
echo "PASS: Local SSH provisioning"
