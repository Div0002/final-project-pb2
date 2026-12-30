# Final System Validation

## Project

Yocto-Based Embedded Motion Monitoring System on PocketBeagle 2

- Author: Vladimir Dimov (Div0002)
- Final validation date: 2026-12-30
- Implementation baseline: `d9754ef`
- Target: PocketBeagle 2 with TechLab expansion board
- Build system: Yocto Wrynose 6.0.5
- Kernel: Linux 6.12.57-ti
- Architecture: AArch64

## Acceptance Criteria Traceability

| ID | Acceptance criterion | Validation evidence | Result |
|---|---|---|---|
| AC-01 | MMA8453 detected automatically by device name | Physical acquisition and simulated IIO device discovery | PASS |
| AC-02 | Three-axis acceleration values acquired and converted to m/s² | Native unit tests and physical AArch64 acquisition | PASS |
| AC-03 | Measurements acquired nominally at 10 Hz | Physical TCP test measured 9.982 Hz | PASS |
| AC-04 | Configurable threshold distinguishes stationary and moving conditions | Physical tests with thresholds of 1 and 100 m/s²; final motion transition test | PASS |
| AC-05 | RGB LED correctly indicates stationary, motion and error states | Physical LED observation and simulated sensor failure test | PASS |
| AC-06 | Concurrent tasks exchange data safely using a mutex | Unit test with 10,000 concurrent publications and physical three-thread verification | PASS |
| AC-07 | Remote client receives correctly formatted measurements over USB Ethernet | Physical TCP monitoring and Python client tests | PASS |
| AC-08 | Invalid TCP requests and client disconnections are handled | Physical malformed request, client timeout, disconnection and recovery tests | PASS |
| AC-09 | Application starts automatically after boot | Physical cold boot and SysVinit service verification | PASS |
| AC-10 | Application shuts down cleanly and releases resources | Physical SIGINT, SIGTERM and service stop tests; worker threads joined, LED off and listener closed | PASS |
| AC-11 | Unit tests and physical integration tests pass | Final native regression suite and hardware validation | PASS |

All eleven project acceptance criteria passed.

## Final End-to-End Monitoring Test

The application was running from its permanent installation in the
Yocto image without manual deployment.

| Measurement | Result |
|---|---|
| TCP endpoint | 192.168.7.2:9000 |
| Expected acquisition frequency | 10 Hz |
| Measured acquisition frequency | 9.982 Hz |
| Frequency deviation | -0.18% |
| Received measurements | 80/80 |
| First measurement sequence | 10735 |
| Last measurement sequence | 10933 |
| Initial stationary state | PASS |
| Physical motion detection | PASS |
| Return to stationary state | PASS |
| Continuous increasing sequence | PASS |

The acquisition frequency was estimated using the difference between
the first and last published sequence numbers divided by the elapsed
host monotonic time.

The final test used a nominal frequency tolerance of +/-10%.
This measurement verifies average acquisition frequency, not
hard real-time timing guarantees or individual sample jitter.

## Final TCP Failure Handling

| Test | Result |
|---|---|
| Malformed request rejected with ERR,BAD_REQUEST | PASS |
| Incomplete TCP request timeout | PASS, 2.000 seconds |
| Client disconnection handled | PASS |
| Valid measurement received after client failure | PASS |

The permanently installed application remained operational
after the TCP failure tests.

## Automatic Startup and Service Lifecycle

| Test | Result |
|---|---|
| Physical boot and automatic startup | PASS |
| Permanent executable at /usr/bin/pb2-motion | PASS |
| Three POSIX threads | PASS |
| SysVinit runlevel 5 registration | PASS |
| Service stop | PASS |
| SIGTERM shutdown | PASS |
| Sensor and TCP worker threads joined | PASS |
| Application exit status 0 | PASS |
| LED switched off during shutdown | PASS |
| TCP listener closed during shutdown | PASS |
| Manual service start | PASS |
| Repeated start without duplicate instances | PASS |
| Service restart | PASS |
| TCP communication after restart | PASS |

## Automated Software Tests

The final native application was rebuilt and the complete automated
test suite passed.

- Accelerometer acquisition and conversion.
- Motion threshold, hold time and retriggering.
- RGB channel mapping and LED states.
- Shared-state synchronization with 10,000 concurrent publications.
- TCP protocol formatting and error handling.
- Finite and continuous application execution.
- SIGINT and SIGTERM shutdown.
- Sensor failure propagation and resource cleanup.
- Invalid command-line arguments.
- Python monitoring client.
- Fragmented, malformed and oversized TCP requests.
- Slow-client timeout and disconnection recovery.
- TCP bind conflict handling.
- Graceful shutdown with waiting client.
- Remote sensor failure propagation.

GitHub Actions runs for all nine implementation milestones completed
successfully through commit `d9754ef`.

Hardware-specific tests were executed separately on physical hardware.

## Yocto Image Verification

Image:

    build/deploy-ti/images/pocketbeagle2/core-image-minimal-pocketbeagle2.rootfs.wic.xz

Compressed size: approximately 43 MB.

SHA-256:

    ef38edd240ff2c63f776182d82f797a933ef03e366e0a6f450583d5864d7f333

Final verification confirmed:

- Pinned Yocto source revisions unchanged.
- Independent upstream retrieval of all five pinned revisions passed.
- Yocto setup checks passed.
- Native application rebuilding and regression tests passed.
- Compressed image integrity passed.
- Image SHA-256 checksum matched.
- No local authentication files or generated images committed.

The documented source revisions and build configuration enable
rebuilding the system. Byte-identical image reproduction across
independent builds was not verified.

## Validation References

- [Application design and acceptance criteria](application-design.md)
- [Hardware validation](hardware-validation.md)
- [Accelerometer acquisition](accelerometer-acquisition.md)
- [Motion detection and RGB LED control](motion-detection.md)
- [Threading and automated tests](threading-and-tests.md)
- [TCP monitoring](tcp-monitoring.md)
- [Yocto application integration](yocto-application-integration.md)

## Known Limitations

- TCP monitoring is intended for a trusted direct USB Ethernet connection.
- TCP application-layer authentication and encryption are not implemented.
- Sampling is nominally periodic, without hard real-time guarantees.
- Motion detection measures changes in acceleration, not displacement.
- Automatic restart after an unexpected application failure is not implemented.
- The application reuses existing Linux kernel device drivers.

## Conclusion

The completed system satisfies all eleven defined acceptance criteria.

The application acquires accelerometer measurements, detects motion,
controls the RGB LED and provides remote TCP monitoring. It starts
automatically after boot and supports graceful shutdown.

The system has been validated through automated software tests,
Yocto image verification and physical PocketBeagle 2 hardware tests.
