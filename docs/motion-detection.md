# Motion Detection and RGB LED Control

## Implementation

- `app/src/motion.c`: motion detection algorithm.
- `app/src/led.c`: TechLab RGB LED control.
- `app/src/main.c`: application integration.

Motion is detected using the Euclidean magnitude of the
difference between consecutive acceleration measurements:

    delta = sqrt(dx^2 + dy^2 + dz^2)

Measurements and thresholds are expressed in m/s².

## Configuration

| Parameter | Default |
|---|---|
| Sampling period | 100 ms |
| Motion threshold | 1.0 m/s² |
| Motion hold time | 1000 ms |
| LED brightness | Approximately 50% |

The first valid sample establishes the reference for the
next measurement without generating a motion event.

The application detects changes in acceleration rather
than absolute velocity or displacement.

## RGB LED States

| State | Indication |
|---|---|
| Stationary | Green |
| Motion detected | Blue |
| Hardware error | Red for two seconds, if LED control is available |
| Application shutdown | Off |

The RGB channel order is obtained from the kernel
multi_index attribute. Repeated writes are avoided
when the LED state remains unchanged.

## Usage

On the target, after deploying the executable:

    /tmp/pb2-motion --samples 200 --threshold 1.0

## Validation Results

Validated on physical PocketBeagle 2 hardware with the
TechLab Cape, using Linux 6.12.57-ti and Yocto Wrynose.

| Test | Result |
|---|---|
| Native compilation | PASS |
| AArch64 cross-compilation | PASS |
| Accelerometer sampling: 200 samples | PASS |
| Motion detection at 1.0 m/s² | PASS |
| Three motion indication cycles | PASS |
| One-second motion hold | PASS |
| Green and blue LED transitions | PASS |
| Missing sensor error injection | PASS |
| Red LED error indication | PASS |
| Error exit status 1 | PASS |
| LED shutdown | PASS |
| Threshold 100 m/s²: 80 inactive samples | PASS |
| Invalid threshold rejection | PASS |

At the default threshold, the maximum observed
acceleration change was 2.801 m/s².

At the increased threshold, the maximum observed
change was 3.203 m/s² without triggering motion.

## Limitations

The application now supports continuous threaded operation
and finite test execution.

See [POSIX threading and application validation](threading-and-tests.md).

TCP/IP communication is implemented; see [TCP/IP monitoring](tcp-monitoring.md).
Permanent Yocto installation and automatic startup are implemented and validated.
See [Yocto application integration](yocto-application-integration.md).
