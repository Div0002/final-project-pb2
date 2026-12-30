# Reproducible Yocto Setup

## Target Configuration

- Host: Ubuntu 24.04 LTS
- Yocto: Wrynose 6.0.5
- BitBake: 2.18.0
- Machine: pocketbeagle2
- Bootloader multiconfig: k3r5
- Distribution: poky

## Retrieve Sources

```bash
./scripts/fetch-yocto.sh
```

All five upstream repository revisions are pinned in
`yocto-sources.txt`.

An optional `YOCTO_SEED_DIR` can point to an existing
local directory containing the same repositories.

## Configure Build Environment

```bash
./scripts/setup-build.sh
```

Existing download and sstate cache locations can be supplied:

```bash
PB2_DL_DIR=/path/to/downloads \
PB2_SSTATE_DIR=/path/to/sstate-cache \
./scripts/setup-build.sh
```

The version-controlled BSP configuration is maintained in
`conf/pb2-base.conf` and `conf/pb2-bblayers.conf`.

## Validate Recipe Parsing

From the repository root:

```bash
export BITBAKEDIR="$PWD/layers/bitbake"
source layers/openembedded-core/oe-init-build-env "$PWD/build"
bitbake -p
bitbake-layers show-layers
```

## Ubuntu AppArmor

Ubuntu 24.04 may restrict BitBake's use of user namespaces.

If required, configure a dedicated AppArmor profile for the
absolute path of this project's BitBake executable.

Do not disable the system-wide user namespace restriction.
Run BitBake as an ordinary user, not as root.

## Validation Results

The following checks passed on the development PC:

- All five pinned repository revisions verified.
- Repeated source retrieval completed successfully.
- Seven upstream Yocto layers configured.
- PocketBeagle 2 machine selected.
- k3r5 multiconfig enabled.
- 2188 recipes parsed with zero errors.

Local source retrieval was tested using the previously
qualified repositories.

On 2026-12-30, fresh retrieval directly from the five upstream
repositories was independently verified in an isolated directory
without using a local source seed. All five retrieved Git revisions
matched yocto-sources.txt exactly.

The existing build environment and validated image were unchanged.

For the integrated BSP and image generation, see [BSP integration](bsp-integration.md).
Physical hardware testing is tracked in S1-03.

## Generated Files

The layers and build directories are excluded from Git.
Do not commit passwords, private keys or generated images.
