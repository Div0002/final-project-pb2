# PocketBeagle 2 and TechLab BSP Integration

## Custom Yocto Layer

The `meta-pb2` layer integrates:

- USB Ethernet Gadget with static IP address 192.168.7.2.
- OpenSSH public-key authentication.
- TechLab device tree overlay.
- MMA8453 accelerometer kernel driver.
- PWM multicolor RGB LED kernel driver.
- Automatic startup using SysVinit services.

The TechLab overlay is merged into the base device tree
used by U-Boot. The original DTB is preserved as a
.stock file in the generated image.

## Local Authentication

After configuring the Yocto environment, supply an
Ed25519 SSH public key:

```bash
./scripts/provision-ssh.sh ~/.ssh/id_ed25519_pb2.pub
```

If local root authentication is not yet configured,
the script requests a root password for serial recovery.

Authentication files are stored under the ignored
build/conf directory.

SSH password authentication is disabled. SSH root access
is restricted to the development PC at 192.168.7.1.

This configuration is intended for local development,
not production deployment.

## Build the Image

```bash
./scripts/build-image.sh
```

The generated image is located at:

`build/deploy-ti/images/pocketbeagle2/core-image-minimal-pocketbeagle2.rootfs.wic.xz`

The build log is stored at:

`build/core-image-minimal.log`

## USB Ethernet

Configure the development PC's USB Ethernet interface
with static IP address 192.168.7.1/24.

Connect to the target using:

```bash
ssh -i ~/.ssh/id_ed25519_pb2 root@192.168.7.2
```

## Build Verification

The following checks passed on 2026-12-27:

- Eight Yocto layers configured.
- 2192 recipes parsed with zero errors.
- 6927 build tasks completed successfully.
- Zero build warnings in the final build.
- WIC image generated and compressed integrity verified.
- Merged TechLab device tree generated.
- USB networking and TechLab packages installed.
- Required accelerometer and RGB LED kernel modules installed.

The compressed image size was approximately 43 MB.

Physical boot, SSH authentication and hardware verification
are tracked separately in Sprint 1, issue S1-03.

## Security and Storage

Private keys, passwords, local authentication files,
generated images and build logs are not committed.

Yocto rm_work is enabled to limit intermediate build
disk consumption.
