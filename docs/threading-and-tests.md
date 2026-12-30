# POSIX Threading and Application Validation

## Architecture

The application supports three POSIX threads in default TCP mode (two in sensor-only mode):

- Main thread: initialization, signal handling and lifecycle management.
- Sensor worker: accelerometer acquisition, motion detection,
  RGB LED control and measurement publication.
- TCP server worker: remote monitoring requests.

## Synchronization

The monitor_state module protects the latest measurement
snapshot using a POSIX mutex.

Each published measurement contains a sequence number,
monotonic timestamp, acceleration values and motion status.

Hardware operations are performed outside the mutex.

The shared state also provides the interface for the TCP server.

## Execution

Continuous operation is enabled by default:

    pb2-motion

Finite execution remains available for testing:

    pb2-motion --samples 120 --threshold 1.0

Continuous operation logs state transitions rather than
every individual measurement.

## Graceful Shutdown

SIGINT and SIGTERM are blocked before worker creation
and processed synchronously by the main thread.

The main thread requests worker termination, joins the
worker and destroys the shared mutex.

The worker switches off the RGB LED before termination.

## Automated Tests

Execute on the Ubuntu development host:

    make -C app test

| Test | Result |
|---|---|
| Accelerometer acquisition and conversion | PASS |
| Motion threshold and hold boundaries | PASS |
| Motion retriggering | PASS |
| RGB channel mapping and state control | PASS |
| 10000 shared-state publications | PASS |
| Finite threaded execution | PASS |
| Continuous operation and SIGINT | PASS |
| Continuous operation and SIGTERM | PASS |
| Sensor failure propagation | PASS |
| Invalid command-line arguments | PASS |

Automated tests use simulated sysfs attributes and
require no physical hardware or root privileges.

The complete test suite is configured in GitHub Actions.

## Physical Hardware Validation (Sprint 2 baseline)

Platform: PocketBeagle 2 with TechLab Cape.
Operating system: Yocto Wrynose, Linux 6.12.57-ti.

| Test | Result |
|---|---|
| Native compilation | PASS |
| AArch64 cross-compilation | PASS |
| POSIX thread count | 2 |
| Finite execution | 120 samples, PASS |
| Continuous execution with SIGTERM | 101 samples, PASS |
| Continuous execution with SIGINT | 533 samples, PASS |
| Motion detection during threaded operation | PASS |
| LED shutdown | PASS |
| Worker join and successful exit | PASS |

Total physical measurements during S2-03: 754.

## Limitations

The 100 ms sampling period is nominal and does not
constitute a hard real-time timing guarantee.

Hardware errors terminate the application after error
indication and cleanup.

TCP/IP monitoring is implemented; see [TCP/IP monitoring](tcp-monitoring.md).
Permanent Yocto installation and automatic startup are implemented and validated.
See [Yocto application integration](yocto-application-integration.md).
