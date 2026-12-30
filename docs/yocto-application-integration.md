# Yocto Application Integration

## Objective

Integrate the PocketBeagle 2 motion monitoring application into the
Yocto Linux image and enable automatic startup during system boot.

## Build Configuration

| Component | Configuration |
|---|---|
| Yocto | Wrynose 6.0.5 |
| BitBake | 2.18.0 |
| Machine | pocketbeagle2 |
| Architecture | AArch64 |
| Kernel | Linux 6.12.57-ti |
| Image | core-image-minimal |
| Application package | pb2-motion 1.0 |
| Init system | SysVinit |

## Application Integration

The application is cross-compiled by BitBake using the Yocto
toolchain. The recipe uses the C source files maintained in the
project repository.

Recipe:

`meta-pb2/recipes-apps/pb2-motion/pb2-motion_1.0.bb`

Installed files:

- `/usr/bin/pb2-motion`
- `/etc/init.d/pb2-motion`

The application is included in the image through
`core-image-minimal.bbappend`.

## Automatic Startup

The service starts after USB Ethernet and TechLab initialization.

| Startup priority | Service |
|---|---|
| S15 | pb2-usbnet |
| S20 | pb2-techlab |
| S30 | pb2-motion |

The default system runlevel is 5.

The application creates three POSIX threads:

- Main application thread.
- Sensor acquisition and motion detection thread.
- TCP monitoring server thread.

## Service Management

Execute on the PocketBeagle 2:

    /etc/init.d/pb2-motion status
    /etc/init.d/pb2-motion start
    /etc/init.d/pb2-motion stop
    /etc/init.d/pb2-motion restart

Runtime files:

- PID file: `/run/pb2-motion.pid`
- Application log: `/run/pb2-motion.log`

The service avoids duplicate application instances and uses SIGTERM
for graceful shutdown.

The application starts automatically at boot. Automatic recovery
after an unexpected application failure is not implemented.

## Image Generation

After preparing the Yocto environment and local SSH authentication
configuration, execute from the project repository:

    ./scripts/build-image.sh

Image location:

    build/deploy-ti/images/pocketbeagle2/core-image-minimal-pocketbeagle2.rootfs.wic.xz

Validated image size: approximately 43 MB compressed.

Validated image SHA-256:

    ef38edd240ff2c63f776182d82f797a933ef03e366e0a6f450583d5864d7f333

Local authentication files and generated image artifacts are excluded
from Git.

## Remote Monitoring

Execute on the Ubuntu development computer:

    python3 client/pb2_monitor.py

Default TCP endpoint:

    192.168.7.2:9000

Communication uses the direct USB Ethernet connection.
The monitoring protocol does not implement authentication or TLS
and is intended for the trusted development connection.

## Validation Results

Validation performed on physical PocketBeagle 2 hardware on
2026-12-30.

| Test | Result |
|---|---|
| BitBake application compilation | PASS |
| AArch64 executable verification | PASS |
| Application package generation and QA | PASS |
| Complete Yocto image generation | PASS |
| Compressed image integrity | PASS |
| Installed executable and service inspection | PASS |
| microSD flashing and byte verification | PASS |
| Automatic application startup | PASS |
| Three POSIX threads on physical hardware | PASS |
| Green LED during stationary operation | PASS |
| Blue LED during movement | PASS |
| Automatic TCP availability after boot | PASS |
| Remote monitoring of 40 measurements | PASS |
| Service stop and PID file cleanup | PASS |
| Graceful SIGTERM shutdown | PASS |
| Both worker threads joined | PASS |
| Application exit status 0 | PASS |
| LED switched off after stop | PASS |
| TCP listener closed after stop | PASS |
| Manual service start | PASS |
| Repeated start without duplicate process | PASS |
| TCP communication after start | PASS |
| Service restart with new PID | PASS |
| TCP communication after restart | PASS |
| Physical motion detection after restart | PASS |

During service lifecycle testing, the original process with PID 332
was stopped successfully. Manual startup created PID 384. Repeated
startup retained PID 384. Restart created PID 416.

Five remote measurements were successfully received after manual
startup and five more after restart.

## Conclusion

The motion monitoring application is permanently integrated into
the Yocto image and operates automatically after boot without
manual deployment or application startup.
