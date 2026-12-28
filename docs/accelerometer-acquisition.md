# Accelerometer Acquisition Validation

Date: 2026-12-28

## Implementation

- C acquisition module with dynamic MMA8453 discovery.
- Linux IIO sysfs interface.
- Validation of raw sensor attributes.
- Conversion to m/s² using the IIO scale.
- Nominal sampling interval: 100 ms.
- Monotonic sampling timer.

## Build

Native:

```bash
make -C app
```

AArch64 development build:

```bash
make -C app CC=aarch64-linux-gnu-gcc \
    BUILD_DIR=build/aarch64 LDFLAGS=-static
```

The development executable is deployed to the PB2
over SSH and executed without rebuilding Yocto.

## Verification Results

| Test | Result |
|---|---|
| Native compilation | PASS |
| AArch64 cross-compilation | PASS |
| Simulated IIO sensor discovery | PASS |
| Raw-to-physical-unit conversion | PASS |
| Invalid measurement rejection | PASS |
| Physical MMA8453 detection | PASS |
| Acquisition of 60 samples | PASS |
| Response to physical movement | PASS |

Sensor scale: 0.038307.

| Condition | X (m/s²) | Y (m/s²) | Z (m/s²) |
|---|---:|---:|---:|
| Stationary | 0.077 | -0.115 | 10.036 |
| Moving | 2.375 | 3.065 | 12.335 |
| Moving | 3.984 | 0.230 | 7.968 |
| Stationary again | 0.038 | -0.115 | 10.036 |

## Limitations

The initial implementation uses sequential sysfs
attribute reads rather than synchronized buffered
IIO acquisition.

The measurements are not independently calibrated.
The nominal sampling rate is implemented in software;
hard real-time timing is not claimed.
