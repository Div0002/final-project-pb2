# Build and Deployment Guide

## 1. Prepare the Build Environment

Use Ubuntu 24.04 with the required Yocto host build dependencies.

Follow the [Reproducible Yocto Setup](yocto-setup.md).

From the repository root:

    ./scripts/fetch-yocto.sh
    ./scripts/setup-build.sh

If necessary, generate a dedicated Ed25519 SSH key pair:

    ssh-keygen -t ed25519 -f ~/.ssh/id_ed25519_pb2

Do not overwrite an existing key pair.

Provision the public key and build:

    ./scripts/provision-ssh.sh ~/.ssh/id_ed25519_pb2.pub
    ./scripts/build-image.sh

## 2. Prepare the Image

From the repository root:

    image=build/deploy-ti/images/pocketbeagle2/core-image-minimal-pocketbeagle2.rootfs.wic.xz
    xz -t "$image"
    sha256sum "$image"

Extract the WIC image:

    xz -dc "$image" > build/pb2-install.wic

## 3. Flash the microSD Card

Insert the microSD card into a USB card reader.

Identify the correct removable storage device:

    lsblk -o NAME,PATH,SIZE,MODEL,TRAN,RM,RO,FSTYPE,LABEL,MOUNTPOINTS

Unmount all mounted partitions belonging to the selected card.

WARNING: Flashing overwrites all data on the selected storage
device. Do not select the development computer's system disk
or Yocto storage disk.

The following procedure is for a removable USB card reader.
Enter the whole-device path, not a partition path.

    (
        set -e

        read -r -p "Confirmed microSD device path: " device

        test -b "$device"
        test "$(lsblk -dnro TYPE "$device")" = disk
        test "$(lsblk -dnro TRAN "$device")" = usb
        test "$(lsblk -dnro RM "$device")" = 1
        test "$(lsblk -dnro RO "$device")" = 0

        lsblk "$device"

        if lsblk -nrpo MOUNTPOINTS "$device" | grep -q '[^[:space:]]'; then
            echo "ERROR: Unmount all card partitions first."
            exit 1
        fi

        read -r -p "Type FLASH to erase the selected device: " confirm
        test "$confirm" = FLASH

        sudo dd if=build/pb2-install.wic of="$device" \
            bs=4M conv=fsync status=progress

        sudo cmp -n "$(stat -c %s build/pb2-install.wic)" \
            build/pb2-install.wic "$device"

        echo "PASS: Flashed image verified"
    )

Safely remove the card after verification.

## 4. Boot the PocketBeagle 2

1. Insert the microSD card into the PocketBeagle 2.
2. Connect USB power and Ethernet.
3. Allow the system to boot.
4. Verify that the TechLab RGB LED indicates the stationary state.

Configure the host USB Ethernet interface with the static IPv4
address 192.168.7.1/24.

The target address is 192.168.7.2.

Verify the connection:

    ping -c 3 192.168.7.2

## 5. Verify SSH Access

Connect using the dedicated local key:

    ssh -o IdentitiesOnly=yes \
        -i ~/.ssh/id_ed25519_pb2 \
        root@192.168.7.2

Verify the SSH host key fingerprint before accepting a new host key.
If a newly flashed image generates a different host key, verify it
using a trusted physical console or by reading the public host key
from the card's root filesystem.

Do not disable SSH host key verification.

## 6. Verify Application Startup

On the target:

    /etc/init.d/pb2-motion status

The application should already be running.

From the development computer:

    python3 client/pb2_monitor.py

Move the board gently and verify motion detection and RGB LED
indication. Return the board to a stable surface and confirm
the stationary state.

See [Final System Validation](final-validation.md) for the recorded
acceptance results.

## Reproducibility Scope

All five pinned upstream source revisions were retrieved independently
on 2026-12-30 without using a local source seed.

The configured Yocto environment produced a successfully validated
bootable image. The image was flashed and verified byte-for-byte
against the decompressed WIC file.

A separate clean build on an independent workstation and
byte-identical reproduction across independent builds were not verified.
