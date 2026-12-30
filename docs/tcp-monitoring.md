# TCP/IP Remote Motion Monitoring

## Architecture

The default application mode uses three POSIX threads:

- Main thread: lifecycle and signal management.
- Sensor worker: acquisition, motion detection and LED control.
- TCP server worker: remote measurement requests.

Measurement snapshots are protected by a POSIX mutex.
Socket operations are performed outside the mutex.

## Network Configuration

| Parameter | Value |
|---|---|
| Transport | USB Ethernet |
| Ubuntu host | 192.168.7.1 |
| PocketBeagle 2 | 192.168.7.2 |
| TCP port | 9000 |
| Server connection timeout | 2 seconds |
| Client default polling interval | 500 ms |

The server binds to the specified IPv4 address.
Binding to all interfaces is deliberately rejected.

## Protocol

Each TCP connection handles one request and one response.

Request:

    GET

The request must end with LF.

Successful response:

    OK,125,0.115,-0.077,10.036,0

Fields: sequence number, X/Y/Z acceleration in m/s²,
and motion status (0 = stationary, 1 = motion).

Error responses:

    ERR,NO_DATA
    ERR,DEVICE
    ERR,BAD_REQUEST

Nonblocking sockets, bounded buffers and monotonic
deadlines prevent indefinite client blocking.

## Application Usage

Default server mode:

    pb2-motion

Continuous sensor-only operation:

    pb2-motion --no-server

Finite sensor-only test:

    pb2-motion --samples 120

Host loopback testing:

    pb2-motion --bind 127.0.0.1 --port 9001

## Remote Client Usage

From the repository on the Ubuntu host:

    python3 client/pb2_monitor.py

Finite remote monitoring:

    python3 client/pb2_monitor.py --count 80 --interval 0.25

The client requires only the Python 3 standard library.
Ctrl+C terminates the client independently of the server.

## Automated Validation

Execute:

    make -C app test

| Test | Result |
|---|---|
| Existing regression tests | PASS |
| TCP protocol unit tests | PASS |
| Three POSIX threads | PASS |
| TCP measurement response | PASS |
| Python monitoring client | PASS |
| Fragmented requests | PASS |
| Malformed and oversized requests | PASS |
| Remote motion detection and hold | PASS |
| Slow-client timeout (2.000 s) | PASS |
| Client disconnect recovery | PASS |
| TCP bind conflict handling | PASS |
| Shutdown with waiting client | PASS |
| Remote sensor failure propagation | PASS |

All automated tests are included in GitHub Actions.

## Physical Hardware Validation

Validated on PocketBeagle 2 with TechLab Cape,
Yocto Wrynose and Linux 6.12.57-ti.

| Test | Result |
|---|---|
| AArch64 cross-compilation | PASS |
| USB Ethernet TCP communication | PASS |
| Remote measurements | 80/80 |
| Remote sequence progression | 500 to 698 |
| Remote stationary and motion states | PASS |
| POSIX thread count | 3 |
| Malformed request handling | PASS |
| Physical client timeout | 2.001 seconds |
| Continuous sensor publications | 6984 |
| SIGINT shutdown | PASS |
| LED shutdown | PASS |
| Both worker threads joined | PASS |
| Application exit status | 0 |

## Limitations

The server processes clients sequentially.
The protocol is intended for a trusted direct USB link;
it does not provide authentication or encryption.

Permanent installation and automatic service startup are implemented and validated on physical hardware.
See [Yocto application integration](yocto-application-integration.md).
