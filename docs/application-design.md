# Motion Monitoring Application Design

## 1. Hardware and Software Baseline

- PocketBeagle 2, AArch64.
- TechLab MMA8453 accelerometer and RGB LED.
- Yocto Wrynose 6.0.5.
- Linux kernel 6.12.57-ti.
- USB Ethernet: host 192.168.7.1, target 192.168.7.2.
- Existing Linux IIO and LED drivers.

The baseline was validated in S1-03.

See [Hardware Validation](hardware-validation.md)
and [BSP Integration](bsp-integration.md).

## 2. Accelerometer Interface

The application shall identify the IIO device by its
mma8453 name rather than assuming a fixed device number.

The sensor attributes are:

- in_accel_x_raw
- in_accel_y_raw
- in_accel_z_raw
- in_accel_scale

Acceleration in m/s² is calculated by multiplying each
raw measurement by its scale on the validated sensor.

The nominal sampling interval is 100 milliseconds.

## 3. Motion Detection

Calculate the magnitude of the acceleration-vector
difference between consecutive valid samples:

```
delta = sqrt(dx² + dy² + dz²)
```

Motion is detected when delta reaches or exceeds the
configured threshold.

- Default threshold: 1.0 m/s².
- Configurable through the application command line.
- Motion indication remains active for one second
  after the last detected movement.
- The initial valid sample establishes the baseline.

This is a simple motion detector, not an absolute
position or orientation measurement system.

## 4. RGB LED Interface

Device: `/sys/class/leds/rgb:`

| State | LED color |
|---|---|
| Stationary | Green |
| Motion detected | Blue |
| Hardware error | Red, if LED control is available |
| Application stopped | Off |

The application verifies the channel order using
multi_index and controls the LED through multi_intensity
and brightness.

The validated hardware channel order is blue, green, red.

## 5. Thread Architecture

The C application, named pb2-motion, will contain:

### Main thread

- Parse configuration.
- Initialize shared state.
- Start worker threads.
- Handle SIGINT and SIGTERM.
- Coordinate orderly shutdown.

### Sensor worker thread

- Acquire accelerometer measurements every 100 ms.
- Convert raw measurements to physical units.
- Perform motion detection.
- Update the RGB LED.
- Publish the latest measurement and status.

### TCP server thread

- Listen on 192.168.7.2:9000.
- Accept one client at a time.
- Receive and validate measurement requests.
- Return the latest measurement snapshot.
- Use bounded socket timeouts.

A POSIX mutex protects shared measurement and status data.

The mutex is held only while accessing shared state,
not during sensor or network I/O.

## 6. TCP Communication Protocol

The initial protocol uses ASCII text with newline
termination.

Client request:

```
GET\n
```

Successful response:

```
OK,<sequence>,<x>,<y>,<z>,<motion>\n
```

- sequence: incrementing measurement number.
- x, y, z: acceleration in m/s².
- motion: 0 or 1.

Example:

```
OK,42,0.077,-0.153,9.998,0
```

Error responses:

```
ERR,NO_DATA\n
ERR,DEVICE\n
ERR,BAD_REQUEST\n
```

Each TCP connection handles one request and response.
The host CLI client can repeat requests for continuous
monitoring.

The server binds only to the USB Ethernet IP address.
This protocol is intended for the trusted development
link and does not provide application-layer encryption.

## 7. Source Organization

| Directory | Purpose |
|---|---|
| app/ | Embedded C application |
| client/ | Ubuntu TCP monitoring client |
| tests/ | Unit and hardware tests |
| meta-pb2/ | Yocto recipes and BSP integration |
| docs/ | Technical documentation |
| scripts/ | Build and validation automation |

## 8. Error Handling

- Report unavailable or invalid sensor measurements.
- Do not publish invalid measurements as valid data.
- Indicate hardware errors using the RGB LED when possible.
- Report errors through the TCP interface.
- Handle client disconnection without terminating the application.
- Release resources and switch off the RGB LED on orderly shutdown.

## 9. Acceptance Criteria

| ID | Acceptance criterion |
|---|---|
| AC-01 | MMA8453 detected automatically by device name. |
| AC-02 | Three-axis acceleration values acquired and converted to m/s². |
| AC-03 | Measurements acquired nominally at 10 Hz. |
| AC-04 | Configurable threshold distinguishes stationary and moving conditions. |
| AC-05 | RGB LED correctly indicates stationary, motion and error states. |
| AC-06 | Concurrent tasks exchange data safely using a mutex. |
| AC-07 | Remote client receives correctly formatted measurements over USB Ethernet. |
| AC-08 | Invalid TCP requests and client disconnections are handled. |
| AC-09 | Application starts automatically after boot. |
| AC-10 | Application shuts down cleanly and releases resources. |
| AC-11 | Unit tests and physical integration tests pass. |

## 10. References

- [Linux IIO ABI](https://docs.kernel.org/admin-guide/abi-testing.html)
- [Linux multicolor LED subsystem](https://docs.kernel.org/leds/leds-class-multicolor.html)
