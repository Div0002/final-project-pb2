# Yocto-Based Embedded Motion Monitoring System on PocketBeagle 2

Coursera AESD Final Project

## Project Overview

An embedded motion monitoring system developed in C for the
PocketBeagle 2 and TechLab expansion board using a custom Yocto
Linux distribution.

The application acquires acceleration measurements, detects motion,
controls an RGB LED and provides remote monitoring over TCP/IP.

## Project Documentation

- [Project Overview](https://github.com/Div0002/final-project-pb2/wiki/Project-Overview)
- [Project Schedule](https://github.com/Div0002/final-project-pb2/wiki/Schedule)
- [GitHub Project Board](https://github.com/users/Div0002/projects/1)
- [Final System Validation](docs/final-validation.md)
- [GitHub Actions](https://github.com/Div0002/final-project-pb2/actions)

## Target Platform

| Component | Configuration |
|---|---|
| Hardware | PocketBeagle 2 |
| Expansion board | TechLab |
| Accelerometer | MMA8453 |
| Build system | Yocto Wrynose 6.0.5 |
| Kernel | Linux 6.12.57-ti |
| Architecture | AArch64 |
| Communication | USB Ethernet and TCP/IP |
| Init system | SysVinit |

## Implemented Functionality

- Three-axis acceleration acquisition through Linux IIO.
- Nominal 10 Hz acquisition frequency.
- Configurable motion detection threshold.
- RGB LED indication of stationary, motion and error states.
- Multithreaded C application with POSIX mutex synchronization.
- TCP monitoring server and Python monitoring client.
- Automatic application startup after boot.
- Graceful shutdown and communication error handling.
- Automated software tests and physical hardware validation.

## System Operation

The PocketBeagle 2 starts the monitoring application automatically
after boot.

| RGB LED | Meaning |
|---|---|
| Green | Stationary |
| Blue | Motion detected |
| Red | Hardware error |
| Off | Application stopped |

The application uses a sensor worker, a TCP server worker and
a main control thread.

## Build and Deployment

Use an Ubuntu 24.04 development computer with the required Yocto
host build dependencies installed.

Clone the repository:

    git clone https://github.com/Div0002/final-project-pb2.git
    cd final-project-pb2

Retrieve the pinned sources and configure the build:

    ./scripts/fetch-yocto.sh
    ./scripts/setup-build.sh

Prepare a dedicated local Ed25519 SSH key pair if necessary.
Do not overwrite an existing key pair.

Provision the public key and build the image:

    ./scripts/provision-ssh.sh ~/.ssh/id_ed25519_pb2.pub
    ./scripts/build-image.sh

The generated image can be found at:

    build/deploy-ti/images/pocketbeagle2/core-image-minimal-pocketbeagle2.rootfs.wic.xz

See the [Deployment Guide](docs/deployment.md) for microSD
installation, USB Ethernet configuration and SSH access.

## Remote Monitoring

After booting the target, execute from the repository root
on the development computer:

    python3 client/pb2_monitor.py

Default TCP endpoint:

    192.168.7.2:9000

The application can operate without an SSH session.

## Automated Tests

On the development computer:

    ./scripts/check-setup.sh
    make -C app
    make -C app test

GitHub Actions executes the setup checks, native application
compilation and automated software tests.

Physical hardware tests are executed separately.

## Final Validation

| Acceptance result | Status |
|---|---|
| Defined acceptance criteria | 11/11 PASS |
| Measured acquisition frequency | 9.982 Hz |
| Final remote monitoring test | 80/80 measurements |
| TCP failure handling | PASS |
| Automatic startup | PASS |
| Service lifecycle | PASS |
| Automated software regression tests | PASS |
| Independent pinned upstream source retrieval | PASS |

Detailed evidence is available in
[Final System Validation](docs/final-validation.md).

## Development Documentation

- [Reproducible Yocto setup and validation](docs/yocto-setup.md)
- [BSP integration and image generation](docs/bsp-integration.md)
- [Hardware smoke tests and validation results](docs/hardware-validation.md)
- [Application design and acceptance criteria](docs/application-design.md)
- [Accelerometer acquisition validation](docs/accelerometer-acquisition.md)
- [Motion detection and RGB LED control](docs/motion-detection.md)
- [POSIX threading and application validation](docs/threading-and-tests.md)
- [TCP/IP remote motion monitoring](docs/tcp-monitoring.md)
- [Yocto application integration and automatic startup](docs/yocto-application-integration.md)

## Known Limitations

This educational system is intended for a trusted direct USB
Ethernet development connection. It does not implement TCP
authentication, TLS or hard real-time guarantees.

Existing Linux kernel drivers are used for hardware access.

## Author

Vladimir Dimov (Div0002)
