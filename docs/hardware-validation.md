# Hardware Smoke Test Results

## Test Environment

- Date: 2026-12-27
- Board: PocketBeagle 2
- Expansion board: TechLab
- Architecture: AArch64
- Kernel: 6.12.57-ti
- Build system: Yocto Wrynose 6.0.5
- Communication: USB Ethernet and SSH
- Target IP: 192.168.7.2
- Host IP: 192.168.7.1

## Test Execution

After flashing and booting the image, establish SSH trust
using the host-key alias pb2-yocto-final.

Run the hardware tests from the development PC:

```bash
./scripts/run-hardware-smoke.sh
```

Move the board when prompted and visually confirm the
RGB LED color sequence.

The remote script verifies the hardware interfaces.
The host script verifies the SSH result and requests
visual confirmation of the LED operation.

## Positive Test Results

| Test | Result |
|---|---|
| microSD image integrity | PASS |
| Fresh image boot | PASS |
| USB Ethernet connectivity | PASS |
| SSH public-key authentication | PASS |
| Automatic kernel module loading | PASS |
| MMA8453 sensor detection | PASS |
| Three-axis acceleration acquisition | PASS |
| Acceleration change detection | PASS |
| RGB LED sysfs control | PASS |
| Blue LED illumination | PASS |
| Green LED illumination | PASS |
| Red LED illumination | PASS |
| Complete hardware smoke test | PASS |

No manual kernel module loading or device tree modification
was required after boot.

### Accelerometer Measurements

The reported IIO acceleration scale was 0.038307.

| Condition | X raw | Y raw | Z raw |
|---|---:|---:|---:|
| Stationary baseline | 2 | -4 | 261 |
| During movement | -5 | -47 | 237 |

The smoke test uses a change threshold of 15 raw counts
to verify accelerometer responsiveness. This is a test
parameter, not the final application motion threshold.

### RGB LED Verification

The channel order is blue, green, red.

All three colors were visually confirmed, in addition
to automated sysfs intensity readback.

## Negative Test Results

The test was repeated without moving the board.

- No acceleration change above the test threshold detected.
- Expected failure message generated.
- Exit status: 1.
- Negative test result: PASS.

## Automated Verification

GitHub Actions verifies the syntax of the hardware test scripts.
Physical hardware tests are executed locally against the
PocketBeagle 2 and are not represented as hardware CI tests.
